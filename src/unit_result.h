#ifndef JSON_UNIT_RESULT_H
#define JSON_UNIT_RESULT_H

#include "json_error.h"
#include "json/result.h"

typedef struct {
    unsigned char unused;
} json_unit;

define_result(UnitResult, json_unit, json_error)

#define JSON_UNIT ((json_unit){0})

#endif
