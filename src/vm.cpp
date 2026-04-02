#include "vm.hpp"
#include "renderer.hpp"
#include "simd_math.hpp"
#include <cmath>
#include <cstring>

static constexpr float BASE_VERTICES[32] = {
    -1.5f, -1.5f, -1.5f, 1.0f,  1.5f, -1.5f, -1.5f, 1.0f, 1.5f, 1.5f, -1.5f,
    1.0f,  -1.5f, 1.5f,  -1.5f, 1.0f, -1.5f, -1.5f, 1.5f, 1.0f, 1.5f, -1.5f,
    1.0f,  1.5f,  1.5f,  1.5f,  1.0f, 1.5f,  -1.5f, 1.5f, 1.0f, 1.5f,
};

VM::VM(std::span<Instruction> bytecode, Arena &arena)
    : bytecode_(bytecode), arena_(arena) {
  state_.theta = 0.0f;
  state_.running = true;
  state_.proj_fov = 60.0f * 3.14159265f / 180.0f;
  state_.proj_aspect = 1.7778f;
  state_.proj_near = 0.1f;
  state_.proj_far = 100.0f;
  std::memcpy(state_.vertices, BASE_VERTICES, sizeof(BASE_VERTICES));
}

void VM::run_frame(Renderer &renderer) {
  while (ip_ < bytecode_.size()) {
    const Instruction &inst = bytecode_[ip_];
    if (inst.op == Opcode::OP_HALT) {
      break;
    }

    if (inst.op == Opcode::OP_LOOP_BEGIN) {
      loop_ip_ = ip_;
      ip_++;
      continue;
    }
    if (inst.op == Opcode::OP_LOOP_END) {
      ip_ = loop_ip_;
      continue;
    }

    exec(inst, renderer);
    ip_++;

    if (inst.op == Opcode::OP_ALIGN_YIELD) {
      return;
    }
  }
}

void VM::exec(const Instruction &inst, Renderer &renderer) {
  switch (inst.op) {
  case Opcode::OP_VERTEX_ARRAY:
    std::memcpy(state_.vertices, BASE_VERTICES, sizeof(BASE_VERTICES));
    break;

  case Opcode::OP_PROJECTION:
    if (inst.operand_count >= 4) {
      state_.proj_fov = inst.operands[0] * 3.14159265f / 180.0f;
      state_.proj_aspect = inst.operands[1];
      state_.proj_near = inst.operands[2];
      state_.proj_far = inst.operands[3];
    }
    break;

  case Opcode::OP_ROT_Y35: {
    float work[32];
    std::memcpy(work, BASE_VERTICES, sizeof(work));
    simd_math::rotate_y_avx2(work, state_.theta);
    for (int i = 0; i < 8; ++i) {
      work[i * 4 + 2] -= 5.0f;
    }
    simd_math::perspective_divide_avx2(work, state_.proj_fov,
                                       state_.proj_aspect, state_.proj_near,
                                       state_.proj_far);
    std::memcpy(state_.vertices, work, sizeof(work));
    state_.theta += simd_math::DEG35_RAD / 35.0f;
    renderer.set_theta(state_.theta);
    break;
  }

  case Opcode::OP_ALIGN_YIELD:
    break;

  case Opcode::OP_TRI_STRIP_GEN:
    renderer.upload_vertices(state_.vertices);
    renderer.draw_cube();
    break;

  default:
    break;
  }
}
