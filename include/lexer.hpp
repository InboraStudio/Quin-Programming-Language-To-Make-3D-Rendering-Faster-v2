#pragma once
#include "arena.hpp"
#include "token.hpp"
#include <span>
#include <string_view>


class Lexer {
public:
  Lexer(std::string_view source, Arena &arena);
  std::span<Token> tokenize();

private:
  std::string_view source_;
  Arena &arena_;
  size_t pos_ = 0;
  size_t count_ = 0;

  void skip_whitespace_and_comments();
  char peek() const;
  char advance();
  bool at_end() const;
  Token scan_token();
  Token scan_number();
  Token scan_word();
  TokenType keyword_type(std::string_view word) const;
};
