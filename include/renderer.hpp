#pragma once
#include <cstdint>
#include <string>

struct GLFWwindow;

class Renderer {
public:
  Renderer(int width, int height, const std::string &title);
  ~Renderer();

  Renderer(const Renderer &) = delete;
  Renderer &operator=(const Renderer &) = delete;

  bool should_close() const;
  void poll_events();
  void begin_frame();
  void upload_vertices(const float *verts8x4);
  void draw_cube();
  void draw_debug_gui();
  void end_frame();
  void set_theta(float theta);
  float get_theta() const { return current_theta_; }

private:
  GLFWwindow *window_ = nullptr;
  uint32_t vao_ = 0;
  uint32_t vbo_ = 0;
  uint32_t ebo_ = 0;
  uint32_t program_ = 0;
  float *mapped_ptr_ = nullptr;
  int32_t u_theta_ = -1;
  int width_;
  int height_;
  float current_theta_ = 0.0f;

  void init_gl();
  void create_shaders();
  void create_buffers();
  uint32_t compile_shader(uint32_t type, const char *src);
};
