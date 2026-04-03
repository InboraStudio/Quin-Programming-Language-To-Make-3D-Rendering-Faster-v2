# The Quin Programming Language

Quin is a domain-specific programming language and virtual machine architecture designed exclusively for high-performance, CPU-side SIMD mathematical transformations synchronously coupled with an OpenGL 4.5 rendering pipeline. 

Designed by **inbora studio (Dr Chamyoung)**, Quin strips away the overhead of general-purpose language bindings and exposes the raw computational throughput of Advanced Vector Extensions 2 (AVX2) directly to user-defined scripts.
<img width="1455" height="894" alt="image" src="https://github.com/user-attachments/assets/cbe001f3-35f9-4f43-8125-bc413ced4c2f" />


## Mathematical Architecture

Unlike traditional interpreted languages that operate sequentially on scalar data, the Quin Virtual Machine executes spatial instructions across highly parallelized 256-bit registers. 

### SIMD Rotation Matrix Pipeline
All geometry transformations in Quin bypass the GPU scalar pipelines, instead opting for raw CPU utilization prior to vertex buffer uploads. When a `y35` instruction is evaluated, the VM translates it into an angular rotation `θ = 1.0 * (π / 180)` and applies a discrete rotation matrix to the 3D local-space geometry.

For a standard rotation matrix $R_y(\theta)$ evaluating $[x, y, z]$ coordinates:
```math
R_y(\theta) = \begin{bmatrix} 
\cos\theta & 0 & \sin\theta \\
0 & 1 & 0 \\
-\sin\theta & 0 & \cos\theta
\end{bmatrix}
```

In the Quin AVX2 Backend (`simd_math::rotate_y_avx2`), these structures are expanded spatially into `__m256` 8-float chunks. By loading the geometry spanning $X=[x_0, ... x_7]$ and $Z=[z_0, ... z_7]$ natively into continuous memory blocks, the engine computes 8 distinct matrix multiplications in a single hardware cycle:

```cpp
__m256 sin_a = _mm256_set1_ps(std::sin(theta));
__m256 cos_a = _mm256_set1_ps(std::cos(theta));

// x' = x * cos(theta) + z * sin(theta)
__m256 new_x = _mm256_add_ps(_mm256_mul_ps(x, cos_a), _mm256_mul_ps(z, sin_a));
// z' = -x * sin(theta) + z * cos(theta)
__m256 new_z = _mm256_add_ps(_mm256_mul_ps(x_neg, sin_a), _mm256_mul_ps(z, cos_a));
```

## System Components

1. **Fixed-Width Zero-Allocation Lexer:** Scans the `.quin` script linearly, emitting tokens entirely within a pre-allocated stack-friendly memory arena. No heap dynamic allocations (`std::malloc`/`new`) occur during runtime execution.
2. **Bytecode Compiler:** Converts raw syntax AST directly into compact CPU operation codes (Opcodes).
3. **VM Yield Architecture:** Allows non-blocking execution iteration. The VM retains a persistent Instruction Pointer (`ip_`) alongside an `AYU` (Asynchronous Yield Unit) instruction, allowing execution to cleanly halt and return to the main thread for hardware V-Sync rasterization.

## Build Instructions (Windows / MSVC)

**Requirements**:
- CMake 3.25+
- Visual Studio 2022 (MSVC v143+)
- AVX2 Compatible Processor

**Generation and Compilation**:
```bash
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

**Running the Engine**:
```bash
.\build\Release\quin_renderer.exe
```

By Dr chamyoung
Readme Generate By Gemini 3 Pro

## License
Proprietary Engine Architecture developed by inbora studio.
