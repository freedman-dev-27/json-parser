#include "lexer.h"
#include "json_error.h"
#include "json_types.h"
#include "json/result.h"
#include "token.h"

#include <stdbool.h>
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
    return (json_token){.type     = type,
                        .position = {.column = start.column,
                                     .line   = start.line,
                                     .offset = start.offset},
                        .lexeme =
                            type == TOKEN_EOF ? NULL : lexer->input + start.offset,
                        .length = lexer->position.offset - start.offset};
}

static json_token lexer_scan_symbol(json_lexer *lexer, json_token_type type) {
    json_position start = lexer->position;

    lexer_advance(lexer);

    return lexer_make_token(lexer, type, start);
}

TokenResult lexer_next_token(json_lexer *lexer) {
    lexer_skip_whitespace(lexer);

    int current = lexer_peek(lexer);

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
    return (json_lexer){.position = {.line = 1, .column = 1, .offset = 0},
                        .input    = input,
                        .length   = length};
}
