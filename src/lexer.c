#include "lexer.h"
#include "json_error.h"
#include "json_types.h"
#include "json/result.h"
#include "token.h"
#include "unit_result.h"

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

static TokenResult lexer_invalid_character(const json_lexer *lexer,
                                           uint32_t character) {
    json_error error = {
        .type              = JSON_ERROR_INVALID_CHARACTER,
        .invalid_character = {.position = lexer->position, .character = character},
    };
    return (TokenResult)Err(error);
}

static TokenResult lexer_unexpected_eof(const json_lexer *lexer, uint32_t expected) {
    json_error error = {
        .type = JSON_ERROR_UNEXPECTED_EOF,
        .unexpected_eof =
            {
                .position      = lexer->position,
                .expected_type = JSON_EXPECTED_CHARACTER,
                .expected      = {.character = expected},
            },
    };
    return (TokenResult)Err(error);
}

static TokenResult lexer_invalid_number(const json_lexer *lexer) {
    json_error error = {
        .type           = JSON_ERROR_INVALID_NUMBER,
        .invalid_number = {.position = lexer->position},
    };

    return (TokenResult)Err(error);
}

static TokenResult lexer_scan_literal(json_lexer *lexer, const char *literal,
                                      json_token_type type) {
    json_position start = lexer->position;

    for (size_t i = 0; literal[i] != '\0'; i++) {
        int peeked = lexer_peek(lexer);

        if (peeked == EOF) {
            return lexer_unexpected_eof(lexer, (uint32_t)literal[i]);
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

static UnitResult lexer_invalid_escape(const json_lexer *lexer) {
    json_error error = (json_error){
        .type           = JSON_ERROR_INVALID_ESCAPE,
        .invalid_escape = {.position = lexer->position},
    };
    return (UnitResult)Err(error);
}

static bool is_digit(int byte) {
    return byte >= '0' && byte <= '9';
}

static bool is_hex_digit(int byte) {
    return is_digit(byte) || (byte >= 'a' && byte <= 'f') ||
           (byte >= 'A' && byte <= 'F');
}

static bool lexer_consume_digits(json_lexer *lexer) {
    const size_t start = lexer->position.offset;

    while (is_digit(lexer_peek(lexer))) {
        lexer_advance(lexer);
    }

    return lexer->position.offset > start;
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

static UnitResult lexer_scan_unicode_escape(json_lexer *lexer) {
    lexer_advance(lexer);
    for (int i = 0; i < 4; i++) {
        if (is_hex_digit(lexer_peek(lexer))) {
            lexer_advance(lexer);
        } else {
            return lexer_invalid_escape(lexer);
        }
    }

    return (UnitResult)Ok(JSON_UNIT);
}

static UnitResult lexer_scan_escape(json_lexer *lexer) {
    lexer_advance(lexer);

    int peeked = lexer_peek(lexer);

    switch (peeked) {
    case '"':
    case '\\':
    case '/':
    case 'b':
    case 'f':
    case 'n':
    case 'r':
    case 't':
        lexer_advance(lexer);
        return (UnitResult)Ok(JSON_UNIT);
    case 'u':
        return lexer_scan_unicode_escape(lexer);
    default:
        return lexer_invalid_escape(lexer);
    }
}

static bool is_ascii(int byte) {
    return byte >= 0 && byte <= 0x7F;
}

static size_t utf8_sequence_length(unsigned char byte) {
    if (byte < 0xC2 || byte > 0xF4) {
        return 0;
    }

    if ((byte & 0xE0) == 0xC0) {
        return 2;
    }

    if ((byte & 0xF0) == 0xE0) {
        return 3;
    }

    return 4;
}

static bool is_valid_utf8_second_byte(unsigned char leading, unsigned char second) {
    switch (leading) {
    case 0xE0:
        return second >= 0xA0;
    case 0xED:
        return second <= 0x9F;
    case 0xF0:
        return second >= 0x90;
    case 0xF4:
        return second <= 0x8F;
    default:
        return true;
    }
}

static UnitResult lexer_invalid_utf8(const json_lexer *lexer) {
    json_error error = (json_error){.type         = JSON_ERROR_INVALID_UTF8,
                                    .invalid_utf8 = {
                                        .position = lexer->position,
                                    }};
    return (UnitResult)Err(error);
}

static UnitResult lexer_scan_utf8(json_lexer *lexer) {
    unsigned char leading = (unsigned char)lexer_peek(lexer);

    size_t length = utf8_sequence_length(leading);

    if (length == 0) {
        return lexer_invalid_utf8(lexer);
    }

    lexer_advance(lexer);

    for (size_t i = 1; i < length; i++) {
        int peeked = lexer_peek(lexer);

        if (peeked == EOF || !is_utf8_continuation_byte((unsigned char)peeked)) {
            return lexer_invalid_utf8(lexer);
        }

        if (i == 1 && !is_valid_utf8_second_byte(leading, (unsigned char)peeked)) {
            return lexer_invalid_utf8(lexer);
        }

        lexer_advance(lexer);
    }

    return (UnitResult)Ok(JSON_UNIT);
}

static TokenResult lexer_scan_string(json_lexer *lexer) {
    json_position start = lexer->position;

    lexer_advance(lexer);

    while (true) {
        int peeked = lexer_peek(lexer);

        if (peeked == EOF) {
            return lexer_unexpected_eof(lexer, '"');
        }

        if (peeked == '"') {
            lexer_advance(lexer);
            break;
        }

        if (peeked >= 0x00 && peeked <= 0x1F) {
            return lexer_invalid_character(lexer, (uint32_t)peeked);
        }

        if (peeked == '\\') {
            UnitResult scan_escape_result = lexer_scan_escape(lexer);
            if (is_err(scan_escape_result)) {
                return (TokenResult)Err(scan_escape_result.error);
            }
            continue;
        }

        if (!is_ascii(peeked)) {
            UnitResult result = lexer_scan_utf8(lexer);

            if (is_err(result)) {
                return (TokenResult)Err(result.error);
            }

            continue;
        }

        lexer_advance(lexer);
    }

    return (TokenResult)Ok(lexer_make_token(lexer, TOKEN_STRING, start));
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
    case '"':
        return lexer_scan_string(lexer);
    case 't':
        return lexer_scan_literal(lexer, "true", TOKEN_TRUE);
    case 'f':
        return lexer_scan_literal(lexer, "false", TOKEN_FALSE);
    case 'n':
        return lexer_scan_literal(lexer, "null", TOKEN_NULL);
    case EOF:
        return (TokenResult)Ok(lexer_make_token(lexer, TOKEN_EOF, lexer->position));
    default:
        return lexer_invalid_character(lexer, (uint32_t)current);
    }
}

json_lexer lexer_init(const char *input, size_t length) {
    return (json_lexer){
        .position = {.line = 1, .column = 1, .offset = 0},
        .input    = input,
        .length   = length,
    };
}
