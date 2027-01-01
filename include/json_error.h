#ifndef JSON_ERROR_H
#define JSON_ERROR_H

#include "json_types.h"
#include <stdint.h>
#include <stddef.h>

typedef enum {
    JSON_ERROR_UNEXPECTED_TOKEN,
    JSON_ERROR_INVALID_CHARACTER,
    JSON_ERROR_INVALID_LITERAL,
    JSON_ERROR_UNEXPECTED_EOF,
    JSON_ERROR_OUT_OF_MEMORY,
    JSON_ERROR_INVALID_NUMBER,
    JSON_ERROR_INVALID_ESCAPE,
    JSON_ERROR_INVALID_UTF8,
} json_error_type;

typedef enum {
    JSON_EXPECTED_TOKENS,
    JSON_EXPECTED_CHARACTER,
} json_expected_type;

typedef struct {
    json_error_type type;

    union {
        struct {
            json_position position;
            json_token_mask expected;
            json_token_type actual;
        } unexpected_token;

        struct {
            json_position position;
            uint32_t character;
        } invalid_character;

        struct {
            json_position position;
            uint32_t expected;
            uint32_t actual;
        } invalid_literal;

        struct {
            json_position position;
        } invalid_number;

        struct {
            json_position position;
        } invalid_escape;

        struct {
            json_position position;
        } invalid_utf8;

        struct {
            json_position position;
            json_expected_type expected_type;

            union {
                json_token_mask tokens;
                uint32_t character;
            } expected;
        } unexpected_eof;

        struct {
            size_t requested_bytes;
        } out_of_memory;
    };
} json_error;

const char *json_error_message(json_error_type type);

#endif
