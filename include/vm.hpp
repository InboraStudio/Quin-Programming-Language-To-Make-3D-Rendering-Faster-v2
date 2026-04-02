#pragma once
#include "arena.hpp"
#include "bytecode.hpp"
#include <span>

struct VMState {
  float vertices[8 * 4];
  float proj_fov;
  float proj_aspect;
  float proj_near;
  float proj_far;
  float theta;
  bool running;
};

class VM {
public:
  VM(std::span<Instruction> bytecode, Arena &arena);
  void run_frame(class Renderer &renderer);
  VMState &state() { return state_; }

private:
  std::span<Instruction> bytecode_;
  Arena &arena_;
  VMState state_{};
  size_t ip_ = 0;
  size_t loop_ip_ = 0;

  void exec(const Instruction &inst, class Renderer &renderer);
};
