#include "renderer.hpp"
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <array>
#include <cmath>
#include <cstring>
#include <glad/gl.h>
#include <stdexcept>
#include <vector>

#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

static const char *VERT_SRC = R"glsl(
#version 450 core
layout(location = 0) in vec4 aPos;
out vec3 vColor;

uniform float uTheta;

void main() {
    vec4 pos = aPos;
    if (pos.w != 0.0) {
        pos.xyz /= pos.w;
    }
    gl_Position = vec4(pos.xyz, 1.0);
    float normalizedY = pos.y * 0.5 + 0.5;
    vColor = mix(vec3(0.03, 0.58, 0.98), vec3(0.88, 0.25, 0.95), normalizedY + sin(uTheta) * 0.3);
}
)glsl";

static const char *FRAG_SRC = R"glsl(
#version 450 core
in vec3 vColor;
out vec4 FragColor;
void main() {
    FragColor = vec4(vColor, 1.0);
}
)glsl";

static constexpr uint16_t CUBE_INDICES[36] = {
    0, 1, 2, 2, 3, 0, 4, 5, 6, 6, 7, 4, 0, 1, 5, 5, 4, 0,
    2, 3, 7, 7, 6, 2, 0, 3, 7, 7, 4, 0, 1, 2, 6, 6, 5, 1,
};

Renderer::Renderer(int width, int height, const std::string &title)
    : width_(width), height_(height) {
  if (!glfwInit())
    throw std::runtime_error("GLFW init failed");
  glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
  glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 5);
  glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
  glfwWindowHint(GLFW_SAMPLES, 4);
  window_ = glfwCreateWindow(width, height, title.c_str(), nullptr, nullptr);
  if (!window_) {
    glfwTerminate();
    throw std::runtime_error("Window creation failed");
  }
  glfwMakeContextCurrent(window_);
  glfwSwapInterval(1);
  if (!gladLoadGL(glfwGetProcAddress))
    throw std::runtime_error("GLAD load failed");

  IMGUI_CHECKVERSION();
  ImGui::CreateContext();
  ImGuiIO &io = ImGui::GetIO();
  io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
  ImGui::StyleColorsDark();
  ImGui_ImplGlfw_InitForOpenGL(window_, true);
  ImGui_ImplOpenGL3_Init("#version 450");

  init_gl();
}

Renderer::~Renderer() {
  ImGui_ImplOpenGL3_Shutdown();
  ImGui_ImplGlfw_Shutdown();
  ImGui::DestroyContext();

  if (mapped_ptr_) {
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glUnmapBuffer(GL_ARRAY_BUFFER);
  }
  glDeleteBuffers(1, &vbo_);
  glDeleteBuffers(1, &ebo_);
  glDeleteVertexArrays(1, &vao_);
  glDeleteProgram(program_);
  glfwDestroyWindow(window_);
  glfwTerminate();
}

void Renderer::init_gl() {
  glEnable(GL_DEPTH_TEST);
  glEnable(GL_MULTISAMPLE);
  glClearColor(0.04f, 0.04f, 0.08f, 1.0f);
  create_shaders();
  create_buffers();
}

void Renderer::create_shaders() {
  uint32_t vs = compile_shader(GL_VERTEX_SHADER, VERT_SRC);
  uint32_t fs = compile_shader(GL_FRAGMENT_SHADER, FRAG_SRC);
  program_ = glCreateProgram();
  glAttachShader(program_, vs);
  glAttachShader(program_, fs);
  glLinkProgram(program_);
  glDeleteShader(vs);
  glDeleteShader(fs);
  u_theta_ = glGetUniformLocation(program_, "uTheta");
  glUseProgram(program_);
}

void Renderer::create_buffers() {
  glCreateVertexArrays(1, &vao_);
  glCreateBuffers(1, &vbo_);
  glCreateBuffers(1, &ebo_);

  constexpr size_t VBO_SIZE = 8 * 4 * sizeof(float);
  GLbitfield flags =
      GL_MAP_WRITE_BIT | GL_MAP_PERSISTENT_BIT | GL_MAP_COHERENT_BIT;
  glNamedBufferStorage(vbo_, VBO_SIZE, nullptr, flags | GL_DYNAMIC_STORAGE_BIT);
  mapped_ptr_ =
      static_cast<float *>(glMapNamedBufferRange(vbo_, 0, VBO_SIZE, flags));

  glNamedBufferStorage(ebo_, sizeof(CUBE_INDICES), CUBE_INDICES, 0);

  glVertexArrayVertexBuffer(vao_, 0, vbo_, 0, 4 * sizeof(float));
  glVertexArrayElementBuffer(vao_, ebo_);
  glEnableVertexArrayAttrib(vao_, 0);
  glVertexArrayAttribFormat(vao_, 0, 4, GL_FLOAT, GL_FALSE, 0);
  glVertexArrayAttribBinding(vao_, 0, 0);
}

uint32_t Renderer::compile_shader(uint32_t type, const char *src) {
  uint32_t sh = glCreateShader(type);
  glShaderSource(sh, 1, &src, nullptr);
  glCompileShader(sh);
  return sh;
}

bool Renderer::should_close() const { return glfwWindowShouldClose(window_); }
void Renderer::poll_events() { glfwPollEvents(); }

