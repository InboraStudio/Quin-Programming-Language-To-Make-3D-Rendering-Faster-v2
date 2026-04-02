#pragma once
#include <cstdint>
#include <string_view>

enum class TokenType : uint8_t {
    VERTEX_ARRAY,
    ROT_Y35,
    ALIGN_YIELD,
    TRI_STRIP_GEN,
    PROJECTION,
    LOOP,
    LBRACE,
    RBRACE,
    SEMICOLON,
    NUMBER,
    IDENTIFIER,
    END_OF_FILE,
};

struct Token {
    TokenType   type;
    std::string_view lexeme;
    float       number_value;
};
