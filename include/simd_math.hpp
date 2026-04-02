#pragma once
#include <cmath>
#include <immintrin.h>


namespace simd_math {

inline void rotate_y_avx2(float *__restrict verts, float theta) noexcept {
  const float c = std::cos(theta);
  const float s = std::sin(theta);

  const __m256 vc = _mm256_set1_ps(c);
  const __m256 vs = _mm256_set1_ps(s);

  float x_vals[8], z_vals[8];
  for (int i = 0; i < 8; ++i) {
    x_vals[i] = verts[i * 4 + 0];
    z_vals[i] = verts[i * 4 + 2];
  }

  __m256 vx = _mm256_loadu_ps(x_vals);
  __m256 vz = _mm256_loadu_ps(z_vals);

  __m256 new_x = _mm256_fmadd_ps(vc, vx, _mm256_mul_ps(vs, vz));
  __m256 new_z = _mm256_fmadd_ps(
      vc, vz, _mm256_mul_ps(_mm256_sub_ps(_mm256_setzero_ps(), vs), vx));

  _mm256_storeu_ps(x_vals, new_x);
  _mm256_storeu_ps(z_vals, new_z);

  for (int i = 0; i < 8; ++i) {
    verts[i * 4 + 0] = x_vals[i];
    verts[i * 4 + 2] = z_vals[i];
  }
}

inline void perspective_divide_avx2(float *__restrict verts, float fov_rad,
                                    float aspect, float near_z,
                                    float far_z) noexcept {
  const float f = 1.0f / std::tan(fov_rad * 0.5f);
  const float rng = 1.0f / (near_z - far_z);

  const __m256 vf = _mm256_set1_ps(f / aspect);
  const __m256 vf_y = _mm256_set1_ps(f);
  const __m256 vz_a = _mm256_set1_ps((far_z + near_z) * rng);
  const __m256 vz_b = _mm256_set1_ps(2.0f * far_z * near_z * rng);

  float x_vals[8], y_vals[8], z_vals[8], w_vals[8];
  for (int i = 0; i < 8; ++i) {
    x_vals[i] = verts[i * 4 + 0];
    y_vals[i] = verts[i * 4 + 1];
    z_vals[i] = verts[i * 4 + 2];
    w_vals[i] = verts[i * 4 + 3];
  }

  __m256 vx = _mm256_loadu_ps(x_vals);
  __m256 vy = _mm256_loadu_ps(y_vals);
  __m256 vz = _mm256_loadu_ps(z_vals);

  __m256 ox = _mm256_mul_ps(vf, vx);
  __m256 oy = _mm256_mul_ps(vf_y, vy);
  __m256 oz = _mm256_fmadd_ps(vz_a, vz, vz_b);
  __m256 ow = _mm256_sub_ps(_mm256_setzero_ps(), vz);

  _mm256_storeu_ps(x_vals, ox);
  _mm256_storeu_ps(y_vals, oy);
  _mm256_storeu_ps(z_vals, oz);
  _mm256_storeu_ps(w_vals, ow);

  for (int i = 0; i < 8; ++i) {
    verts[i * 4 + 0] = x_vals[i];
    verts[i * 4 + 1] = y_vals[i];
    verts[i * 4 + 2] = z_vals[i];
    verts[i * 4 + 3] = w_vals[i];
  }
}

static constexpr float DEG35_RAD = 35.0f * 3.14159265358979323846f / 180.0f;

} // namespace simd_math
