#include "arena.hpp"
#include "compiler.hpp"
#include "lexer.hpp"
#include "renderer.hpp"
#include "vm.hpp"
#include <GLFW/glfw3.h>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <stdexcept>

static std::string read_file(const char *path) {
  std::ifstream f(path, std::ios::binary);
  if (!f)
    throw std::runtime_error(std::string("Cannot open: ") + path);
  std::ostringstream ss;
  ss << f.rdbuf();
  return ss.str();
}

int main(int argc, char **argv) {
  std::setvbuf(stdout, nullptr, _IONBF, 0);
  std::setvbuf(stderr, nullptr, _IONBF, 0);
  std::fprintf(stderr, "[trace] Entering main...\n");
  try {
    const char *quin_path = (argc > 1) ? argv[1] : "assets/hello_cube.quin";

    std::string source;
    try {
      source = read_file(quin_path);
    } catch (const std::exception &e) {
      std::fprintf(stderr, "Error: %s\n", e.what());
      return 1;
    }

    Arena parse_arena(2 * 1024 * 1024);
    Arena frame_arena(1 * 1024 * 1024);

    std::printf("[trace] Lexing...\n");
    Lexer lexer(source, parse_arena);
    auto tokens = lexer.tokenize();

    std::printf("[trace] Compiling...\n");
    Compiler compiler(tokens, parse_arena);
    auto bytecode = compiler.compile();

    std::printf("[quin] Lexed %zu tokens, compiled %zu instructions\n",
                tokens.size(), bytecode.size());

    std::printf("[trace] Initializing Renderer...\n");
    Renderer renderer(1280, 720, ".quin Cube Renderer | AVX2 SIMD Pipeline");

    std::printf("[trace] Initializing VM...\n");
    VM vm(bytecode, frame_arena);

    std::printf("[trace] Getting GLFW Context...\n");
    auto *win = glfwGetCurrentContext();
    if (!win) {
      std::fprintf(stderr, "Fatal error: Window context is null\n");
      return 1;
    }
    glfwSetKeyCallback(win, [](GLFWwindow *w, int key, int, int action, int) {
      if (key == GLFW_KEY_ESCAPE && action == GLFW_PRESS)
        glfwSetWindowShouldClose(w, GLFW_TRUE);
    });

    std::printf("[trace] Starting main loop...\n");
    while (!renderer.should_close()) {
      renderer.poll_events();
      renderer.begin_frame();
      vm.run_frame(renderer);
      renderer.draw_debug_gui();
      renderer.end_frame();
    }

    return 0;
  } catch (const std::exception &e) {
    std::fprintf(stderr, "Fatal error: %s\n", e.what());
    return 1;
  }
}
