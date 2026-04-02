#include "lexer.hpp"
#include <array>
#include <cctype>

Lexer::Lexer(std::string_view source, Arena &arena)
    : source_(source), arena_(arena) {}

std::span<Token> Lexer::tokenize() {
  constexpr size_t MAX_TOKENS = 1024;
  Token *buf = arena_.alloc<Token>(MAX_TOKENS);

  while (!at_end() && count_ + 1 < MAX_TOKENS) {
    skip_whitespace_and_comments();
    if (at_end())
      break;
    buf[count_++] = scan_token();
  }

  buf[count_++] = Token{TokenType::END_OF_FILE, {}, 0.0f};
  return {buf, count_};
}

bool Lexer::at_end() const { return pos_ >= source_.size(); }
char Lexer::peek() const { return at_end() ? '\0' : source_[pos_]; }
char Lexer::advance() { return source_[pos_++]; }

void Lexer::skip_whitespace_and_comments() {
  while (!at_end()) {
    char c = peek();
    if (c == ' ' || c == '\t' || c == '\r' || c == '\n') {
      advance();
      continue;
    }
    if (c == '#') {
      while (!at_end() && peek() != '\n')
        advance();
      continue;
    }
    break;
  }
}

Token Lexer::scan_token() {
  char c = peek();
  if (std::isdigit(c) || c == '-' || c == '+')
    return scan_number();
  if (c == '{') {
    advance();
    return {TokenType::LBRACE, source_.substr(pos_ - 1, 1), 0};
  }
  if (c == '}') {
    advance();
    return {TokenType::RBRACE, source_.substr(pos_ - 1, 1), 0};
  }
  if (c == ';') {
    advance();
    return {TokenType::SEMICOLON, source_.substr(pos_ - 1, 1), 0};
  }
  return scan_word();
}

Token Lexer::scan_number() {
  size_t start = pos_;
  if (peek() == '-' || peek() == '+')
    advance();
  while (!at_end() && (std::isdigit(peek()) || peek() == '.'))
    advance();
  std::string_view lex = source_.substr(start, pos_ - start);
  float val = 0.0f;
  size_t i = 0;
  bool neg = false;
  if (lex[i] == '-') {
    neg = true;
    ++i;
  } else if (lex[i] == '+') {
    ++i;
  }
  for (; i < lex.size() && lex[i] != '.'; ++i)
    val = val * 10.0f + (lex[i] - '0');
  if (i < lex.size() && lex[i] == '.') {
    ++i;
    float frac = 0.1f;
    for (; i < lex.size(); ++i, frac *= 0.1f)
      val += (lex[i] - '0') * frac;
  }
  return {TokenType::NUMBER, lex, neg ? -val : val};
}

Token Lexer::scan_word() {
  size_t start = pos_;
  while (!at_end() && (std::isalnum(peek()) || peek() == '_' || peek() == '=' ||
                       peek() == '.' || peek() == '-' || peek() == '+'))
    advance();
  std::string_view word = source_.substr(start, pos_ - start);
  TokenType tt = keyword_type(word);
  return {tt, word, 0.0f};
}

TokenType Lexer::keyword_type(std::string_view w) const {
  if (w == "ar1")
    return TokenType::VERTEX_ARRAY;
  if (w == "y35")
    return TokenType::ROT_Y35;
  if (w == "AYU")
    return TokenType::ALIGN_YIELD;
  if (w == "tsg")
    return TokenType::TRI_STRIP_GEN;
  if (w == "prj")
    return TokenType::PROJECTION;
  if (w == "loop")
    return TokenType::LOOP;
  return TokenType::IDENTIFIER;
}
