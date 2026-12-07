# 04 — Hướng dẫn đo hiệu năng (dành cho người không rành kỹ thuật)

> Mục tiêu: thu số liệu FPS thật trên điện thoại của bạn để biết máy bị nghẽn ở đâu
> và quyết định tối ưu chỗ nào. Tổng thời gian: ~10 phút.

## 1. Chuẩn bị (một lần)

1. Cài file APK build mới nhất (chứa LTW) vào launcher bạn đang dùng (Zenith/Pojav...).
2. Cấp quyền **"All files access"** (Cho phép truy cập tất cả tệp) cho:
   - **App plugin LTW** (app hiệu năng) — để app đọc/ghi được `/storage/emulated/0/LTW/`.
   - **Launcher** (Zenith/Pojav...) — vì LTW chạy trong tiến trình của launcher;
     thiếu quyền này thì LTW không ghi được dữ liệu. (Phần quyền launcher
     **chưa được xác minh trên máy thật** — nếu vẫn không ghi được, xem mục 5.)
3. Bật telemetry, một trong hai cách:
   - Mở (hoặc để LTW tự tạo) file `/storage/emulated/0/LTW/ltw.conf`, đảm bảo có dòng
     `telemetry=1`. **File này là nguồn cấu hình chính.**
   - Hoặc thêm env `LTW_TELEMETRY=1` trong cài đặt launcher (vẫn hoạt động, nhưng
     chỉ được dùng khi file ltw.conf chưa tồn tại).
4. App plugin LTW: mở app, nó tự tạo các thư mục `LTW/telemetry/`, `LTW/logs/`,
   tự thử ghi một file thử vào `LTW/` và hiện hướng dẫn nếu ghi không được.

## 2. Đường dẫn file số liệu

Mỗi nửa giây, LTW ghi số liệu ra file phiên trong:
```
/storage/emulated/0/LTW/telemetry/telemetry-<ngày-giờ>.json
```
- **Mỗi lần vào game là một file mới** (tên có ngày-giờ) — không bị ghi đè giữa
  các phiên; trong một phiên file được ghi đè liên tục.
- File log của LTW: `/storage/emulated/0/LTW/logs/ltw.log` (tự xoay vòng, giới hạn
  dung lượng). Log khởi động ghi rõ: đường dẫn đang dùng, telemetry bật/tắt,
  nguồn cấu hình, ghi được hay không và lý do.
- Config: `/storage/emulated/0/LTW/ltw.conf`.

## 3. Ba kịch bản đo chuẩn

Làm từng kịch bản, giữa các kịch bản **thoát game rồi vào lại** (mỗi kịch bản
một file `telemetry-*.json` riêng) hoặc **copy file ra nơi khác và đổi tên**
(ví dụ `telemetry-scenario1.json`).

| # | Kịch bản | Cách làm | Thời gian |
|---|----------|----------|-----------|
| 1 | Đứng yên | Vào world, đứng không nhúc nhích, không mở menu | 30 giây |
| 2 | Chạy qua chunk mới | Chạy thẳng liên tục theo một hướng (dùng đường thẳng) | 60 giây |
| 3 | Vùng nhiều cây + nước | Đứng/quay quanh vùng rừng hoặc gần sắp | 30 giây |

## 4. Thông tin phải ghi lại kèm mỗi lần đo

Ghi vào file giấy hoặc note điện thoại, 5 dòng:

```
Máy:            (vd: Samsung A52)
GPU:            (vd: Adreno 619)  — thấy trong mục "About phone" hoặc app GPU info
Launcher:       (vd: Zenhith 2.1 / Pojav 6.4)
Phiên bản MC:   (vd: 1.21.4)
Kịch bản:       1 / 2 / 3
```

Không có 5 dòng này thì số liệu không thể so sánh trước/sau.

## 5. Sự cố: không thấy telemetry-*.json

- Kiểm tra lại ltw.conf có `telemetry=1` chưa, đã khởi động lại game chưa.
- Xem log khởi động: `/storage/emulated/0/LTW/logs/ltw.log` — tìm dòng
  `LTW telemetry: target dir ... NOT writable: <lý do>` để biết lý do
  (thiếu quyền / read-only...).
- LTW tự chuyển sang **đường dẫn dự phòng** khi thư mục chính bị chặn, theo thứ tự:
  1. `/storage/emulated/0/LTW/telemetry/telemetry-*.json` (chính)
  2. `/sdcard/Documents/LTW/telemetry.json` (dự phòng, tự tạo thư mục)
  3. `$LTW_TELEMETRY_FALLBACK_DIR/telemetry.json` (nếu env này được đặt)
  4. `$HOME/telemetry.json` (thư mục dữ liệu riêng của launcher)
  5. `./telemetry.json` (thư mục hiện tại của launcher)

  Vị trí thực tế luôn được in ra log, tìm dòng
  `LTW telemetry: primary path unavailable, writing ... instead`
  hoặc dòng `LTW telemetry: enabled, writing ...` cho biết nơi ghi.
- Cách lấy file ra từ thư mục dữ liệu launcher (dự phòng 4): dùng app quản lý file có
  quyền truy cập `Android/data` (vd: ZArchiver, Material Files) rồi copy file ra
  Downloads; hoặc dùng trình quản lý file của launcher (nhiều launcher có sẵn).
- Vẫn không được: mở issue kèm log khởi động của launcher.

## 6. Gửi kết quả

Gửi kèm: các file `telemetry-*.json` + 5 dòng thông tin ở mục 4.
Chạy `python3 tools/analyze_telemetry.py telemetry-*.json` (nếu có máy tính) hoặc
gửi thẳng file — phía phân tích tự chạy.
