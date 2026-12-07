# 01 — Code map: LTW-Recode

> Giai đoạn 1 — chỉ đọc, không sửa code. Số liệu: `wc -l` ngày 2026-12-07, branch `vibe/optimize-renderer-bccd4f` @ `5dbb068`.

## 1. Tổng quan dự án

- **Bản chất**: LTW (Large Thin Wrapper) — thư viện Android `.so` dịch OpenGL Core → OpenGL ES 3.x để chạy Minecraft Java trên Android, đóng gói kèm **plugin APK** cho các launcher (ZalithLauncher2 / FCL / Zenith).
- **Ngôn ngữ**: C (tinywrapper, ~6.369 dòng .c+.h) + C++ vendored (`glsl_optimizer/`, `vgpu_shaderconv/shaderconv.c` 1.729 dòng).
- **Build**: Gradle 8.5 + AGP 7.4.1 + NDK **28.2.13676358** (pinned `ltw/build.gradle`), CMake 3.22.1, minSdk 21, compileSdk 33/34, ABI: arm64-v8a, armeabi-v7a, x86, x86_64 (không `abiFilters`).
- **Quyết định phạm vi (Giai đoạn 0)**: giữ C, **không port Rust** → các skill Rust chỉ dùng ở mức review tham khảo; tối ưu trung tính GPU (Adreno/Mali/Xclipse đều có thể gặp); MC 1.21+ → hot path là `glDrawElementsBaseVertex` / `glMultiDrawElementsBaseVertex` (MC 1.20+ dùng đường vẽ indirect/basevertex); launcher: ZalithLauncher2 + FCL.

## 2. Bảng file → vai trò

| File (ltw/src/main/tinywrapper/) | Dòng | Vai trò | Hàm/struct chính |
|---|---|---|---|
| `proc.c` | 90 | Tải host EGL, bơm bảng hàm | `eglGetProcAddress` (dòng 65) — trả override nếu nằm trong `es3_overrides.h`, còn lại forward host (dòng 85); `init_es3_proc` resolve 299 `GLESFUNC` |
| `es3_functions.h` | 299 | Bảng con trỏ hàm GLES | `es3_functions` struct |
| `es3_overrides.h` | 149 | 113 hàm GL được LTW chặn | macro `GLESOVERRIDE` |
| `egl.c` / `egl.h` | 300/111 | Vòng đời context, swap hook | `init_context` (egl.c:38), `free_context` (egl.c:76), `eglSwapBuffers` (egl.c:32) — hook fence + stats; `context_t` (egl.h:75-108) |
| `main.c` | 715 | Override texture/buffer/misc | `glTexImage2D`, `glTexParameteri` (depth-type cache), `glBindTexture`, `glClearTexImage` emulation, `get_buffer_index` (main.c:466) |
| `basevertex.c` | 159 | Dịch DrawElements(BaseVertex) → DrawElementsIndirect | `submit_indirect` (dòng 62), `glDrawElementsBaseVertex` (105), `glMultiDrawElementsBaseVertex` (117) |
| `multidraw.c` | 93 | glMultiDraw* | `glMultiDrawArrays` (10-21 loop glDrawArrays), `glMultiDrawElements` (38-77: gộp index vào ring), `glMultiDraw*Indirect` (79-93 passthrough) |
| `streamring.c/h` | 85/34 | Ring buffer streaming (commit 2494cd0) | `stream_ring_alloc` (c.53), fence tại `eglSwapBuffers` qua `ltw_stream_rings_frame` (c.80) |
| `framebuffer.c` | 316 | FBO + drawBuffers cache | `glDrawBuffers` cache skip (115-119) |
| `of_buffer_copier.c` | 248 | glTexSubImage2D với unpack state + internal-format cache | đường es31 (125-150) |
| `texcache.c` | 83 | Cache internal-format/depth-type theo texture | `texcache_get/record/invalidate` |
| `shader_wrapper.c` | 221 | Dịch + patch shader | `glLinkProgram` (95): tạo shader mới + compile **mỗi lần link** (124-131); `glShaderSource` (175): `optimize_shader` mỗi lần set source; bug memcpy thiếu `offset +=` (189-191) |
| `vgpu_shaderconv/shaderconv.c` | 1729 | Rewriter GLSL (switch/case GLSL ES) | `ConvertShaderVgpu` (30), `FindAndCorrect` (194) — không có cache kết quả |
| `glsl_optimizer/` | vendored | GLSL optimizer (Mesa-derived) | dùng qua `optimize_shader` |
| `glformats.c` | 519 | Mapping format/type | `is_unpack_compatible`, proxy formats |
| `unpack.c` | 294 | GL_UNPACK state emulation | `apply_unpack_state_to_hw` |
| `vertexattrib.c` | 258 | glVertexAttrib* → glVertexAttribI*/generic | |
| `blending.c` | — | glBlendEquationi* cho ES3.0 | |
| `query.c` | 43 | Timer query giả | |
| `stats.c/h` | 155/24 | Bộ đo opt-in | `ltw_stats_frame` (c.103) |
| `env.c`, `string_utils.c`, `stubs.c`, `stubdefs.h`, `conversion.h`, `GL/*.h` | — | Tiện ích / stub cho hàm desktop-only | |

**App plugin** (`renderer-plugin/`): Android app không code Java ngoài `MainActivity.java` (launcher-scan requirement); manifest khai `fclPlugin_V2` + `fclPlugin`; config JSON trong `res/values/strings.xml` (12 env entries).

**CI**: `.github/workflows/build-apk.yml` (JDK 17, NDK pinned, build `:wrapper` + `:ltw` + `:renderer-plugin`, upload 3 artifact), `android.yml` (JDK 11, AAR + plugin APK).

## 3. Sơ đồ luồng dữ liệu

```
Minecraft Java (LWJGL gọi GL desktop)
   │  (chạy trong process của launcher)
   ▼
eglGetProcAddress [proc.c:65]  ← LTW chặn entry point
   │
   ├─ override (113 hàm, es3_overrides.h) ──┐
   │    • basevertex.c: ring write → glDrawElementsIndirect  (điểm cấp phát: streamring.c:53)
   │    • multidraw.c: gộp index → ring                      (điểm copy: multidraw.c:66-68)
   │    • shader_wrapper.c: convert/patch GLSL               (điểm compile: 124-131)
   │    • main.c/of_buffer_copier.c: texcache tránh glGetTexLevelParameteriv
   │    • streamring.c:80: fence mỗi frame
   ▼
es3_functions.* (proc.c:33-36, resolve qua host driver)
   ▼
GLES driver (Adreno/Mali/Xclipse) → GPU
   ▼
eglSwapBuffers [egl.c:32] → host swap → ltw_stream_rings_frame + stats/glerror drain
```

Điểm đồng bộ hiện có: fence ring (streamring.c:41-52), `glClientWaitSync` khi wrap, `glGetError` drain (egl.c:36-40, opt-in), `glGetIntegerv(GL_ELEMENT_ARRAY_BUFFER_BINDING)` **mỗi draw** (basevertex.c:94,135; multidraw.c:42).

## 4. Ghi chú phạm vi đọc

- Đã đọc 100% file .c/.h của `tinywrapper/` (lõi LTW) — đúng phạm vi "translation layer".
- `glsl_optimizer/` là vendored Mesa code (~30k dòng): đọc ở mức interface (`optimize_shader`, entry points), không audit toàn bộ — đánh dấu **chưa xác minh chi tiết bên trong**.
- Java của `wrapper/` (demo app) không thuộc luồng render.
