# Hotfix V5.4.1 — VRAM (06/12/2026)

- Dựa trên VRAM-Diagnostic-Tool v1.0 READ_ONLY: 7 hộp thoại #32770 thuộc Mir4G.exe, nút OK ID=2, 6 texture và 1 rendering resource. V5.4 loại ID=2 và chỉ nhận texture; V5.4.1 sửa cả hai.
- ID=2 chỉ được nhận nếu nhãn OK/xác nhận đọc được, là pushbutton trực tiếp của dialog #32770, duy nhất, bật và có chữ ký lỗi VRAM gây thoát game. Không nhận Cancel hoặc nhãn rỗng. Giữ xác minh PID, thời gian sinh, đường dẫn chuẩn, user/session và các điều kiện tạm dừng cũ. Thêm đường dẫn RenderScale đã chọn vào danh sách đường dẫn tin cậy chính xác.
- Với ID=2: thử BM_CLICK, WM_COMMAND với ID thực, WM_CLOSE, BM_CLICK đồng bộ có timeout, SC_CLOSE. Nếu vẫn còn, chờ tối thiểu 60 giây rồi xác minh lại và thử vòng mới. Không kích chuột màn hình, không kill game, không đổi FPS/đồ họa. Bộ đếm chỉ tăng khi HWND biến mất theo quy tắc xác nhận cũ.
- Cài Agent mới trên một máy thử trước; xác minh tiêu đề V5.4.1 và menu FPS / ĐỒ HỌA. Nếu vẫn thấy V5.3.0 hoặc V5.4.0 thì thoát Agent cũ và kiểm tra EXE đã được thay thế. Giữ nguyên cấu hình và khóa. Master V5.4 tương thích giao thức; không cần nâng Master ngay để sửa popup.
- Test portable 24/24 và UBSan 2/2 cho VRAM. Chưa chạy MSVC/Inno Setup/Windows MIR4 thật. Log chỉ đọc không ghi lại hoạt động nội bộ của Agent; chưa xác minh thành công đóng popup thực tế. Đóng popup không khắc phục thiếu VRAM hoặc chứng minh game phục hồi.

---

# MANAGERMIR4 V5.4.0 — FPS / ĐỒ HỌA MIR4

**Nền:** đúng ZIP MANAGERMIR4v5.3 được cung cấp. Tích hợp nguyên DLL RenderScaleDX11 1.1 x64 có SHA-256 `f7b254eab58124c224cc954985f1e6270c2c14aaddfe348bb2dd5e3eb279c5f1`. Không thay đổi cơ chế RenderScale/DXGI của DLL gốc. DLL được nhúng trong Agent, không cần chạy Run.cmd hoặc PowerShell riêng. Mã nguồn DLL gốc vẫn ở ZIP RenderScaleDX11_1.1 do người dùng cung cấp; không dùng DLL biên dịch lại khác byte trong bản này.

## 1. Cài đặt và nâng cấp

- ZIP nguồn có đúng 100 file (kể cả `.github`). Giải nén vào thư mục gốc repo. Upload nội dung thư mục, không upload nguyên ZIP; nếu dùng repo cũ, các tài liệu lịch sử đã được gộp trong LICH-SU-PHIEN-BAN.md và TESTING.md. Chạy workflow `Build Windows All In One x64`; artifact `MANAGERMIR4v5.4.0-All-In-One-x64` chỉ xuất hiện sau bước build/test/installer thành công.
- Cài đè `PhamHung-Agent-Setup.exe` trước trên một máy thử, sau đó `PhamHung-Master-Setup.exe` trên máy chính. Cùng tài khoản Windows như trước, không gỡ registry hoặc tạo lại khóa. Không cài đè trong khi đang UPDATE GAME/TOOL MIR.
- Giữ bộ cài v5.3 và sao lưu dữ liệu trước. Nếu đã cài RenderScale phiên bản khác, dùng đúng công cụ cũ để khôi phục trước; Agent không ghi đè DLL lạ. Không chạy RenderScale độc lập và Manager đổi cùng file cấu hình đồng thời.

## 2. Máy con (Agent)

Mở menu trên thanh menu **FPS / ĐỒ HỌA MIR4**. Các nút/liên kết cũ vẫn ở vị trí ban đầu. Menu mới độc lập, không thay đổi cửa sổ chính.

