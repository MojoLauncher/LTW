# 02 — Điểm nghẽn (evidence-based, xếp hạng theo tác động ÷ công sức)

> Giai đoạn 2 — chỉ phân tích. Cột "Đo xác nhận" = cách kiểm chứng bằng telemetry của Giai đoạn 4. Mức tin cậy: **CAO** = đọc trực tiếp code; **TB** = suy luận kiến trúc; **chưa xác minh** = cần đo.

## B1. `glGetIntegerv` round-trip mỗi draw call — **Cao**

- **Bằng chứng**: `basevertex.c:94` và `basevertex.c:135` gọi `es3_functions.glGetIntegerv(GL_ELEMENT_ARRAY_BUFFER_BINDING, &elementbuffer)` **trước mỗi draw**; `multidraw.c:42` tương tự cho `glMultiDrawElements`.
- **Vì sao tệ**: `glGetIntegerv` trên nhiều driver (Mali) bắt đồng bộ pipeline; MC 1.21 gọi `glMultiDrawElementsBaseVertex` hàng nghìn lần/frame → hàng nghìn round-trip CPU↔driver mỗi frame.
- **Khoảng trống đã có sẵn**: `context_t.bound_buffers[9]` (`egl.h:97`) đã track 9 target (`main.c:466-475`: ARRAY/COPY_READ/COPY_WRITE/PIXEL_PACK/PIXEL_UNPACK/TRANSFORM_FEEDBACK/UNIFORM/SSBO/DRAW_INDIRECT) nhưng **thiếu** index cho `GL_ELEMENT_ARRAY_BUFFER` → chỉ cần thêm 1 slot + update trong `glBindBuffer` (`main.c:504-506`).
- **Ảnh hưởng ước tính**: Cao (ước lượng — chưa đo). **Tin cậy**: CAO (code).
- **Đo xác nhận**: đếm `glGetIntegerv` gọi/frame (telemetry event counter); so frame-time trước/sau khi bỏ.
- **Sửa đề xuất**: track element binding trong `bound_buffers[9]`; fallback `glGetIntegerv` khi flag `LTW_NO_ELEMENT_TRACKING=1`. Rủi ro: state track lệch nếu driver tự đổi binding (glGet per-draw có thể bỏ khi flag tắt) — giữ rollback flag.
- **Công sức**: thấp.

## B2. `glMultiDrawArrays` phát từng draw riêng lẻ — **Trung bình-Cao**

- **Bằng chứng**: `multidraw.c:10-21` — vòng `for` gọi `es3_functions.glDrawArrays(mode, first[i], count[i])` cho từng primcount, không gộp (comment gốc: không muốn merge VBO).
- **Ảnh hưởng**: nếu MC 1.21 dùng đường này cho chunk không-indexed → 1 call của game thành N draw call driver. **Tin cậy**: TB (phụ thuộc MC path thực tế — **chưa xác minh** tần suất).
- **Đo xác nhận**: telemetry đếm `issued` (multidraw.c:20) và tổng draw call/frame; nếu N lớn (~100+) → ưu tiên.
- **Sửa đề xuất**: nếu `first[]` liên tục có thể dùng `glMultiDrawArraysEXT` khi extension có; nếu không, giữ nguyên (merge buffer = rủi ro lớn). Rủi ro: thấp (chỉ thêm fast-path).
- **Công sức**: trung bình.

## B3. Shader: compile lại khi link + không cache conversion — **Trung bình**

- **Bằng chứng 1**: `shader_wrapper.c:95-150` — `glLinkProgram` **luôn** tạo shader fragment mới + `glCompileShader` (124-131) để patch `glFragData` locations, mỗi lần link, kể cả đã patch trước đó cho cùng bộ (colorbindings, source). malloc + memcpy mỗi link (105-107).
- **Bằng chứng 2**: `shader_wrapper.c:188-193` — `optimize_shader` (glsl_optimizer + vgpu rewrite `shaderconv.c:30`) chạy **mỗi lần `glShaderSource`**, không memoize theo hash nguồn. **Tin cậy**: CAO (code).
- **Ảnh hưởng**: ổn định FPS không bị, nhưng gây **stall lần đầu** (world join / resource reload) — stutter khi vào thế giới. MC 1.21 compile hàng trăm shader lúc nạp.
- **Đo xác nhận**: telemetry event "shader compile" kèm thời gian (Giai đoạn 4 sẽ đo qua bao quanh `glCompileShader`).
- **Sửa đề xuất**: cache kết quả patch theo `(program, colorbindings-mask)` → chỉ compile lại khi thay đổi thật; cache conversion theo hash FNV của source. Rủi ro: thấp-ít (cache invalidate khi glShaderSource lại); behavior giữ nguyên vì đầu vào giống nhau.
- **Công sức**: trung bình.

## B4. Texture upload đồng bộ qua đường `glTexSubImage2D` emulation — **Thấp-Trung bình**

- **Bằng chứng**: `of_buffer_copier.c:125-150` — đường es31 query internal-format (có cache `texcache`, hit đã đếm), rồi `apply_unpack_state_to_hw` + upload thật; `glTexImage2D` tương tự `main.c`. Không có PBO staging async.
- **Ảnh hưởng**: spike khi chunk atlas upload lớn; MC thường upload ở thread phụ nhưng vẫn chung GL context (bị serialize). **Tin cậy**: TB.
- **Đo xác nhận**: đếm bytes/frame window + `stats_upload_bytes` hiện có (stats.c) — nếu spike frame time khớp frame có upload lớn → xác nhận.
- **Sửa đề xuất**: hoãn — chỉ làm nếu telemetry xác nhận; PBO staging là thay đổi lớn (rủi ro cao), cần flag riêng. **Công sức**: cao → đặt sau.

## B5. Bug đúng đắn phát hiện khi đọc (không phải perf, nhưng phải sửa)

- **Bằng chứng**: `shader_wrapper.c:189-191` — vòng `memcpy(&target_string[offset], string[i], SRC_LEN(i))` **không hề tăng `offset`** → nếu `count > 1` (MC/LWJGL chia shader thành nhiều chuỗi, ít gặp nhưng GL cho phép), các chuỗi sau **ghi đè đầu buffer** → shader sai/đứt.
- **Tin cậy**: CAO (code). **Sửa**: cộng `offset += SRC_LEN(i)`. Rủi ro: ~0 (sửa đúng ngữ nghĩa gốc). Đi kèm test nhỏ trong plan.

## B6. Đã xử lý từ trước (đối chứng, không lặp lại)

- Per-draw `glBufferData(GL_STREAM_DRAW)` → ring buffer (commit 2494cd0, `basevertex.c:62-88`, `multidraw.c:48-59`).
- Tex-format driver query → `texcache` (main.c:302-312, of_buffer_copier.c:135-142).
- `glDrawBuffers` rebind thừa → cache (framebuffer.c:115-119).
- Build flags: LTO + Release + NEON (CMakeLists.txt).

## B7. Ngoài tầm với của LTW (ghi nhận, không làm)

- Thermal throttling / big.LITTLE affinity: nằm ở launcher/OS; telemetry có thể **đọc** `/sys/devices/system/cpu/cpu*/cpufreq/scaling_cur_freq` (chưa xác minh đọc được trên mọi thiết bị) để gắn nhãn "thermal" — không can thiệp.
- GC của JVM launcher: không thuộc LTW.
