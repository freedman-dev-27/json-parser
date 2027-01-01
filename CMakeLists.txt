cmake_minimum_required(VERSION 3.16)
project(json_parser LANGUAGES C)

set(CMAKE_C_STANDARD 17)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_C_EXTENSIONS OFF)

add_library(json_parser STATIC
        src/error.c
        src/lexer.c
        src/lexer.h
        src/token.h
        include/json/result.h
        include/json_error.h
        include/json_types.h
        src/unit_result.h
)

target_include_directories(json_parser
        PUBLIC include
        PRIVATE src
)

if (MSVC)
    target_compile_options(json_parser PRIVATE /W4)
elseif (CMAKE_C_COMPILER_ID MATCHES "GNU|Clang")
    target_compile_options(json_parser PRIVATE
            -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wstrict-prototypes
    )
endif ()