1. Chọn `Dùng đường dẫn Mir4global đã liên kết` nếu đường dẫn đó là Mir4G.exe thật. Nếu liên kết Mir4global dùng launcher hoặc EXE khác, chọn `Chọn Mir4G.exe riêng...` và chỉ tới EXE thực tế trong thư mục game, ví dụ `C:\Wemade\Mir4Global\Mir4Client\MirMobile\Binaries\Win64\Mir4G.exe` (đường dẫn thực tế có thể khác). Không chọn Mir4Launcher.exe. Đường dẫn RenderScale đã xác nhận được lưu riêng, không thay thế đường dẫn tự mở game hoặc đường dẫn Launcher trước đây. Nếu di chuyển game, chọn lại trong menu.
2. **Cài lần đầu:** tắt chế độ tự động XT, TINKER, Mir4 trên Agent; bảo đảm XT/TINKER không tự mở game và đóng toàn bộ game thủ công. Chọn `Áp dụng FPS GAME` → 10 FPS (hoặc mức mong muốn). Agent cài nguyên DLL 1.1 tại thư mục Mir4G.exe, mặc định scale 100%. Hoặc chọn `Áp dụng / khôi phục đồ họa` để cài với scale mong muốn, mặc định FPS 10. Nếu DLL đúng bản đã cài sẵn và cấu hình hợp lệ, không cần cài lại.
3. Mở thử 1 game thủ công. Chọn `Kiểm tra cấu hình / đọc log`. Xác nhận log `PROXY_LOADED_V11`, `FPS_CONFIG` cùng PID của game. Sau đó mới bật lại các Auto cần thiết.
4. `Áp dụng FPS GAME` và `Khôi phục FPS GAME (chọn mức)` đều có các mức 3, 5, 8, 10, 20, 30, 60 FPS và Tắt giới hạn (0). Hai menu chỉ chọn FPS đích, giữ nguyên scale đang lưu; khôi phục không có nghĩa là tự nhớ FPS cũ. Chọn Tắt giới hạn (0) để bỏ cap. Có thể đổi giữa các mức khi game đang chạy, nếu DLL đã nạp và config hợp lệ; không restart.
5. `Áp dụng / khôi phục đồ họa (đóng game)` có các mức 1%, 5%, 10%, ..., 100%. Đây là phần trăm chiều rộng và chiều cao back buffer còn lại, không phải phần trăm chất lượng nội bộ. 50% tương ứng khoảng 25% số pixel. Chọn 100% để khôi phục kích thước back buffer, giữ FPS hiện tại. Đổi scale cần tắt cả ba Auto, đóng tất cả game thủ công. Đã cài DLL nhưng config hỏng có thể dùng thao tác đồ họa khi game đã đóng để tạo lại config; mặc định FPS 10.
6. `Khôi phục ban đầu - gỡ DLL (đóng game)` yêu cầu tắt cả ba Auto và đóng toàn bộ game. Chỉ gỡ DLL byte-for-byte đúng 1.1 và file cấu hình, giữ log. Nếu DLL khác hoặc file không an toàn, từ chối. Không tự bật lại Auto. Nếu báo lỗi gỡ một phần, kiểm tra thủ công trước khi mở game.
7. `Kiểm tra cấu hình / đọc log` mở cửa sổ cuộn được, hiển thị đường dẫn, trạng thái DLL, scale/FPS đã lưu và 6000 byte cuối log. `Lưu trữ log cũ (đóng game)` đổi tên log cũ, không xóa. Lần cài đầu hoặc đổi scale cũng thử lưu trữ log; nếu lưu trữ lỗi sau khi config đã ghi thành công, Agent báo cảnh báo riêng.

## 3. Máy chính (Master)

Chọn một hoặc nhiều máy con bằng cơ chế chọn nhóm cũ. Nhấp chuột phải vào nhóm:

| Menu mới | Mức lựa chọn | Hành vi |
|---|---|---|
| Áp dụng FPS GAME cho máy con | 3 / 5 / 8 / 10 / 20 / 30 / 60 / Tắt | Chỉ ghi FPS đích vào cấu hình đã có của từng Agent V5.4 |
| Khôi phục FPS GAME cho máy con | Cùng danh sách | Chọn FPS muốn trở về; Tắt = bỏ cap |

Không gửi lệnh đóng game, khởi động game, cài/gỡ DLL, đổi scale, thay đổi Auto hoặc priority. Không truyền đường dẫn game từ Master. Máy con cần chọn đường dẫn tại chỗ, đã có DLL V1.1 đúng bản và cấu hình hợp lệ. Nếu chưa có, Agent báo lỗi; cài lần đầu tại Agent. Máy cũ không hỗ trợ FPS, offline hoặc đang bận sẽ bị bỏ qua. Hệ thống giữ cơ chế xác thực HMAC và ACK cũ, sử dụng mã mới 20–35. Gói tin và mã 0–19 không đổi. Capability mới đặt trong 8 byte đầu của nonce client đã ký; 24 byte còn lại vẫn ngẫu nhiên. Master/Agent cũ tiếp tục các lệnh cũ theo giao thức hiện có; chưa kiểm thử mixed-version TCP thực tế.

