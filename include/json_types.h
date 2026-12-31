#ifndef JSON_TYPES_H
#define JSON_TYPES_H

#include <stddef.h>
#include <stdint.h>

typedef struct json_node json_node;

typedef uint16_t json_token_mask;

typedef enum {
    JSON_NUMBER,
    JSON_STRING,
    JSON_BOOL,
    JSON_NULL,
    JSON_ARRAY,
    JSON_OBJECT,
} json_type;

typedef enum {
    TOKEN_LEFT_BRACE    = 1u << 0,
    TOKEN_RIGHT_BRACE   = 1u << 1,
    TOKEN_LEFT_BRACKET  = 1u << 2,
    TOKEN_RIGHT_BRACKET = 1u << 3,
    TOKEN_COLON         = 1u << 4,
    TOKEN_COMMA         = 1u << 5,
    TOKEN_STRING        = 1u << 6,
    TOKEN_NUMBER        = 1u << 7,
    TOKEN_TRUE          = 1u << 8,
    TOKEN_FALSE         = 1u << 9,
    TOKEN_NULL          = 1u << 10,
    TOKEN_EOF           = 1u << 11,
} json_token_type;

#define TOKEN_MASK_VALUE                                                               \
    (TOKEN_NUMBER | TOKEN_STRING | TOKEN_TRUE | TOKEN_FALSE | TOKEN_NULL |             \
     TOKEN_LEFT_BRACE | TOKEN_LEFT_BRACKET)

typedef struct {
    size_t line;
    size_t column;
    size_t offset;
} json_position;

#endif
