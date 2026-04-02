#pragma once
#include "arena.hpp"
#include "bytecode.hpp"
#include "token.hpp"
#include <span>


class Compiler {
public:
  Compiler(std::span<Token> tokens, Arena &arena);
  std::span<Instruction> compile();

private:
  std::span<Token> tokens_;
  Arena &arena_;
  size_t cursor_ = 0;
  size_t count_ = 0;

  Token &current();
  Token &consume();
  bool match(TokenType t);
  void parse_vertex_array(Instruction *out);
  void parse_projection(Instruction *out);
  void emit_loop(Instruction *buf);
};
