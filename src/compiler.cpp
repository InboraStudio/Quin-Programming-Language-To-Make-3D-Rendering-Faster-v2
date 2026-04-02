#include "compiler.hpp"
#include <cassert>

Compiler::Compiler(std::span<Token> tokens, Arena &arena)
    : tokens_(tokens), arena_(arena) {}

Token &Compiler::current() { return tokens_[cursor_]; }
Token &Compiler::consume() { return tokens_[cursor_++]; }

bool Compiler::match(TokenType t) { 
  if (current().type == t) { 
    ++cursor_;
    return true; 
  }
  return false; 
}

std::span<Instruction> Compiler::compile() {
  constexpr size_t MAX_INSTR = 256;
  Instruction *buf = arena_.alloc<Instruction>(MAX_INSTR);

  while (current().type != TokenType::END_OF_FILE) {
    TokenType tt = current().type;

    if (tt == TokenType::VERTEX_ARRAY) {  
      consume();
      parse_vertex_array(&buf[count_++]);
    } else if (tt == TokenType::PROJECTION) { 
      consume(); 
      parse_projection(&buf[count_++]);
    } else if (tt == TokenType::LOOP) {
      consume();
      emit_loop(buf);
    } else {
      consume();
    }
  }

  buf[count_++] = Instruction{Opcode::OP_HALT, 0, {}};
  return {buf, count_};
}

void Compiler::parse_vertex_array(Instruction *out) {
  out->op = Opcode::OP_VERTEX_ARRAY;
  out->operand_count = 0;
  match(TokenType::LBRACE);
}

void Compiler::parse_projection(Instruction *out) {
  out->op = Opcode::OP_PROJECTION;
  out->operand_count = 4;
  out->operands[0] = 60.0f;
  out->operands[1] = 1.7778f;
  out->operands[2] = 0.1f;
  out->operands[3] = 100.0f;

  while (current().type == TokenType::IDENTIFIER) {
    std::string_view kv = current().lexeme;
    consume();
    if (kv.starts_with("fov=")) {
      size_t eq = kv.find('=');
      std::string_view val = kv.substr(eq + 1);
      float f = 0.0f;
      for (char ch : val)
        if (ch >= '0' && ch <= '9')
          f = f * 10.0f + (ch - '0');
      out->operands[0] = f;
    } else if (kv.starts_with("near=")) {
      size_t eq = kv.find('=');
      std::string_view val = kv.substr(eq + 1);
      float f = 0.0f;
      bool dot = false;
      float frac = 0.1f;
      for (char ch : val) {
        if (ch == '.') {
          dot = true;
          continue;
        }
        if (!dot)
          f = f * 10.0f + (ch - '0');
        else {
          f += (ch - '0') * frac;
          frac *= 0.1f;
        }
      }
      out->operands[2] = f;
    } else if (kv.starts_with("far=")) {
      size_t eq = kv.find('=');
      std::string_view val = kv.substr(eq + 1);
      float f = 0.0f;
      for (char ch : val)
        if (ch >= '0' && ch <= '9')
          f = f * 10.0f + (ch - '0');
      out->operands[3] = f;
    }
  }
}

void Compiler::emit_loop(Instruction *buf) {
  buf[count_++] = Instruction{Opcode::OP_LOOP_BEGIN, 0, {}};
  match(TokenType::LBRACE);

  while (current().type != TokenType::RBRACE &&
         current().type != TokenType::END_OF_FILE) {
    TokenType tt = current().type;
    if (tt == TokenType::ROT_Y35) {
      consume();
      match(TokenType::SEMICOLON);
      buf[count_++] = {Opcode::OP_ROT_Y35, 0, {}};
    } else if (tt == TokenType::ALIGN_YIELD) {
      consume();
      match(TokenType::SEMICOLON);
      buf[count_++] = {Opcode::OP_ALIGN_YIELD, 0, {}};
    } else if (tt == TokenType::TRI_STRIP_GEN) {
      consume();
      match(TokenType::SEMICOLON);
      buf[count_++] = {Opcode::OP_TRI_STRIP_GEN, 0, {}};
    } else {
      consume();
    }
  }

  match(TokenType::RBRACE);
  buf[count_++] = Instruction{Opcode::OP_LOOP_END, 0, {}};
}
