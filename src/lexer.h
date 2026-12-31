#ifndef JSON_LEXER_H
#define JSON_LEXER_H

#include "json_error.h"
#include "json_types.h"
#include "json/result.h"
#include "token.h"
#include <stddef.h>

typedef struct {
    const char *input;
    size_t length;
    json_position position;
} json_lexer;

define_result(TokenResult, json_token, json_error)

json_lexer lexer_init(const char *input, size_t length);

TokenResult lexer_next_token(json_lexer *lexer);

#endif
