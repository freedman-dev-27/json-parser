#ifndef RESULT_H
#define RESULT_H

#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>

typedef enum { Ok, Err } ResultTag;

#if defined(__clang__) || defined(__GNUC__)
#define RESULT_INLINE static inline __attribute__((__unused__))
#else
#define RESULT_INLINE static inline
#endif

#define define_result(name, T, E)                                                      \
    typedef T name##_value_type;                                                       \
    typedef E name##_error_type;                                                       \
                                                                                       \
    typedef struct {                                                                   \
        ResultTag tag;                                                                 \
                                                                                       \
        union {                                                                        \
            T value;                                                                   \
            E error;                                                                   \
        };                                                                             \
    } name;                                                                            \
                                                                                       \
    RESULT_INLINE T name##_unwrap_or(name result, T default_value) {                   \
        return is_ok(result) ? result.value : default_value;                           \
    }

#define Ok(x) {.tag = Ok, .value = (x)}

#define Err(x) {.tag = Err, .error = (x)}

#define is_ok(result) ((result).tag == Ok)

#define is_err(result) ((result).tag == Err)

#define result_concat_impl(a, b) a##b

#define result_concat(a, b) result_concat_impl(a, b)

#define result_unique_name() result_concat(result_tmp_, __LINE__)

#define try_result_as(return_type, type, name, expression)                             \
    try_result_impl(return_type, type, name, (expression), result_unique_name())

#define try_result(type, name, expression) try_result_as(type, type, name, (expression))

#define try_result_impl(return_type, type, name, expression, temp)                     \
    type temp = (expression);                                                          \
    if (is_err(temp))                                                                  \
        return (return_type)Err(temp.error);                                           \
    type##_value_type name = temp.value

#endif
