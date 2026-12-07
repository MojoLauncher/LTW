# 03 — Kế hoạch thực thi (TDD, từng bước nhỏ, có rollback)

> Giai đoạn 3. Kỹ năng: `writing-plans`, `test-driven-development`, `ponytail`. **ĐÃ DUYỆT với 5 điều chỉnh (xem § Điều chỉnh đã duyệt).**

## Điều chỉnh đã duyệt (user, áp dụng toàn plan)

1. **B5-A2 (memcpy thiếu offset) là bước ĐẦU TIÊN**: test riêng, 1 commit, làm trước cả telemetry.
2. **Telemetry ghi theo lô (0.5–1s)**: writer thread riêng (pthread), không ghi trên render thread; ghi file tạm + atomic rename; cờ tắt hoàn toàn (`LTW_TELEMETRY` không set = tắt 100%); đo overhead của chính telemetry (tích lũy clock_gettime quanh hot-path call, xuất vào snapshot).
3. **Skill đã xác minh**: 7 skill nêu (graphify, rust-performance, investigate-first, rust-observability, ui-ux-pro-max, gsap-performance, surgical-patch) **KHÔNG có** trong workspace (chỉ-index, cần clone — không có mạng) → không dùng. Dùng inline: test-driven-development, systematic-debugging, verification-before-completion, ponytail, writing-plans.
4. **Mọi bảng trước/sau** phải ghi: thiết bị, GPU, launcher, kịch bản đo. Template:

   | Bước | Thiết bị | GPU | Launcher | Kịch bản | Trước | Sau | Delta |
   |---|---|---|---|---|---|---|---|
   | A1 | (chưa đo) | | | MC 1.21 world + 2 phút di chuyển | | | |

   Số liệu chỉ điền từ LTW_TELEMETRY đo thật trên máy; trống = chưa đo, không bịa.
5. **A5, A6 chỉ làm khi telemetry xác nhận** (đã ghi trong bảng A). **UI dùng đúng framework hiện có** của app plugin: Android View + Canvas, minSdk 21, 0 dependency mới.

Ba nhánh song song: **(A)** tối ưu lõi renderer, **(B)** telemetry, **(C)** UI app plugin. Thứ tự: B-trước-A (có số đo rồi mới tối ưu), C song song sau B. Mọi bước: 1 commit, có flag rollback, không đổi hành vi GL mặc định.

## B. Telemetry (làm trước)

| # | Bước | Chi tiết | Hoàn thành khi | Rollback |
|---|---|---|---|---|
| B1 | Khung telemetry opt-in | `telemetry.c/h`: ring buffer 1024 frame-time (uint16 µs, **0 cấp phát trong hot path**), counters đã có (stats.c) mở rộng: đếm `glGetIntegerv`/draw, draw call per path, shader compile time, upload bytes, GL error events | unit test (host gcc, stub GL) đo ring wrap + quantile đúng | flag `LTW_TELEMETRY=off` mặc định |
| B2 | Chỉ số tổng hợp | FPS trung bình/tức thời, **1% low / 0.1% low** (quantile frametime), stability score = `100 − jitter% − spike%` (jitter = std/mean, spike = frame > 2×median), nhãn nghẽn: CPU-bound (CPU frame cao, GPU idle) / GPU-bound / shader-compile / upload | test tính toán trên dataset cố định | — |
| B3 | CPU vs GPU time | dùng timer query có sẵn (`query.c`, `LTW_ENABLE_TIMER_QUERY`): 1 query/frame, đọc trễ 2 frame | test vòng đời query giả | opt-in |
| B4 | Export JSON snapshot (batched) | writer thread pthread riêng, đánh thức mỗi 500–1000ms, **drain ring trên writer thread (không phải render thread)**; ghi `telemetry.json.tmp` rồi `rename()` atomic vào path env **`LTW_TELEMETRY_FILE`** (mặc định `/sdcard/Documents/LTW/telemetry.json`); **kill switch**: `LTW_TELEMETRY` không set → không thread, không ghi, hot-path chỉ 1 nhánh kiểm tra bool | test JSON parse lại + test rename atomic + test kill switch | env không set → tắt hoàn toàn |
| B5 | Event log | ring sự kiện: shader compile >50ms, GL error, ring fallback, crash context — timestamp µs | test ring event | — |

**Kênh dữ liệu app↔game (giả định cần duyệt)**: LTW chạy trong process launcher, plugin app là process riêng → giao tiếp bằng **file JSON trên /sdcard** (B4) + plugin app dùng `MANAGE_EXTERNAL_STORAGE` (toggle 1 lần). Phương án bị loại: broadcast JNI (phức tạp), logcat (Android chặn đọc log app khác). *Giả định: chấp nhận xin quyền lưu trữ cho plugin app.*

