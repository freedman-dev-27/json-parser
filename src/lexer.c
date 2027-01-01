#include "lexer.h"
#include "json_error.h"
#include "json_types.h"
#include "json/result.h"
#include "token.h"

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>

static bool lexer_is_at_end(const json_lexer *lexer) {
    return lexer->position.offset >= lexer->length;
}

static int lexer_peek(const json_lexer *lexer) {
    if (lexer_is_at_end(lexer)) {
        return EOF;
    }

    return (unsigned char)lexer->input[lexer->position.offset];
}

static bool is_utf8_continuation_byte(unsigned char byte) {
    return (byte & 0xC0) == 0x80;
}

static int lexer_advance(json_lexer *lexer) {
    int peeked = lexer_peek(lexer);

    if (peeked != EOF) {
        if (peeked == '\n') {
            bool is_previous_carriage =
                lexer->position.offset > 0 &&
                lexer->input[lexer->position.offset - 1] == '\r';

            if (!is_previous_carriage) {
                lexer->position.line++;
                lexer->position.column = 1;
            }
        } else if (peeked == '\r') {
            lexer->position.line++;
            lexer->position.column = 1;
        } else if (!is_utf8_continuation_byte((unsigned char)peeked)) {
            lexer->position.column++;
        }
        lexer->position.offset++;
    }

    return peeked;
}

static bool is_whitespace(int byte) {
    return byte == ' ' || byte == '\t' || byte == '\n' || byte == '\r';
}

static void lexer_skip_whitespace(json_lexer *lexer) {
    while (is_whitespace(lexer_peek(lexer))) {
        lexer_advance(lexer);
    }
}

static json_token lexer_make_token(const json_lexer *lexer, json_token_type type,
                                   json_position start) {
    return (json_token){
        .type     = type,
        .position = start,
        .lexeme   = type == TOKEN_EOF ? NULL : lexer->input + start.offset,
        .length   = lexer->position.offset - start.offset,
    };
}

static json_token lexer_scan_symbol(json_lexer *lexer, json_token_type type) {
    json_position start = lexer->position;

    lexer_advance(lexer);

    return lexer_make_token(lexer, type, start);
}

static TokenResult lexer_scan_literal(json_lexer *lexer, const char *literal,
                                      json_token_type type) {
    json_position start = lexer->position;

    for (size_t i = 0; literal[i] != '\0'; i++) {
        int peeked = lexer_peek(lexer);

        if (peeked == EOF) {
            json_error error = {
                .type = JSON_ERROR_UNEXPECTED_EOF,
                .unexpected_eof =
                    {
                        .position      = lexer->position,
                        .expected_type = JSON_EXPECTED_CHARACTER,
                        .expected      = {.character = (uint32_t)literal[i]},
                    },
            };
            return (TokenResult)Err(error);
        }

        if (peeked != literal[i]) {
            json_error error = {
                .type = JSON_ERROR_INVALID_LITERAL,
                .invalid_literal =
                    {
                        .position = lexer->position,
                        .expected = (uint32_t)literal[i],
                        .actual   = (uint32_t)peeked,
                    },
            };
            return (TokenResult)Err(error);
        }

        lexer_advance(lexer);
    }

    return (TokenResult)Ok(lexer_make_token(lexer, type, start));
}

static bool is_digit(int byte) {
    return byte >= '0' && byte <= '9';
}

static bool lexer_consume_digits(json_lexer *lexer) {
    const size_t start = lexer->position.offset;

    while (is_digit(lexer_peek(lexer))) {
        lexer_advance(lexer);
    }

    return lexer->position.offset > start;
}

static TokenResult lexer_invalid_number(const json_lexer *lexer) {
    json_error error = {
        .type           = JSON_ERROR_INVALID_NUMBER,
        .invalid_number = {.position = lexer->position},
    };

    return (TokenResult)Err(error);
}

static TokenResult lexer_scan_number(json_lexer *lexer) {
    const json_position start = lexer->position;

    if (lexer_peek(lexer) == '-') {
        lexer_advance(lexer);
    }

    // The integer part may start with zero only if zero is its sole digit.
    if (lexer_peek(lexer) == '0') {
        lexer_advance(lexer);
        if (is_digit(lexer_peek(lexer))) {
            return lexer_invalid_number(lexer);
        }
    } else if (!lexer_consume_digits(lexer)) {
        return lexer_invalid_number(lexer);
    }

    if (lexer_peek(lexer) == '.') {
        lexer_advance(lexer);
        if (!lexer_consume_digits(lexer)) {
            return lexer_invalid_number(lexer);
        }
    }

    if (lexer_peek(lexer) == 'e' || lexer_peek(lexer) == 'E') {
        lexer_advance(lexer);
        if (lexer_peek(lexer) == '+' || lexer_peek(lexer) == '-') {
            lexer_advance(lexer);
        }

        if (!lexer_consume_digits(lexer)) {
            return lexer_invalid_number(lexer);
        }
    }

    return (TokenResult)Ok(lexer_make_token(lexer, TOKEN_NUMBER, start));
}

TokenResult lexer_next_token(json_lexer *lexer) {
    lexer_skip_whitespace(lexer);

    int current = lexer_peek(lexer);

    if (current == '-' || is_digit(current)) {
        return lexer_scan_number(lexer);
    }

    switch (current) {
    case '{':
        return (TokenResult)Ok(lexer_scan_symbol(lexer, TOKEN_LEFT_BRACE));
    case '}':
        return (TokenResult)Ok(lexer_scan_symbol(lexer, TOKEN_RIGHT_BRACE));
    case '[':
        return (TokenResult)Ok(lexer_scan_symbol(lexer, TOKEN_LEFT_BRACKET));
    case ']':
        return (TokenResult)Ok(lexer_scan_symbol(lexer, TOKEN_RIGHT_BRACKET));
    case ':':
        return (TokenResult)Ok(lexer_scan_symbol(lexer, TOKEN_COLON));
    case ',':
        return (TokenResult)Ok(lexer_scan_symbol(lexer, TOKEN_COMMA));
    case 't':
        return lexer_scan_literal(lexer, "true", TOKEN_TRUE);
    case 'f':
        return lexer_scan_literal(lexer, "false", TOKEN_FALSE);
    case 'n':
        return lexer_scan_literal(lexer, "null", TOKEN_NULL);
    case EOF:
        return (TokenResult)Ok(lexer_make_token(lexer, TOKEN_EOF, lexer->position));
    default: {
        json_error error = {
            .type = JSON_ERROR_INVALID_CHARACTER,
            .invalid_character =
                {
                    .position  = lexer->position,
                    .character = (uint32_t)current,
                },
        };
        return (TokenResult)Err(error);
    }
    }
}

json_lexer lexer_init(const char *input, size_t length) {
    return (json_lexer){
        .position = {.line = 1, .column = 1, .offset = 0},
        .input    = input,
        .length   = length,
    };
}