void Renderer::begin_frame() {
  ImGui_ImplOpenGL3_NewFrame();
  ImGui_ImplGlfw_NewFrame();
  ImGui::NewFrame();

  glViewport(0, 0, width_, height_);
  glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

  glUseProgram(program_);
  glEnable(GL_DEPTH_TEST);
  glEnable(GL_MULTISAMPLE);
}

void Renderer::upload_vertices(const float *verts8x4) {
  std::memcpy(mapped_ptr_, verts8x4, 8 * 4 * sizeof(float));
}

void Renderer::draw_cube() {
  glBindVertexArray(vao_);
  glDrawElements(GL_TRIANGLES, 36, GL_UNSIGNED_SHORT, nullptr);
}

void Renderer::draw_debug_gui() {
  const float DISTANCE = 10.0f;
  ImVec2 window_pos = ImVec2((float)width_ - DISTANCE, DISTANCE);
  ImVec2 window_pos_pivot = ImVec2(1.0f, 0.0f);
  ImGui::SetNextWindowPos(window_pos, ImGuiCond_Always, window_pos_pivot);
  ImGui::SetNextWindowBgAlpha(0.35f);

  if (ImGui::Begin("Quin Low-Level Debug", nullptr,
                   ImGuiWindowFlags_NoDecoration |
                       ImGuiWindowFlags_AlwaysAutoResize |
                       ImGuiWindowFlags_NoSavedSettings |
                       ImGuiWindowFlags_NoFocusOnAppearing |
                       ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoMove)) {
    ImGui::Text("--- AVX2 SIMD Engine Telemetry ---");
    ImGui::Separator();
    ImGui::Text("Performance:");
    ImGui::Text("  FPS: %.1f", ImGui::GetIO().Framerate);
    ImGui::Text("  Frame Time: %.3f ms", 1000.0f / ImGui::GetIO().Framerate);
    ImGui::Separator();
    ImGui::Text("Vector Rotation (Axes):");
    ImGui::Text("  X Axis Rad: %.3f", 0.0f);
    ImGui::Text("  Y Axis Rad: %.3f", current_theta_);
    ImGui::Text("  Z Axis Rad: %.3f", 0.0f);
    ImGui::Separator();
    ImGui::Text("Geometry Stream:");
    ImGui::Text("  Active SIMD Block: 8 Verts (Cube)");
    ImGui::Text("  Indices Count: 36 Triangles");
    ImGui::Separator();
    ImGui::Text("Engine Core Info:");
    ImGui::Text("  Projection: AVX2 Perspective Divide");
    ImGui::Text("  Renderer: OpenGL 4.5 Core Profile");

    ImGui::Separator();
    ImGui::Text("Orientation Gizmo:");

    ImDrawList *draw_list = ImGui::GetWindowDrawList();
    ImVec2 p = ImGui::GetCursorScreenPos();
    float size = 35.0f;
    ImVec2 center =
        ImVec2(p.x + ImGui::GetWindowWidth() * 0.5f, p.y + size + 10.0f);

    auto project = [&](float x, float y, float z) -> ImVec2 {
      x *= size;
      y *= size;
      z *= size;
      float pitch_cos = 0.866f;
      float pitch_sin = 0.5f;
      float py = y * pitch_cos - z * pitch_sin;
      return ImVec2(center.x + x, center.y - py);
    };

    float c = std::cos(current_theta_);
    float s = std::sin(current_theta_);

    struct Axis {
      ImVec2 p;
      uint32_t col;
      const char *lbl;
      float z;
    };
    Axis axes[3] = {{project(c, 0, -s), IM_COL32(255, 60, 60, 255), "X", -s},
                    {project(0, 1, 0), IM_COL32(60, 255, 60, 255), "Y", 0.0f},
                    {project(s, 0, c), IM_COL32(100, 150, 255, 255), "Z", c}};

    for (int i = 0; i < 2; ++i) {
      for (int j = i + 1; j < 3; ++j) {
        if (axes[i].z > axes[j].z) {
          Axis tmp = axes[i];
          axes[i] = axes[j];
          axes[j] = tmp;
        }
      }
    }

    for (int i = 0; i < 3; ++i) {
      draw_list->AddLine(center, axes[i].p, axes[i].col, 3.0f);
      draw_list->AddCircleFilled(axes[i].p, 4.0f, axes[i].col);
      draw_list->AddText(ImVec2(axes[i].p.x + 5, axes[i].p.y - 5),
                         IM_COL32(255, 255, 255, 255), axes[i].lbl);
    }

    ImGui::Dummy(ImVec2(size * 2, size * 2 + 20.0f));

    ImGui::Separator();
    ImGui::TextColored(ImVec4(0.85f, 0.65f, 1.0f, 1.0f),
                       "Testing .Quin Programing language");
    ImGui::TextColored(ImVec4(0.65f, 0.85f, 1.0f, 1.0f),
                       "by inbora studio (Dr Chamyoung)");
  }
  ImGui::End();
}

void Renderer::end_frame() {
  ImGui::Render();
  ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());
  glfwSwapBuffers(window_);
}

void Renderer::set_theta(float theta) {
  if (u_theta_ >= 0)
    glUniform1f(u_theta_, theta);
}