## A. Tối ưu renderer (sau khi B có số đo)

| # | Bước | Đối ứng bottleneck | Test trước | Hoàn thành khi | Rollback |
|---|---|---|---|---|---|
| A1 | Track element-array binding | B1 | test `get_buffer_index(GL_ELEMENT_ARRAY_BUFFER)` + update ở `glBindBuffer` (main.c:504) | 3 call-site bỏ `glGetIntegerv` (basevertex.c:94,135; multidraw.c:42), dùng `bound_buffers[9]`; telemetry đếm = 0 | `LTW_NO_ELEMENT_TRACKING=1` → query lại như cũ |
| A2 | **(LÀM ĐẦU TIÊN)** Sửa bug memcpy offset | B5 | test `concat_shader_sources` với 2+ chuỗi → nội dung ghép đúng + đúng tổng độ dài | test fail trước fix, pass sau; hành vi count>1 đúng | revert commit |
| A3 | Cache patched-link shader | B3-1 | test: link 2 lần liên tiếp → chỉ compile 1 lần (đếm qua telemetry event) | không malloc/compile khi colorbindings + source không đổi | flag `LTW_NO_LINK_CACHE=1` |
| A4 | Cache conversion theo hash source | B3-2 | test hash trùng → không gọi `optimize_shader` lần 2 | FNV-1a 64-bit map; invalidate khi glShaderSource | flag riêng |
| A5 | Fast-path MultiDrawArrays (điều kiện) | B2 | telemetry B xác nhận N lớn mới làm | giảm draw call thực | flag |
| A6 | PBO staging upload (điều kiện) | B4 | telemetry xác nhận spike upload | upload qua PBO + fence | flag, mặc định off |

Mỗi bước A đo trước/sau bằng telemetry (kịch bản: MC 1.21 world load + 2 phút di chuyển), ghi bảng vào PR.

## C. UI app plugin (Android, không thêm dependency)

> Kỹ năng: `impeccable` (nguyên tắc UX/typography/contrast/touch ≥48dp), `gsap-performance` (chỉ tinh thần animation nhẹ — dùng Android `ValueAnimator`/Canvas, không phải web). **Kỹ năng gsap/impeccable là web-oriented → áp nguyên tắc, hiện thực bằng Android View + Canvas tự vẽ (ponytail: 0 dependency mới).**

| # | Màn hình | Nội dung | Nguồn dữ liệu |
|---|---|---|---|
| C1 | Tổng quan | FPS hiện tại/tb, 1% low, stability score, nhãn "đang nghẽn ở: …" | JSON B4, poll 1 Hz |
| C2 | Biểu đồ | FPS/frametime theo thời gian, tô spike, kéo/zoom, so phiên (giữ 5 phiên gần nhất) | chuỗi snapshot JSON |
| C3 | Phân tích | timeline tô màu loại nghẽn + khuyến nghị ("giảm render distance", "tắt texcache để debug"…) | nhãn từ B2 |
| C4 | Cấu hình | preset Tiết kiệm/Cân bằng/Hiệu năng = bộ env LTW_*; mỗi tham số có mô tả; nút reset | ghi env vào config plugin hiện có (strings.xml) |
| C5 | Log/Lỗi | lọc info/warn/error, tìm kiếm, nhóm trùng, **xuất file chia sẻ** (ACTION_SEND) | event log B5 trong JSON |

Dark mode mặc định, theme Material đơn sắc; chart vẽ Canvas offscreen khi zoom.

## Thứ tự thực thi sau duyệt

```
A2 (memcpy fix, 1 commit đầu)  →  B1→B2→B4(writer thread)→B3  →  (C1+C4 song song)  →  A1→A3→A4  →  (A5, A6 CHỈ khi telemetry xác nhận)  →  C2→C3→C5  →  Giai đoạn 7
```

Mốc đo lại: sau B (baseline), sau A từng bước (so sánh), cuối cùng (báo cáo).

## Rủi ro tổng

1. Ring/fence hiện có đã tốt; A1 là thay đổi state-tracking → bắt buộc flag rollback + test khi `glGet per-draw` vẫn bật.
2. File JSON trên /sdcard phụ thuộc quyền — nếu user từ chối All-files-access, UI chỉ đọc được qua xuất log thủ công (giảm functionality, không vỡ render).
3. Chưa đo được trên thiết bị thật trong sandbox — mọi "cải thiện %" phải chờ số LTW_TELEMETRY từ máy bạn; các mốc chỉ cam kết "không chậm hơn" + counter chứng minh loại bỏ round-trip.
