#ifndef JSON_TOKEN_H
#define JSON_TOKEN_H

#include "json_types.h"

typedef struct {
    json_token_type type;
    json_position position;
    const char *lexeme;
    size_t length;
} json_token;

#endif
