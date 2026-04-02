#pragma once
#include <cstdint>

enum class Opcode : uint8_t {
  OP_VERTEX_ARRAY,
  OP_PROJECTION,
  OP_ROT_Y35,
  OP_ALIGN_YIELD,
  OP_TRI_STRIP_GEN,
  OP_LOOP_BEGIN,
  OP_LOOP_END,
  OP_HALT,
};

struct Instruction {
  Opcode op;
  uint8_t operand_count;
  float operands[4];
};