`FPS: Đã lưu; không restart (ACK)` nghĩa là file cấu hình đã được ghi, **không có nghĩa tất cả game đã nhận FPS**. DLL 1.1 đọc lại khoảng 2 giây trong các lượt Present bình thường nếu scale giữ nguyên. Xem `FPS_UPDATED` và `PRESENT_RATE_x10` của từng PID (Present/giây, không phải FPS hiển thị). Game đã mở trước khi DLL được cài không thể tự nạp DLL nhờ một lệnh FPS. Các tiến trình đổi tên khác Mir4G.exe cũng không được DLL gốc bảo đảm hỗ trợ.

## 4. Kiểm tra và an toàn

- Không sửa EXE game, INI, DLL hệ thống; chỉ đặt DLL gốc cạnh Mir4G.exe và cấu hình/log trong thư mục game đã chọn. Không sửa ACL của Apps hay game. Từ chối đường dẫn mạng, symlink/junction phát hiện được, hard link, DLL không đúng bản. Chỉ dùng thư mục local đáng tin cậy, không để người dùng không tin cậy ghi đồng thời.
- Đổi FPS ghi file tạm duy nhất, flush và rename theo handle; không ghi đè DLL lạ. Nếu tệp đang khóa hoặc quyền không đủ, báo lỗi. Không bypass chống gian lận hoặc bảo đảm được nhà phát hành chấp thuận. DLL 1.1 chưa được xác nhận tương thích mọi phiên bản game; chỉ dùng khi được phép.
- Test portable tại môi trường tạo gói: 24/24 chương trình Manager (3 test cũ bỏ riêng `-Werror=misleading-indentation`), 5/5 UBSan, 2/2 test settings/rect gốc; nguồn proxy gốc cross-compile x64 thành công. DLL nhúng khớp SHA-256 bản gốc, không dùng binary cross-compile khác hash. Workflow bổ sung kiểm tra hash DLL và native filesystem test trong `protocol-test`.
- **Chưa chạy MSVC, Windows GUI, CTest native, Inno Setup hay MIR4 thật tại đây.** Cần workflow Windows xanh, sau đó thử một máy trước khi triển khai hàng loạt. Không khẳng định đã xác minh không restart ở runtime thật hoặc giảm CPU/GPU/VRAM thực tế.

## 5. Checklist máy thử (Windows)

1. Cài đè v5.3 → v5.4; kiểm tra khóa/IP/LAN/VPN, vị trí cột, Auto XT/TINKER/Mir4, cấu hình Launcher và bộ đếm VRAM.
2. Test XT còn tiến trình ngầm, tự mở lại và UPDATE XT; TINKER vẫn tự mở đúng; thử đóng popup VRAM tiếng Anh/Trung và cập nhật game, UPDATE TOOL MIR.
3. Cài DLL khi game đã đóng và ba Auto tắt; thử từ chối DLL lạ và config của bản khác. Mở 1 game, xem log đúng PID. Cố đổi scale hoặc gỡ DLL khi game đang chạy → phải từ chối và PID giữ nguyên.
4. Từ Agent đổi 10 → 5 → 30 → Tắt; từ Master đổi 10 → 20 → Tắt trên một nhóm. Ghi lại PID và thời điểm khởi động trước/sau; xác minh không restart, scale không đổi và đúng PID nhận FPS_UPDATED. Thử hai máy có scale khác nhau, mỗi máy giữ scale riêng.
5. Thử Agent cũ, offline, bận update, đường dẫn mất, DLL lạ và config hỏng → không cài/gỡ/đóng game từ Master. Kiểm tra ACK và note lỗi cục bộ.
6. Tắt Auto, đóng game, đổi scale → mở lại thủ công. Khôi phục scale 100%, giữ FPS. Gỡ DLL sau khi đóng game, log còn nguyên. Kiểm tra quyền file, installer và khởi động lại Windows.
7. Đo CPU/GPU, nhiệt độ, RAM/VRAM, độ ổn định và thao tác game; không kết luận giảm tải dựa trên một ảnh tức thời. Mức 1%, 3/8 FPS mới từ DLL 1.1 chưa được kiểm chứng trong MIR4 thật.
