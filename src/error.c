#include "json_error.h"

const char *json_error_message(json_error_type type) {
    switch (type) {
    case JSON_ERROR_UNEXPECTED_TOKEN:
        return "Unexpected token";
    case JSON_ERROR_INVALID_CHARACTER:
        return "Invalid character";
    case JSON_ERROR_INVALID_LITERAL:
        return "Invalid literal";
    case JSON_ERROR_UNEXPECTED_EOF:
        return "Unexpected end of input";
    case JSON_ERROR_OUT_OF_MEMORY:
        return "Out of memory";
    case JSON_ERROR_INVALID_NUMBER:
        return "Invalid number";
    case JSON_ERROR_INVALID_ESCAPE:
        return "Invalid escape sequence";
    case JSON_ERROR_INVALID_UTF8:
        return "Invalid UTF-8 sequence";
    }

    return "Unknown JSON error";
}
