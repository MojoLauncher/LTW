# 04 — Hướng dẫn đo hiệu năng (dành cho người không rành kỹ thuật)

> Mục tiêu: thu số liệu FPS thật trên điện thoại của bạn để biết máy bị nghẽn ở đâu
> và quyết định tối ưu chỗ nào. Tổng thời gian: ~10 phút.

## 1. Chuẩn bị (một lần)

1. Cài file APK build mới nhất (chứa LTW) vào launcher bạn đang dùng (Zenhith/Pojav...).
2. Trong phần cài đặt env của launcher (mục "Environment variables" / "Biến môi trường"),
   thêm 1 dòng mới:
   ```
   LTW_TELEMETRY = 1
   ```
3. Cấp quyền lưu trữ cho launcher nếu nó hỏi (Allow access to media / All files access).

## 2. Đường dẫn file số liệu

Mỗi nửa giây, LTW ghi số liệu ra file:
```
/sdcard/Documents/LTW/telemetry.json
```
- File luôn bị **ghi đè** bởi số liệu mới nhất — nếu muốn giữ lại một lần đo, hãy
  **sao chép/di chuyển file ra chỗ khác ngay sau khi chơi xong** (dùng app quản lý file).
- Nếu file không xuất hiện: xem mục "Sự cố" cuối trang.

## 3. Ba kịch bản đo chuẩn

Làm từng kịch bản, giữa các kịch bản **copy file telemetry.json ra nơi khác** và
đổi tên cho khớp (ví dụ `telemetry-scenario1.json`).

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

## 5. Sự cố: không thấy telemetry.json

- Kiểm tra lại đã thêm `LTW_TELEMETRY=1` chưa, đã khởi động lại game chưa.
- LTW tự chuyển sang **đường dẫn dự phòng** khi thư mục chính bị chặn, theo thứ tự:
  1. `/sdcard/Documents/LTW/telemetry.json` (chính)
  2. `$LTW_TELEMETRY_FALLBACK_DIR/telemetry.json` (nếu env này được đặt)
  3. `$HOME/telemetry.json` (thư mục dữ liệu riêng của launcher)
  4. `./telemetry.json` (thư mục hiện tại của launcher)

  Vị trí thực tế luôn được in ra log khởi động của launcher, tìm dòng:
  `LTW telemetry: primary path unavailable, writing ... instead`
  hoặc dòng `LTW telemetry: enabled, writing ...` cho biết nơi ghi.
- Cách lấy file ra từ thư mục dữ liệu launcher (dự án 3): dùng app quản lý file có
  quyền truy cập `Android/data` (vd: ZArchiver, Material Files) rồi copy file ra
  Downloads; hoặc dùng trình quản lý file của launcher (nhiều launcher có sẵn).
- Vẫn không được: mở issue kèm log khởi động của launcher.

## 6. Gửi kết quả

Gửi kèm: các file `telemetry-*.json` + 5 dòng thông tin ở mục 4.
Chạy `python3 tools/analyze_telemetry.py telemetry-*.json` (nếu có máy tính) hoặc
gửi thẳng file — phía phân tích tự chạy.
