# V4.1 verification (current build)

- 12 portable C tests compiled with GCC C17 and passed: app-close (mock), app-crash, app-identity, app-launch, app-profile-cycle, device-status, master-selection, master-status, priority-mock, reconnect, resource-policy, vpn-recovery.
- New resource-policy tests: CPU deltas and invalid counters, threshold colors, invalid column permutations, legacy command IDs, capability marker, invalid resource data.
- New priority-mock tests exercise the actual app_resources.h against mocked process/registry APIs, covering priority scope, unchanged high priority, new process after Agent restart, PID reuse, save failure, SetPriorityClass failure and retry, sample calculations. These are not Win32 runtime tests.
- Extended Windows protocol test checks legacy structure lengths, extension HMAC and tamper rejection. Windows protocol and persistence tests have not run here; included in CTest (14 tests total).
- MSVC, Inno Setup, GUI column drag, real process priorities, mixed-version TCP exchanges, VPN and TINKER integration on Windows remain untested.
- Build YAML parsed and ZIP checked separately; see guide for manual regression plan.

---

Historical testing notes from V3.9 and earlier (not a claim of re-running Windows integration tests in V4.1):

# Kiểm thử V3.6

## Kết quả tại môi trường tạo source
5 chương trình test C portable (reconnect, device_status, master_selection, app_launch, app_identity) đã biên dịch GCC C17 -Wall -Wextra -Werror và chạy PASS. app_identity kiểm tra ranh giới thư mục, mẫu cửa sổ game, phân giải danh tính mơ hồ và trạng thái thử mở/pending. Các kiểm thử này không thực thi Windows API, không thay thế kiểm thử thực tế.

## Bắt buộc trên Windows trước khi triển khai
- GitHub Actions MSVC x64 + CTest (cả protocol và persistence) + Inno Setup.
- Nâng cấp cài đè từ V3.5 Hotfix 2, kiểm tra dữ liệu/khóa, IP, auto-run, quyền Apps, Tailscale, LAN/VPN và chức năng nhóm/STT/xóa máy offline.
- XT và TINKER đã chạy trước khi mở Agent: nhận diện đúng qua EXE thật, chọn Nhận diện nếu launcher khác tên. Sau 3 lần đóng/mở và đóng/mở lại Agent, xác minh đúng PID mới và chỉ một phiên. Reset PC và kiểm tra hồ sơ giữ nguyên.
- EXE launcher thoát sớm, cửa sổ khởi động chậm, tiến trình ngoài job, app thu nhỏ/chạy ngầm, cùng tên EXE ở đường dẫn khác: không mở trùng. Khi chưa xác định, chờ xác nhận một lần.
- Đóng toàn bộ qua Master: kiểm tra auto XT/TINKER/Mir4 tắt trước khi đóng, không mở lại sau reboot. Thử nhiều cửa sổ Mir4G[n]; xác nhận cửa sổ không liên quan không bị đóng, Master báo lỗi nếu còn ứng dụng.
- RAM trim: xác nhận số tiến trình và working set trên Agent, kiểm tra không trim tiến trình hệ thống; không kỳ vọng giảm RAM vĩnh viễn.
- Menu nhóm: thử Ctrl/Shift/quét, reset/tắt máy xác nhận, bỏ dòng UPDATE; thử mã UPDATE từ Master cũ nếu cần.

Chưa chạy các bước Windows trên đây trong môi trường tạo source.

## Tài liệu kiểm thử V3.5 (tham khảo)

# V3.5 – Kiểm thử hồi quy và tính năng mới

**Trạng thái:** Bốn test C độc lập chạy thành công trên Linux (reconnect, device-status, master-selection, app-launch). MSVC/Inno Setup/Win32 và test thực tế chưa chạy. Các mục lịch sử bên dưới là kịch bản hồi quy, không phải kết quả đã xác minh. Khi khác nhau, ma trận V3.5 ưu tiên cho tính năng EXE/Mir4/ONLINE.

## Kiểm thử mới (Windows, chưa thực hiện)

| ID | Thao tác | Kỳ vọng |
|---|---|---|
| 35-01 | Cài đè Agent cùng tài khoản từ V3.4 | IP, tên, khóa, path, auto XT/TINKER, LAN/VPN, autorun còn nguyên. |
| 35-02 | Đặt EXE đáng tin cậy trong Apps\Tên bất kỳ\Thư mục lồng nhau, chọn EXE | Nhận đường dẫn; nếu ACL phù hợp, lưu ngay. |
| 35-03 | Gói tin cậy có owner là user hoặc ACL cho Users ghi; chọn EXE | Hộp thoại nêu đúng thư mục cấp một; Yes sửa đúng phạm vi, kiểm tra lại, lưu; quyền Users đọc/chạy. |
| 35-04 | Từ chối hộp thoại hoặc mở file có quyền không thể sửa | Không ghi path mới, báo lỗi; không đụng thư mục ngoài gói. |
| 35-05 | Thử EXE ngoài Apps, folder tên Apps-old, junction, symlink, hard link (trên máy lab) | Từ chối, không đổi quyền đích bên ngoài. |
| 35-06 | Mở XT trước khi liên kết, rồi bật auto | Không tạo thêm XT; kiểm tra Task Manager trong 2 phút. |
| 35-07 | EXE mở chậm hoặc chạy nền, 0 hoặc nhiều cửa sổ | Không tạo thêm bản sao; trạng thái PID không phụ thuộc cửa sổ. |
| 35-08 | Tắt EXE khi auto bật, thử từng XT/TINKER/Mir4 | Mở lại đúng một lần; lặp 10 lần. Auto tắt thì không mở lại. |
| 35-09 | Launcher tạo tiến trình con rồi thoát; mở/đóng Agent khi con còn chạy | Nếu job gắn được và con còn trong job, không mở thêm; nếu không, xác minh riêng với ứng dụng thật. |
| 35-10 | Chọn lại cùng EXE ở slot khác, dùng alias đường dẫn | Từ chối trùng đường dẫn thực; không tạo hai slot cho cùng EXE. |
| 35-11 | Đã có 2 XT từ trước | Không tạo bản thứ ba; không tự kill hai bản đang có. |
| 35-12 | Lệnh UPDATE GAME rồi chờ 1 phút, đóng/mở Agent | Cả ba auto tắt; game không tự mở lại; nút Tiếp tục Mir4 hoạt động. |
| 35-13 | Master V3.4 với Agent V3.5, sau đó Master V3.5 | Giao thức và lệnh tương thích, STT/chọn nhóm/xóa offline giữ nguyên; V3.5 ONLINE theo PID. |
| 35-14 | Tailscale/IP Helper từng lỗi, LAN Private, reboot | Hồi quy toàn bộ V3.3/V3.4; không thay cấu hình cũ. |
| 35-15 | Thử nhiều lần ứng dụng crash nhanh, chạy 72h | Không mở dồn dập, cooldown tối thiểu 15s; kiểm tra RAM, handle, CPU và tính tương thích Job Object. |

## Test C độc lập

`app_launch_test.c` kiểm tra toàn bộ tổ hợp điều kiện cho phép mở, kết quả scan không chắc chắn, handle đang sống, cooldown, mô phỏng 3 slot nhiều vòng quét. Đây là test logic, không kiểm chứng Win32, ACL hay process/job thật. CTest trong workflow Windows sẽ chạy thêm protocol-test và persistence-test.

---

# V3.2 – Kiểm thử trước triển khai

## Tình trạng
Kiểm tra cấu trúc source và workflow ở môi trường Linux; chưa chạy MSVC, Inno Setup, CTest hay GUI/installer trên Windows. Không gọi đây là bản đã xác nhận ổn định. GitHub Actions kiểm thử `protocol-test`, `persistence-test` (HMAC, DPAPI, lưu tên/seed và dữ liệu 60 KB). Kiểm thử GUI/dịch vụ cần Windows thật.

## Ma trận kiểm thử
1. PC Windows 10/11 x64 chưa có Tailscale: cài Master/Agent; MSI exit 0, service hiện hữu; thử KEY mới hợp lệ hoặc LAN. Shortcut Desktop có icon đúng. Không phải chạy PowerShell script. Nếu MSI không thành công, setup báo cảnh báo và LAN vẫn dùng được.
2. PC có Tailscale cũ từ Python, đã xác thực: trước/sau cài kiểm tra IP và phiên bản. MSI không được chạy lại. Không được logout, gỡ VPN, đổi account. Thử một máy có service Manual và một máy Automatic; thử dịch vụ tồn tại nhưng CLI không có, setup vẫn cài LAN và báo cảnh báo. Không cố tạo lỗi trên máy đang làm việc thật.
3. Cài khi PowerShell ExecutionPolicy Restricted: không gọi PowerShell trong setup; Task Scheduler/Firewall vẫn thiết lập được qua COM/native helper. Nếu Task Scheduler hoặc Firewall bị chính sách Windows chặn, setup phải báo cấu hình chưa hoàn tất và exit code lỗi, không coi như thành công.
4. Nâng cấp V3.0 đang chạy: đóng ứng dụng, giữ cùng tài khoản Windows, cài đè. Khóa riêng Master tạo cho đúng tên giống khóa cũ; Agent không mất đường dẫn/tên/IP/khóa/trạng thái. Lựa chọn task disabled vẫn giữ nguyên nếu đã tồn tại.
5. Master V3.2 tạo khóa cho PC-01, đóng mở lại, kiểm tra tên/64 ký tự giống hệt; nhập tên khác chưa tạo khóa, không hiển thị nhầm khóa của tên cũ; nhập PC-01 lại, tạo khóa giống hệt. Sau khi nhận heartbeat, đóng Master, mở lại với Agent chưa chạy: tên/IP còn, trạng thái MẤT KẾT NỐI, không có lệnh cũ. Khi Agent lên, trạng thái mới tự cập nhật. Resize, đóng/mở, kiểm tra kích thước.
6. Agent V3.2 chọn đường dẫn, lưu liên kết, dừng XT, đóng/mở, kiểm tra nút và cấu hình còn. Gõ IP/khóa mới chưa bấm liên kết, đóng/mở: bản nháp còn nhưng không tự áp dụng. Ngắt liên kết, đóng/mở: không tự kết nối, ô vẫn lưu. Thử reboot sau đăng nhập; Agent chỉ tự chạy nếu task bật.
7. VPN riêng: chỉ thử trên PC có đường truy cập khác. Tích quản lý VPN riêng, service Manual; mở ứng dụng -> Running, đóng bình thường -> Stopped, mở lại -> Running, IP giữ nếu Tailscale còn danh tính. Bỏ tùy chọn -> không dừng shared VPN. Thử khi Windows không cho phép thay đổi service: cảnh báo có bước/mã lỗi, LAN vẫn dùng. End Task/crash không đảm bảo dọn dịch vụ.
8. LAN/VPN: thử 2 PC cùng LAN Private, rồi ở hai mạng khác nhau cùng tailnet, port 47321. Kiểm tra firewall không tạo rule công khai, không forward modem. Master setup khi adapter VPN chưa có phải cảnh báo. Thử lại setup khi adapter sẵn sàng.
9. XT/TINKER: chỉ chọn EXE được quản trị viên tin cậy trong Apps bảo vệ. Kiểm tra PID mất thì mở lại (nếu auto bật), 1 cửa sổ ONLINE, 0/2+ OFFLINE, pause/start riêng và cả hai, UPDATE GAME đúng thư mục; Mir4global không tự mở. Kiểm tra các lệnh nguồn chỉ sau xác nhận. Thử RAM trim; không mong CPU/GPU trống nếu game vẫn chạy.
10. Tải dài: chạy 72 giờ rồi 7 ngày với vài PC, theo dõi RAM/handle/CPU, ngắt mạng và reconnect, thử logon/crash, tránh tác vụ remote shutdown trên máy quan trọng. Chỉ sau khi pass mới tăng quy mô. Giữ bản cài đã kiểm thử để rollback.


## Bổ sung hồi quy V3.2 (chưa kiểm thử Windows)

- CTest chạy reconnect-test: LAN ưu tiên, VPN dự phòng, mất kết nối, chủ động ngắt, khôi phục, trạng thái màu tương ứng và bỏ kết quả thuộc generation cũ. protocol-test kiểm tra kích thước/offset ABI không đổi (Challenge 36, Report 296, Reply 112 byte). persistence-test giữ nguyên kiểm tra DPAPI.
- Nâng cấp Master và Agent V3.1 đã ghép cặp bằng cùng tài khoản. Xác nhận tên/khóa, IP, đường dẫn, trạng thái auto và danh sách cũ vẫn giữ. Dùng đúng khóa cũ; không reset Registry.
- LAN: máy chính và máy con riêng, không phải cùng PC. Trên Ethernet Private, kiểm tra kết nối thực. Trên máy thử dùng LAN Public có rule Block cũ, xác nhận trạng thái cảnh báo; chỉ sau khi chọn YES cho đúng mạng nội bộ, xác nhận kết nối và Firewall vẫn bật. Không chuyển mạng công cộng thật.
- VPN: để trống LAN ở Agent, dùng IP Tailscale, thử trên hai máy khác mạng LAN. Kiểm tra Tailscale đã xác thực, ACL cho phép và không Shields Up. Đóng/mở Master khi adapter VPN chưa có rồi mở Tailscale; trong các vòng kiểm tra tiếp theo rule VPN được tạo mà không cần chạy lại bộ cài. Không tự tắt rule Block hoặc chính sách tailnet.
- Cả LAN/VPN: ngắt LAN (có đường truy cập thay thế), VPN phải tự dùng nếu sẵn sàng; nối LAN lại, Agent ưu tiên LAN. Tắt Master 30 giây rồi mở lại, Agent tự xác thực. Reset Agent rồi đăng nhập Windows, Agent tự kết nối nếu checkbox tự chạy đang bật. Đổi IP/khóa trong lúc kết nối, trạng thái và phản hồi cũ không được ghi đè cặp mới. Bấm Ngắt liên kết, đóng mở hoặc reset: vẫn ngắt cho tới khi bấm Liên kết.
- Kiểm tra màu/ chữ lớn và không che nút ở kích thước tối thiểu (740x760), màn hình 100%, 125%, 150% DPI. Nếu Windows lưu vị trí cũ, kéo giãn cửa sổ một lần.
- Thử dừng/tiếp tục XT, TINKER, UPDATE, RAM, lệnh nguồn có xác nhận trên PC thử; không thực hiện lệnh nguồn trong lúc đang quản trị từ xa không có phương thức dự phòng. Thử Agent V3.1 với Master V3.2 và ngược lại.
- Khi đóng bình thường chế độ VPN riêng, xác nhận service dừng; mở lại tự chạy. Nếu service bị admin vô hiệu hóa, không tự đổi chính sách. Không hiện hộp thoại chặn kết nối khi VPN riêng chưa sẵn sàng.
- Chạy thử 72 giờ/7 ngày: kiểm tra RAM, handle/GDI object và cổng TCP. Kiểm tra các rule cùng tên không tăng số lượng sau nhiều lần kiểm tra. Nếu lỗi, gửi log đã che khóa, thông tin máy riêng; quay lại installer V3.1 đã giữ.


## Bổ sung V3.3 (Windows: chưa thực thi)

- Máy thử Win10 x64 chưa có Tailscale, IP Helper Disabled: cài EXE, giữ tùy chọn khôi phục dịch vụ; xác nhận IP Helper Automatic/Running, log preflight ready, MSI exit 0 hoặc cần reboot; VPN cần được xác thực. Thử lặp trên Master và Agent.
- Trường hợp bỏ tích khôi phục, quyền bị từ chối hoặc thiếu service: không ép thay đổi chính sách; hiển thị tên/mã lỗi và vẫn cài LAN nếu core setup thành công. Tailscale có sẵn không cài đè và không đổi danh tính. Chạy thử trên PC đang có VPN tốt; xác nhận dịch vụ đã được bật không đổi startup type.
- Cài clean Agent trên tài khoản Administrator, xác nhận task `PhamHungLink-Agent` tồn tại, Enabled, action đúng exe, LogonTrigger, HighestAvailable, restart 99 lần/1 phút, không giới hạn runtime; đăng xuất/đăng nhập hoặc reboot rồi đăng nhập, Agent tự chạy. Kiểm tra trường hợp task cũ đã Disabled vẫn Disabled. Nếu task đăng ký được nhưng Run thất bại, hướng dẫn shortcut và log HRESULT. Nếu đăng ký không được, setup phải báo incomplete, không báo thành công giả. Kiểm thử trên Windows 10 build 19043 từng báo Configuration FAILED.
- Master: online không thể xóa; offline (>=12s hoặc cache chưa kết nối) được xóa sau xác nhận; Cancel không xóa; máy online lại trong khi hộp thoại mở thì không xóa; đóng mở Master sau xóa, danh sách không có bản ghi đã xóa; Agent dùng khóa cũ nối lại phải xuất hiện. Thử hai máy cùng tên khác device ID để bảo đảm không xóa nhầm.
- CTest device-status-test kiểm tra ngưỡng 12s và điều kiện xóa khi heartbeat mới; test thuần C này và reconnect-test đã chạy trên Linux, không kiểm chứng UI, lưu DPAPI, COM hoặc MSI.
- Kiểm tra tất cả chức năng hồi quy V3.2 trên hai PC, cả LAN/VPN, trước khi triển khai số lượng lớn.


## Bổ sung V3.4 (UI Windows chưa kiểm thử)

- Cài Master V3.4 trên máy chính V3.3, giữ các Agent V3.3. Xác nhận khóa, danh sách, LAN/VPN, cài đặt cũ. STT 1..N; thêm/xóa rồi kiểm tra không nhảy số. Kiểm tra đủ 10 cột, màu ONLINE/OFFLINE ở cột 3..6, cuộn ngang, resize và DPI.
- Chọn PC-A, Ctrl+click PC-C, Ctrl+click PC-A bỏ chọn; Shift+click chọn dãy; quét từ trên xuống và dưới lên; kéo từ vùng trống dưới danh sách lên; Ctrl+kéo thêm nhóm; kéo qua mép để cuộn; Ctrl+A. Đợi ít nhất 5 giây sau mỗi thao tác: nhóm, focus và mốc Shift không đổi. Thử chọn khi một máy mới xuất hiện, máy khác mất kết nối. Nhóm cũ vẫn bám đúng danh tính, không tự chọn máy mới. 
- Chuột phải trong nhóm 3 máy: menu ghi đúng số lượng, không mất vùng chọn. Chuột phải máy chưa chọn: chỉ chọn máy đó. Cancel không xếp lệnh. Chọn lệnh dừng tự động XT cho nhóm 2 Agent thử nghiệm; cột Kết quả lệnh phản ánh ACK từng máy; máy không được chọn không thay đổi. Thử tất cả lệnh menu trên các máy thử đã được phép. Đặc biệt reset/tắt máy chỉ thử với máy không có dữ liệu chưa lưu và có phương thức truy cập khác.
- Nhóm gồm máy online/offline và máy có lệnh đang chờ: chỉ xếp lệnh cho máy đủ điều kiện, báo số đã xếp/bỏ qua. Mất kết nối trong lúc hộp thoại xác nhận mở: không xếp lệnh cho máy đó. Nếu máy bị xóa hoặc slot bị thay thế trong lúc menu mở, không được xếp lệnh cho danh tính mới. Hai máy trùng tên nhưng ID khác: chỉ máy đã chọn nhận lệnh. Không coi xếp lệnh là ACK.
- Xóa nhóm offline: chọn 2 offline + 1 online, xác nhận; 2 offline bị xóa, online còn. Cho một máy offline kết nối lại trong hộp thoại xác nhận: bỏ qua máy đó. Đóng mở Master kiểm tra cache; cho máy đã xóa kết nối lại bằng khóa cũ. 
- Kiểm tra hồi quy toàn bộ V3.3 (Tailscale, IP Helper, task, reconnect, khóa, các lệnh). Ba test C thuần chạy tại Linux: reconnect-test, device-status-test, master-selection-test (identity, dãy chọn, điều kiện gửi); MSVC, Inno và UI thực tế chưa được kiểm tra ở đây.

## V3.6 Hotfix 1 – regression test

`app-profile-cycle-test` exercises the real profile state functions with mocked
DPAPI storage and a simulated clock. Ten successive launches observed in less
than six seconds must clear the pending flag, survive a simulated Agent restart,
and permit the next launch only when the existing absence/handle checks pass.
A wrong image, an unverified observation, or a failed save must not clear pending.
A new, unconfirmed identity still requires stable learning.

Windows acceptance: close XT and TINKER after each becomes ONLINE (including
within six seconds), repeat at least ten times, then restart Agent while each is
running. Verify one managed instance, correct PID/status, and no launch when
paused. If an old pending profile is stuck and the application is truly closed,
use Nhận diện > Xác nhận ứng dụng đã đóng – cho phép mở thử một lần. This now
preserves the learned image. If no verified image is observed at all, the Agent
still blocks another automatic attempt rather than risking duplicates.

## V3.7 — kết quả kiểm thử và kế hoạch Windows

Đã chạy 8 chương trình C độc lập trên Linux: reconnect-test, device-status-test, master-selection-test, app-launch-test, app-identity-test, app-profile-cycle-test, master-status-test, app-close-test. Hai test cuối mới. app-close-test bao gồm header app_control.h thật với Win32 mock (không kill bất kỳ tiến trình thật nào): 4 game nhận TerminateProcess trực tiếp, không WM_CLOSE; XT/TK vẫn WM_CLOSE trước khi force; game mất title nhưng handle còn chạy chưa được ACK; kiểm tra PID tái sử dụng, sai session/user, quyền terminate bị từ chối và game chưa xác minh; trim entry point vẫn chạy. app-profile-cycle-test tiếp tục 10 chu kỳ Hotfix 1, bổ sung hồ sơ nhận diện Mir4 không có launcher và nạp lại hồ sơ. app-identity-test kiểm tra chính sách kết hợp identity/title/image và tên game; master-status-test kiểm tra tất cả nhãn màu và đúng cột. Các test giao thức/DPAPI Windows trong CTest chưa chạy tại đây.

Windows acceptance (chưa thực hiện):

- Cài đè V3.7 lên V3.6 Hotfix 1 bằng cùng user, xác nhận cấu hình, khóa, VPN/LAN, danh sách, hồ sơ app và auto giữ nguyên. Kiểm tra cài sạch và nâng cấp IP Helper nếu có thể, không cần CMD/PowerShell. Thử lại 10 vòng đóng XT/TINKER, mở lại Agent, reset; một phiên/app và PID chính xác.
- Chạy XT/TK và 4 cửa sổ Mir4G; chọn một máy trên Master, xác nhận đóng. Quan sát Task Manager: các PID Mir4 đã xác minh phải thoát, không có hộp thoại xác nhận thoát game; XT/TK và auto đều dừng. Đợi ít nhất 30 giây, không tự mở lại. Kiểm tra ACK, không coi lệnh xếp hàng là đã thực hiện. Lặp lại cho nhóm máy đã cho phép. Đừng thử trên phiên có dữ liệu chưa lưu.
- Thử game có tên EXE khác: Agent > Nhận diện ở dòng Mir4global (kể cả không có đường dẫn khởi động), xác nhận đúng game. Đóng mở Agent, thử lại lệnh. Game chưa được xác minh hoặc quyền bị từ chối phải báo lỗi, không gửi WM_CLOSE cho game và không kill ứng dụng khác. Kiểm tra Task Manager khi kết quả không thành công. Không kill nhầm PID tái sử dụng.
- Giao diện Master 11 cột: trạng thái xanh/đỏ theo nhãn, Auto XT và Auto TK khác màu độc lập, trạng thái chưa biết là --. Thử chọn Ctrl/Shift, quét chuột, Ctrl+A khi màu thay đổi và refresh 1 giây; dòng chọn vẫn rõ (nền chọn thường/viền ở ô trạng thái), lệnh không gửi nhầm máy. Thử cuộn ngang/dọc, resize và DPI 100/125/150%, kiểm tra chữ và viền ô không bị che. Kiểm tra GDI/handle qua nhiều lần refresh.
- Hồi quy các chức năng V3.6 Hotfix 1: RAM, STT, xóa offline, lệnh auto, menu hàng loạt, LAN/VPN, firewall, khôi phục service, Task Scheduler. Mã lệnh, Config, giao thức và dữ liệu DPAPI cũ giữ nguyên. MSVC/Inno Setup, UI Win32 và game thật chưa được xác nhận tại đây.

## V3.8 — regression và VPN recovery

Thực tế đã chạy bằng `cc -std=c17 -I src` trên Linux: reconnect, device-status, master-selection, app-launch, app-identity, app-profile-cycle, master-status, app-close, vpn-recovery: PASS (9). YAML parse: PASS. Protocol và persistence phụ thuộc Windows, chưa chạy tại đây. MSVC/Inno Setup/Windows SCM/CLI thật chưa chạy.

Bài vpn-recovery-test kiểm tra parser BackendState, 3 mẫu liên tiếp, đồng ý quản trị, đang xác thực VPN, cooldown 120s, tối đa 3 lần/giờ, NeedsLogin một lần, bỏ qua approval/dependency/TCP fail, service stopped.

Windows manual acceptance (chưa chạy):
1. Cài đè Agent 3.8 trên 1 máy thử, giữ Master 3.7; xác minh cấu hình, profile, khóa, đường dẫn và auto mode giữ nguyên; kiểm tra LAN/VPN HMAC.
2. VPN Running: quan sát 5 phút, dịch vụ không restart; bấm Kiểm tra VPN, kiểm tra IP và TCP tới Master.
3. Máy thử có lỗi NoState thật: bật consent, quan sát 3 mẫu rồi khôi phục; xem LastRecovery38; kiểm tra không restart thêm khi Running. Không mô phỏng bằng xóa dữ liệu hoặc force-reauth.
4. Trên máy thử truy cập trực tiếp (không RDP qua Tailscale), dừng service nếu được phép: bật consent và kiểm tra start lại; tắt consent và xác minh chỉ báo lỗi.
5. NeedsLogin/NeedsMachineAuth: kiểm tra cảnh báo và không lặp up liên tục; xác thực bằng client chính thức khi cần.
6. Thử đóng Agent trong khi CLI chờ; không để worker chạy sau khi giải phóng các event; dedicated VPN vẫn dùng vpn_close cũ.
7. Kiểm tra LAN vẫn hoạt động nếu VPN lỗi; kiểm tra giới hạn và không restart khi TCP fail nhưng backend Running.
8. Regression: XT/TK 10 lần tự mở, đóng game, RAM, màu Master, chọn nhóm, xóa offline; kiểm tra bố cục Agent trên màn hình 768p.

## V3.9 — TINKER crash recovery

- Kiểm thử C độc lập: `app_crash_test.c` (bốn mã lỗi khác nhau, lỗi startup SEH, thông báo thường, chủ sở hữu, nút OK, dashboard, 2 lần quét, giới hạn và điều kiện launch).
- Windows thực tế (chưa chạy trong môi trường tạo ZIP): cài đè Agent, giữ hồ sơ TINKER, bật tự động. Kiểm tra từng mẫu hộp thoại; nút OK phải được xác nhận, hộp lỗi biến mất, tiến trình cũ thoát, đúng một phiên mới khởi động. Lặp lại với hộp thoại ở nền, Agent restart, TINKER đã thu nhỏ, hộp thông báo bình thường, tự động bị tắt, và 5 crash/5 phút. Kiểm tra log LastCrash39; nếu vẫn hiện lỗi, chụp Task Manager Details/đường dẫn chủ sở hữu dialog. Không kiểm thử bằng cách cố tình làm crash game thật trên máy đang sản xuất.
- Regression: XT/Mir4, lệnh đóng, RAM, nhiều máy, màu trạng thái, LAN/VPN và tự phục hồi Tailscale vẫn cần chạy trên một máy thử.

## V4.2 – based on V4.1 Hotfix 1

Implemented tool sync on existing connection. Local verification: 13 portable C test executables ran successfully using GCC C17, including new `tool-sync-policy-test` (invalid paths, device names, forbidden game paths, resource capability compatibility, size/count bounds, eight directory rollback layouts, success/failure automatic state). Old portable mock tests continue to pass. `tool-sync-crypto-test` is included in Windows CTest and checks GCM authenticating content, type, sequence and direction, but was NOT run in this environment. Existing Windows-only protocol/persistence tests also not run. Full MSVC compilation and Inno Setup packaging are NOT verified here. `src/agent.c` retains five-argument `ctl` call fixed in V4.1 Hotfix1.

### Required Windows acceptance tests before mass deployment

1. Build on Windows 2022 runner and pass all CTest tests. Verify both installer artifacts, install V4.1 Hotfix1 then upgrade to V4.2 on test machines. Check CPU/RAM, draggable column persistence, all legacy commands, firewall/VPN and TINKER crash recovery.
2. Use test copies of XT/TINKER with independent game windows and verified launcher profiles; verify Agent defaults to opt-out. Pair, opt in, choose a source with two distinct `XT`/`TINKER` subdirs, include nested files and both launcher relative paths. Test success, overwritten bytes, local-only file preserved, no change to game PID/window count, both autos enabled. Confirm actual apps relaunch after sync and can control existing games. Check game-only descendants of an XT/TINKER job, unknown helpers, ambiguous recognition and tool process that refuses termination. Refusal must not kill game or touch real files.
3. Test old Agent with new Master and vice versa, opt-out rejection, offline targets, two simultaneous transfers and waiting third, change-source blocked while queued, lost ACK, normal unrelated heartbeats. Check that Master shutdown during transfer cancels without freeing live peer state.
4. Test missing source launcher, bad filenames, symlink/junction/hardlink in source or target, case-insensitive collisions, paths beyond OS limits, source empty, wrong slot, shared package, game inside tool directory, access denied, disk full, files locked, disconnect during receive, read/write error. Confirm original tree and previous auto flags remain or are restored. Corrupt encrypted frames in a test harness and verify rejection.
5. On disposable VM, forcibly stop Agent or power off during PREP, after moving old0, after new0, after old1, after new1 and after DONE; verify startup journal restores/keeps correct pair and does not launch mixed tool versions. Simulate rollback rename failure; verify fail-closed with backup retained. Manually recover only after backup. Actual power-loss guarantees are NOT established. Check cleanup failure and next update refusal.
6. Test 40 machine load only after two-machine pilot, with a fixed source; note two-at-a-time limit and timeouts. Do not use production accounts until validated.

## V4.3 changes and verification

- Source base: V4.2 ZIP, not the original V4.1; existing Hotfix 1 ctl() fix preserved.
- Linux C17 portable tests: 13/13 passed (including revised app-close mock without the deleted RAM trim and revised tool sync policy test with all 16 rollback presence combinations for existing/new items). These are policy/mocked tests, not real Windows filesystem/network tests.
- Old T42 challenge must not negotiate new sync; T43 negotiates new magic. No command ID reuse; 8, 15, 16 rejected by Agent, hidden on Master; old CPU/RAM reporting retained.
- Windows CI and manual verification REQUIRED, not performed in this environment:
  1. Compile with MSVC /W4 and run CTest including CNG crypto, protocol, persistence. Build both installers. Install over V4.2 without deleting config.
  2. Master select arbitrary source folder (no XT/TINKER names), close/reopen, verify path persists and layout/column drag unaffected. Both roles V4.3 and Agent explicitly opt-in. Older Agent V4.2 remains a reporting peer, not eligible for V4.3 sync.
  3. Copy nested folders, files at root, empty folders, zero-byte files, Unicode and whitespace names; compare names/content. Check overwrite and retain local-only files. No extra source-root wrapper. Check original XT/TINKER paths and automatic states; if new names differ choose EXE manually. Keep existing unrelated Mir4 directory unchanged.
  4. Verify no RAM trim/combined/restore controls; legacy commands return failure. CPU Below Normal and telemetry remain.
  5. Reject source symlink/junction/hard link, device/ADS/traversal names, actual game EXE, file-vs-dir collision, empty source, over-limit data. Reject updates to running game paths or unknown running processes in affected folders; leave Mir4 window count unchanged. Source with arbitrary folder name containing Mir4 is allowed when not the game path and not carrying the blocked binaries.
  6. Interrupt network before END, during receive, then simulate crash/power failure at each rename boundary (original moved to backup, new moved to destination, newly introduced entry installed); check journal rollback and preservation of local-only files. If rollback fails, Agent must remain paused and backup retained. Check source-only new folder is moved back on rollback. Verify legacy pending V4.2 journal is not misinterpreted.
  7. Verify cleanup failure leaves backup for manual review, next update refuses existing staging; test disk full and access denied. Do not delete backup if transaction status unknown. Test two simultaneous Agents and queue. Do not deploy to all machines before checking actual behavior.

## 4.3.1 Rebuild – kiểm tra bổ sung

- Khởi tạo từ ZIP V4.2; so sánh và chỉ mang sang các module cần thiết từ bản V4.3 cũ. `show_ips()`, quy tắc Firewall, VPN recovery, nhận diện crash, DPAPI protocol cũ vẫn giữ nguyên.
- Chạy lại 13 chương trình test C17 portable bằng GCC với `-Wall -Wextra`; tất cả exit 0. Có cảnh báo thụt dòng trong mã cũ; không phải lỗi biên dịch.
- Windows CTest bổ sung `tool-sync-fs-test`: dùng file thật ở thư mục tạm, Unicode, file cấp gốc mới, thư mục rỗng, swap/rollback, mô phỏng ngắt giữa hai rename, rollback lặp, xung đột file/folder. Test chạy đúng hàm `ts_swap_item`/`ts_restore_item` của Agent. Chưa chạy ở Linux vì dùng Win32.
- Workflow bổ sung smoke test cài sạch cả hai bộ cài LAN-only, kiểm tra EXE, Apps, task, cài đè Master, timeout CI, lưu log và chỉ xuất bộ cài khi thành công. Chưa thực thi workflow Windows tại đây.
- Không có log của lần Setup V4.3 cũ bị treo nên chưa xác định được nguyên nhân gốc. Sửa tên file, deadline helper, và tránh CLI IP bị treo là biện pháp giảm nguy cơ, không bảo đảm mọi dịch vụ/MSI Windows sẽ không treo.
- Kiểm thử thủ công bắt buộc: GUI tương tác, VPN/Tailscale MSI và xác thực thật, cài sạch/cài đè trên máy khách, đồng bộ mạng và game thật. Không tự tuyên bố đã PASS các mục này.
- Additional Linux test: `tool_sync_transaction_mock_test` executes the shared Agent transaction header with 36 combinations of failed install rename and failed rollback rename, then retries recovery and checks all original and staged data. Also checks successful swaps, type conflicts and idempotence. PASS. Total local portable executables: 14/14; the four Windows-specific tests (protocol, persistence, CNG, filesystem) are pending.
- Static verification: 34/34 `ctl` occurrences including definitions have five parameters; YAML parses; no `EmptyWorkingSet` in C source; retired command IDs rejected; `show_ips()` unchanged from V4.2; VPN/crash/profile/resource core files byte-identical to V4.2. These checks are not a substitute for MSVC build or Windows smoke test.

## V4.3.2 — full-tree sync independent of configured applications

- All 15 portable C tests ran successfully using GCC C17 on Linux. The added `tool-sync-lifecycle-test` compiles the actual `tool_sync_lifecycle.h` functions used by Agent against mocks; the mock Config deliberately contains no EXE paths. It covers successful prepare/commit, opt-in denied, invalid Apps, existing staging, failed stop, staging creation failure, target conflict, swap failure, rollback failure, interrupted transfer, committed recovery and swap recovery (12 scenarios).
- Windows CTest includes this new test. Windows MSVC, filesystem/CNG tests, installer smoke tests and real Master-Agent transmission remain unexecuted here.
- Deployment test (required): use two test PCs, Agent with empty Apps and no XT/TINKER selections; source includes three arbitrary folders (including Unicode and empty subfolder), root text file, nested files. Compare filenames and SHA-256 before/after; verify success and no extra source-root wrapper. Repeat with one EXE missing, with unrecognized tools not running, and with existing local-only file. Then test actual running tools and Mir4G, locked target and interruption. Verify no unknown executable is launched or terminated.

## V4.4 – stale staging regression

- Observed video at ~01:15: V4.3.2 Agent reports leftover ToolSync43. The gate in tool_prepare rejects before any payload transfer. The preceding cleanup failure is not independently diagnosed.
- Regression: tool_stage_ready (actual production lifecycle helper) is compiled into the portable mock. Cases: clean stage, retired stage, archive denied, invalid ACL, active/unknown journal, cleanup failure followed by a second update, retry after archive becomes possible. Mock does not emulate real ACL or filesystem.
- Windows filesystem regression extends tool-sync-fs-test with unique sibling archives, preservation of old bytes and a second staging folder. Windows crypto test now exchanges authenticated frames via TCP loopback. New tool-sync-transfer-test uses production sender and receiver, a real TCP loopback, a multi-block file, root file, Unicode nested directories, empty directory, and actual final swap into a fresh temporary Apps. It uses a test directory-creation callback instead of production ACL and does not test the real app-control UI/registry or a live game. CI retains installer smoke tests. These Windows tests are written but not run here.
- Local execution: 15/15 portable C tests with GCC C17; 3/3 targeted UBSan executions (lifecycle, transaction mock, path policy). A strict -Werror attempt initially stopped on pre-existing misleading-indentation warnings in app_control.h; the ordinary C17 test run passed. This is not MSVC compilation. No changes to those legacy warnings.

## V4.5 — game updater regression

The Windows helper is a separate process; authenticated command 18 is negotiated through a marker in the existing challenge, and game status uses bits 8–11 of the existing signed ResourceReport cpu_mode. Old peers do not receive the new command; new Agent masks status when a Master has not advertised the marker. Existing packet layout unchanged.

Portable tests: game_update_policy_test.cpp exercises English/Simplified Chinese labels, state skipping, patch confirmation color/text gate, 100% and absence transitions, sign-in recognition. game_update_protocol_test.c exercises negotiation markers, status encoding, hold and exit-code mapping. Run with g++ -std=c++20 / gcc -std=c17 and relevant include path. CI registers both. See current build log for Windows tests; not executed locally.

Windows manual gate (not locally executed): build both Setup, clean install and upgrade V4.4 Agent/Master with old settings; verify helper installed with admin-only write ACL, launcher picker and persistence; issue command with active XT/TINKER/Mir4, check all closed and auto flags persist, game window returns to 811x475, English Update/skip, notification OK, download, sign-in/100%, cleanup of game and launcher, no CMD, no automatic restart, explicit resume; test game Chinese with installed OCR, lock desktop, unavailable OCR, ambiguous window, refused close, helper failure, restart Agent while busy, old V4.4 peer still connects, tool sync on unaffected Agent, VPN recovery and CPU/RAM. Keep V4.4 fallback. No claim that unfamiliar dialogs can be automatically dismissed.

## V4.5 Official — VRAM dialog regression
- Base: exact MANAGERMIR4v4.5.zip. Master, game updater, installer, sync/VPN/protocol/identity/CPU modules unchanged. Agent adds an independent timer call and header only. No changes to wire format or registry Config layout.
- Local GCC C17/G++ C++20: 19/19 portable executables passed (17 existing + vram-policy-test + vram-recovery-mock-test). Policy test checks 128 gating combinations, positive and negative signatures, accepted/rejected labels and bounded retry. Mock test compiles actual production watcher against simulated Win32 API; verifies two simultaneous dialogs, wrong owner/user, unrelated text, Cancel, hold, bounded fallback, and reused PID birth. No real Win32 calls or game. Both new tests registered in CTest.
- Windows manual gate (not executed): on a test PC with actual fatal Mir4G message box, verify exact PID/path and a single OK/确定 button, multiple stacked dialogs, background window, no mouse movement, no action for unrelated Error/OK or normal game, no retries after hold, no reopening apps, no interference with game update or tool sync. Check LastVram45 and Agent note; a posted message is not proof of dismissal. Verify native MSVC, CNG/transfer tests, installer smoke tests and real update flow before fleet rollout.

## V4.5 Official Hotfix 2 — Launcher startup regression

- Source baseline: exact Official Hotfix 1 ZIP. In supplied video (~75 s) Agent reports helper exit code 1 before Launcher appears. Old `run` rejected a missing `Mir4G.exe`, unlike the working standalone Hotfix 3; the old entry point also returned 1 for parent/argument failures. No helper log or direct client file listing was supplied, so the exact branch taken is not proven. New code allows missing game client, rejects unsafe/inaccessible path and assigns separate error codes/logs to startup checks.
- Local tests: 19/19 portable C17/C++20 executables passed, including six combinations of launcher/client file preflight and exit-code mapping. These tests exercise the shared policy, not the Win32 file APIs, process tokens or UI. Windows MSVC, CNG/file/transfer and installer smoke tests remain pending.
- Manual Windows gate: Agent with approved admin token; choose official Launcher; send game update with absent client; check that helper log identifies missing client and Launcher is created. Verify already-installed client; invalid Launcher path; inaccessible client; existing unelevated Launcher refusal; old Agent identity failure; token denial; CreateProcessW failure; completion/cleanup and persisted hold; retry after error; TOOL MIR opt-in ID 153 and Launcher ID 154; VRAM watcher, VPN, tool transfer. No UAC policy modifications. Helper has explicit requireAdministrator manifest; uses existing Agent token, not an elevation bypass. Check actual client/launcher process security in Task Manager or Process Explorer.

## Hotfix 3 – game update stages and remote stop
Local portable test run: 19/19 executables passed (18 C, 1 C++20); game-update protocol and policy tests also passed with UBSan. Extended protocol test checks all 16 states, legacy downgrade, 640 capability/state/pending-command combinations, tick wraparound, initial-window and lost-window deadlines, success-marker requirement and the actual pure lifecycle/watchdog functions used by the Agent. No MSVC or Windows runtime here. The CI workflow builds the existing Windows targets and installer smoke tests; it does not run MIR4 itself.

Manual Windows acceptance (use one test machine, keep Hotfix 2 installers):
1. Build new Master and Agent, install both. Confirm old pairing, launcher path, TOOL MIR opt-in and app configuration remain. Verify UI ID Hotfix 1 and admin startup Hotfix 2.
2. Start update with Launcher needing a patch: see launcher stage, then game start, then game download. Repeat with Launcher already current; must skip update and start slot 1.
3. Close Launcher during patch. Within roughly 15 seconds plus scan/network delay, see interrupted, not permanent updating. During game update, close Mir4G[1]; confirm interrupted. If game startup never produces a window, confirm timeout after 90 seconds. No automatic app restart.
4. Stop while original apps are closing; no new update helper should launch. Stop while Launcher downloading and while game downloading. Confirm STOPPING then STOPPED only after Launcher/slot-1/helper are closed. XT/TINKER remain disabled. Stop after interrupted state also works. Check logs.
5. Kill the update helper, including exit code 0 without success marker; must not report success. Simulate UIA/OCR stall; watchdog should report interruption. If cleanup cannot close a verified window, report cleanup failure, not stopped. Test loss of LAN/VPN during update; Master reports disconnected, not confirmed done/stopped; reconnect to see current state.
6. Test multi-select stop on two online machines. Verify unrelated command pending or old Agent is excluded. Repeat UPDATE GAME after stop; explicitly START BOTH after stop to resume normal XT/TINKER management. Verify VRAM recovery stays disabled during hold, TOOL MIR resumes after explicit start. Test reboot during hold.
7. Regression: full TOOL MIR copy, VPN recovery, resource metrics and column order, TINKER dialog and VRAM dialog handling. Test Chinese OCR with installed language packs separately. No live MIR4/WinRT/UI automation testing was performed locally.

## V4.6 — UPDATE TOOL MIR false-success / same-name update

Base: exact uploaded MANAGERMIR4v4.5-Official-Hotfix3.zip. The original sender already streamed every file; the merge preserved local-only files and the swap replaced existing roots. Without on-machine logs the specific failure branch is not known. V4.6 enforces authenticated expected SHA-256 of source bytes, verification in staging and after swap, before TJ_DONE / success / AUTO resume. Tool verification runs in network worker; UI thread retains transaction/config ownership. All source paths must be verified, including empty files/directories; configured launcher and known actual tool image must be represented in the source manifest. No path retargeting. V4.6 uses separate T46 capability and report magic; ordinary signed report/config/journal layouts and game-update capability remain unchanged. Failed/interrupted sync stays paused after rollback; boot recovery does not auto-resume a pending journal, including legacy DONE. A clean successful sync retains previous design of enabling both autos. Source files win over same-name local files, including configs. Full transfer intentionally retained; no delta negotiation. Source must remain stable during the update.

Locally executed: 20/20 portable executables (18 C tests, 1 C++20 test, 1 Linux-only manifest test with OpenSSL EVP and mocked Win32 I/O/CNG calls). The manifest test compiles the production SHA/manifest verification functions against those wrappers: known SHA-256 vectors, old same-name/same-size bytes rejected, matching bytes accepted, local-only file ignored, wrong type, missing/unreadable file, zero-byte file and cancellation. Lifecycle mock tests actual production apply/finish/recovery logic, including no AUTO before final verification, missing configured path, verification failure, rollback failure, pending journal after reboot and stale stage. ASan + UBSan passed for lifecycle, policy, transaction mock and OpenSSL manifest test. Full run log in `tests/portable/V4.6-TEST-RESULTS.txt`. No native MSVC, Windows CNG/TCP/NTFS or real MIR4 execution in this environment.

Windows CI acceptance: existing `tool-sync-transfer-test` now sends a tree through real authenticated loopback TCP with per-file SHA frames; destination already contains every source path (no new file necessary), with same-size old nested and root files and a local-only config; uses production merge, swap, hash verifier and rollback. Checks known empty SHA-256, source path membership, same-size tamper after swap, rollback, Unicode paths, empty folder/file and local-only data. CI also runs original crypto/NTFS tests and installer smoke test. Windows CI test written, not executed locally.

Manual gate (before fleet rollout):
1. Build V4.6 via existing Windows workflow; both Setup files, CTest and smoke test must pass. Preserve existing keys, Apps, original Hotfix 3 installers. Install both roles over Hotfix 3 while no pending transaction exists.
2. On one disposable/test Agent, use trusted known source containing both configured EXE paths, including any learned actual EXE. All file names and sizes same as old, different bytes in EXE and DLL; no new files. Verify SHA-256 independently, tool version and actual restarted process image path. Master should report N/N SHA-256 matches only on success. Keep game PID/count unchanged. Repeat with new files, local-only account config and two simultaneous targets. Do not put private account configs in source.
3. Source with wrong folder nesting / missing configured EXE must fail, keep old files, leave AUTO off if paused; correct the source and retry. Test empty tree, locked file, permission error, disconnect during receive, same-size tamper after swap, rollback failure, reboot during PREP/SWAP/DONE and old T43 peer. No false success. Check journal cleanup/retired archive. Test that plain legacy reports/other commands still work but UPDATE TOOL MIR requires both V4.6.
4. Regression: UPDATE GAME MIR4 stages and stop, VRAM watcher unchanged, app detection, VPN, CPU/RAM and UI. Native runtime and actual tool behavior still require verification.

## V4.7 — Scoped tool updates
Exact V4.6 source ZIP baseline. 20/20 local portable executables passed (GCC C17, G++ C++20, OpenSSL SHA-256 mock), including extended production lifecycle mock and scope policy matrix. UBSan passed for lifecycle, policy, transaction mock. See tests/portable/V4.7-TEST-RESULTS.txt. No native MSVC or actual Windows runtime available.
- Three independently persisted source directories; scope selection authenticated using T47 and TF_SCOPE. Scoped destination is the locally configured first-level Apps package; reject root-level EXEs, shared packages, game package, invalid/unknown paths. Existing source path for Apps retained. Only selected tool pauses, quiet-checks, terminates verified processes and resumes; other tool's auto flags and launch timers untouched in ordinary success/failure. Catastrophic recovery remains fail-closed for both. A new journal/stage stores scope/root; old pending journal or ambiguous backup blocks updates until recovered with old release.
- Windows CI: existing whole-tree transfer test plus second invocation scoped to TINKER with exclusively locked sibling XT file; uses real CNG, local TCP, NTFS, SHA-256, swap and rollback. Neither Windows test executed locally; scoped test covers transfer/filesystem helpers, not the actual Agent UI/process scanner.
- Manual gates: verify both roles build/install over V4.6; three source paths survive restart, context menu selects correct source and scope; test XT running (including background helper with a locked file) while updating TINKER; TINKER running while updating XT; preserve non-target PID, files and AUTO ON/OFF; ensure selected new bytes verified even when filenames/length match; both tools and arbitrary other files in all-Apps mode; source missing configured EXE; shared package refusal; target locked file or failed rollback; interruption/reboot while PREP/SWAP/DONE; legacy active journal refusal; normal V4.6 heartbeat interoperability but no mixed-version sync. Test MIR4, VPN, game update and VRAM regression. Use disposable test PC and backups before fleet rollout.

## V4.8 — Refresh application identity after tool update
- Base: exact V4.7 ZIP. The window title is not an identity key. V4.7 kept the old learned runtime path and required it in the source manifest, even when the runtime executable changed. V4.8 still requires the configured launch EXE, but permits a renamed learned runtime within the same protected package. The previous identity must remain within the selected package; external identities are not silently discarded.
- Refresh selected configured profiles only after verified destination and durable DONE, before re-enabling AUTO. Persist one trial and clear stale pending. Retain existing exact-image/unique-job evidence and stable learning interval; no new permissive matching. Rollback does not refresh; interrupted DONE recovery refreshes but does not resume selected AUTO. Profile persistence failure after DONE retains journal/backup and fails closed; no rollback of committed files. T47 and journal layout unchanged.
- Local portable: 20/20 executables PASS (18 C including policy/mocks, one C++20, one C OpenSSL manifest test; total 20). UBSan 3/3 PASS. Actual app_profile.h exercised with mock persistence, renamed runtime, scope isolation, pending trial restart and failed store; actual lifecycle header exercised with mock I/O, scoped success/rollback, DONE recovery and failed profile refresh. See tests/portable/V4.8-TEST-RESULTS.txt. MSVC, actual Win32 process/ACL/job/DPAPI, NTFS transfer and installer tests remain unexecuted locally.
- Windows gate: clean/upgrade V4.7; same launcher, changed title, renamed runtime within package; verify actual new EXE and one relaunch, other slot untouched for scoped updates. Run full Apps and verify both. Simulate launcher path missing, external runtime profile, ambiguous candidate, failed persistence, interrupted pre-DONE and post-DONE; ensure no silent launch or duplicate. Test exact same runtime, headless/escaped child requires manual confirmation when evidence insufficient. Preserve old installer and backup. Regression: game update/stop, VRAM, VPN, metrics, scoped locked sibling and SHA-256 transfer. 

## V4.9 — full Apps best-effort copy
- Base: exact MANAGERMIR4v4.8.zip. Full Apps uses a durable TJ_COPY journal marker, does not swap/merge destination directories, never rolls back or enables AUTO. Authenticated staged files are SHA-256 checked, individually moved, then rechecked. Old pending journals remain recoverable; scoped updates keep V4.8 transactional logic. T49 capability isolates previous peers.
- Local portable tests: 20/20 passed, 3/3 UBSan passed. See tests/portable/V4.9-TEST-RESULTS.txt. Actual copy worker tested against mocked Win32 I/O and OpenSSL SHA-256. Actual Windows fs test added to existing CTest target; not run here.
- Windows acceptance: both tools on, full Apps with same filename changed bytes, one locked file, missing tool folders and unconfigured EXEs; check independent close attempts, no game closure, later files copied, skipped file stays old, local-only file remains, both AUTO OFF on success/partial/failure/reboot. Confirm Master status distinguishes partial. Explicit START BOTH resumes; if launcher path changed reselect it. Test file-vs-directory conflicts, invalid ACL, links and interruption during apply (already copied files remain). Confirm separate XT/TINKER updates still work as in V4.8. MSVC and real Windows runtime not available locally.

## V5.0 — optional in-app VPN Auth Key
- Exact V4.9 ZIP base. New masked edit/button in Master and Agent; no installer enrollment page/helper commands. Existing optional Tailscale MSI, service policy, dedicated ownership and Agent recovery remain. Tailscale CLI uses a restricted randomly named temporary file, not raw secret in command line, no output logging; cleanup and bounded worker. Empty key leaves LAN and existing VPN unchanged. Existing Running VPN is preserved; no force-reauth/reset/logout. LAN-only setup without Tailscale needs official install before enrollment. No changes to game/tool/VRAM modules or wire/config.
- Local: all 21 portable executables pass including 16 key-format cases, 19 state-plan cases and existing production-mock SHA-256/full-copy regression. New key-policy test also passes UBSan. No live VPN calls here. See tests/portable/V5.0-TEST-RESULTS.txt.
- Windows acceptance REQUIRED: build MSVC Release, run all CTest, run installer smoke tests. Test clean default installation (no Auth Key prompt), clean LAN-only installation (skip VPN), upgrade over V4.9 (pairing, Apps, AUTO, existing VPN retained). Check both windows at 740/840 minimum widths, paste synthetic key and verify stars, never use real key in screenshots, leave empty and ensure no enrollment. For real tests use one-off disposable tailnet keys, not production keys. Test invalid key, valid key, needs approval, missing/disabled service, service stopped, NoState, already Running, failure/timeout, simultaneous recovery lock, window close during attempt. Verify no duplicated CLI or GUI stall, correct IPv4, Master firewall retry, Agent VPN connection with configured target. Confirm no secret in PhamHung registry or logs/process command line, and temporary file restricted to SYSTEM/Admin and removed after success/error/normal close. Power loss/force kill may leave restricted temporary file; revoke key and remove residue manually. Test existing VPN remains intact with blank/new key and active LAN remains available; do not use RDP solely over VPN during test. No MSVC or live Windows acceptance has been executed here.

## V5.0.1 – MSVC build hotfix

Observed GitHub Actions run 47482132921/job 145555288763: LNK2019 unresolved `_countof` referenced in `vk_apply`, then LNK1120 for both Master and Agent. Replaced all `_countof` calls in the two new VPN modules with compile-time array element counts. No enrollment or other runtime policy changes. New mock test includes the actual UI header with a poisoned `_countof`, runs the masked edit, validation, application/completion and thread-failure paths. 22/22 portable executable tests passed, including the OpenSSL manifest test; UI mock UBSan passed. See `tests/portable/V5.0.1-TEST-RESULTS.txt`. MSVC/Win32 build and live VPN enrollment remain unverified; run the new commit CI and manual Windows acceptance. No repository changes were made remotely.

## V5.1.0 — fatal VRAM popup and cumulative per-agent counter
- Base exact MANAGERMIR4v5.0.1-Hotfix ZIP. The supplied English screenshot matches the old English body and OK label; no actual popup PID/class/diagnostic log was supplied, so the original failure's cause is not established. Changed standard-button message order to background WM_COMMAND then BM_CLICK then bounded WM_CLOSE, requiring fresh verification each time; alternate positive IDs supported. Verified paths expanded to numbered/known client images within the same standard game path. No generic Error/OK closing or process kill. Existing hold/update gates remain.
- Counter persisted separately using existing DPAPI registry store; only increments once per tracked HWND destruction within 12 s of an accepted post while active; excludes hidden windows, failed sends, expiry and holds. Temporal confirmation is not proof of exclusive causation. Unknown/damaged stored value renders --; save failure retains in-memory total and retries. Does not include historical events or guarantee crash durability.
- T51 capability reuses T49 slot (no further nonce entropy reduction); new report frame 72 bytes with HMAC bound to Report tag. Old Master T49 accepts new Agent via old report layout. New Master T51 accepts old Agent base/resource heartbeat, but old Agent won't advertise TOOL MIR for T51. Upgrade both to retain all functions; no old-agent TOOL MIR eligibility. New master column migrates 13-column order/width from Columns41 to Columns51. No tool transfer frame changes.
- Local 23/23 portable test executables passed (including actual production watcher compiled with Win32 mocks and new OpenSSL HMAC wire test). Four changed portable tests also passed UBSan. Results in tests/portable/V5.1-TEST-RESULTS.txt. Windows protocol test adds count/tag tamper checks for CNG. No native MSVC/Windows runtime or MIR4 in this environment; full GitHub Actions build and one-machine pilot required. Test real English and Chinese dialog buttons, background, simultaneous popups, failed PostMessage/timeout, alternate ID, safe rejection, persistence and Master reconnect, old/new peer pairs, and all three UPDATE modes. Keep previous installers for rollback.

## V5.2 – expanded VRAM watcher
Exact V5.1 ZIP baseline. Production header now handles nonstandard dialog classes with strict fatal signature, nested/native and unreadable standard IDOK controls, alternate canonical game root, explicit owner rejection codes, timed synchronous BM_CLICK and SC_CLOSE fallback. Five bounded attempts, revalidation per attempt, 400ms nominal scan budget. Cumulative counter and wire unchanged. 23/23 portable executables and 4/4 UBSan passed; see tests/portable/V5.2-TEST-RESULTS.txt. These are not Windows API or MIR4 tests. Manual gate: verify popup from real game English and Chinese, no game/other-app close, count one per actual destroyed HWND after accepted request, hold gates and diagnostics, upgrade from V5.1 and counter persistence. Native build and installer smoke test must pass on Actions. Old documents and portable result logs consolidated without deleting tests.

## V5.3 – XT residual process recovery
- Base: exact MANAGERMIR4v5.2.zip. XT-only changes to process scanning, cleanup policy, game-only job gate, update quiescence, and Agent status. No change to TINKER policy, game updater, VPN, VRAM or wire structures. Version strings and packaging references updated.
- Portable GCC C17/G++ C++20: 24/24 executables passed; UBSan 4/4 passed (XT recovery mock, app launch, identity, profile). The actual new `xt_recovery.h` is executed in the fake process/window model, covering startup grace, stable headless condition, visible windows, disabled AUTO, asynchronous exit, multiple leftovers, persistence failure/retry, unchanged TINKER/game processes, unsafe path, unverified PID, incomplete scan and denied termination. Package membership checks, path boundary and reserved names are also exercised. No actual Win32 process APIs are run in the new mock; scanner/ACL behavior is code-reviewed, not tested against real Windows processes here. Existing Windows-only CNG, NTFS, transfer, protocol and persistence tests remain in CI.
- Manual acceptance: see HUONG-DAN-V5.3.md. Confirm no duplicate XT, no loss of existing game or TINKER process, no restart when paused or held, no cleanup of visible/minimized XT, no unsafe path termination, and correct overwrite of a previously locked XT file. Verify real Windows MSVC/installer smoke tests before deploying. If still blocked, inspect Agent status and Task Manager image paths; do not terminate unverified processes. Full Apps best-effort copy may still skip locked files. No assertion that real XT locks are resolved or real VRAM popup dismissal works.


## Lưu trữ kết quả portable trước V5.4

```text
===== V4.6-TEST-RESULTS.txt =====
app-close-test PASS (four games, asynchronous exit, XT/TK, deny, PID reuse)
PASS app_close_test
PASS: crash signatures, ACK guards, cooldown and launch gates
PASS app_crash_test
app-identity-test PASS
PASS app_identity_test
app-launch-test PASS
PASS app_launch_test
app-profile-cycle-test PASS (10 quick restarts, persistence, failure, new identity)
PASS app_profile_cycle_test
device-status-test OK
PASS device_status_test
PASS game_update_protocol_test
master-selection-test OK
PASS master_selection_test
master-status-test PASS
PASS master_status_test
PASS priority apply/restore, verified scope, restart, PID reuse and failed persistence/API (mock)
PASS priority_mock_test
reconnect-test OK
PASS reconnect_test
PASS resource metrics, column order, protocol capability and command IDs
PASS resource_policy_test
PASS lifecycle, no EXEs, stale-stage retry, cleanup failure, archive failure, active journal protection, rollback
PASS tool_sync_lifecycle_test
PASS tool path policy, limits, capability, rollback plan, auto state
PASS tool_sync_policy_test
PASS actual transaction helpers: 36 swap/rollback interruption pairs, repeated recovery, type mismatch
PASS tool_sync_transaction_mock_test
vpn recovery policy PASS
PASS vpn_recovery_test
PASS vram_policy_test
PASS actual VRAM watcher with mocked Win32: independent dialogs, owner/session, hold, retry, unrelated dialog, PID reuse
PASS vram_recovery_mock_test
PASS game_update_policy_test
PASS production manifest + real OpenSSL SHA-256 via mocked Windows I/O: known vectors, all-existing same-size stale file rejected, correct content accepted, missing/unreadable/dir/empty/cancel
PASS tool_sync_manifest_openssl_test
PASS lifecycle, no EXEs, stale-stage retry, cleanup failure, archive failure, active journal protection, rollback
SANITIZERS PASS tool_sync_lifecycle_test
PASS tool path policy, limits, capability, rollback plan, auto state
SANITIZERS PASS tool_sync_policy_test
PASS actual transaction helpers: 36 swap/rollback interruption pairs, repeated recovery, type mismatch
SANITIZERS PASS tool_sync_transaction_mock_test
PASS production manifest + real OpenSSL SHA-256 via mocked Windows I/O: known vectors, all-existing same-size stale file rejected, correct content accepted, missing/unreadable/dir/empty/cancel
SANITIZERS PASS tool_sync_manifest_openssl_test


===== V4.7-TEST-RESULTS.txt =====
app-close-test PASS (four games, asynchronous exit, XT/TK, deny, PID reuse)
PASS app_close_test
PASS: crash signatures, ACK guards, cooldown and launch gates
PASS app_crash_test
app-identity-test PASS
PASS app_identity_test
app-launch-test PASS
PASS app_launch_test
app-profile-cycle-test PASS (10 quick restarts, persistence, failure, new identity)
PASS app_profile_cycle_test
device-status-test OK
PASS device_status_test
PASS game_update_protocol_test
master-selection-test OK
PASS master_selection_test
master-status-test PASS
PASS master_status_test
PASS priority apply/restore, verified scope, restart, PID reuse and failed persistence/API (mock)
PASS priority_mock_test
reconnect-test OK
PASS reconnect_test
PASS resource metrics, column order, protocol capability and command IDs
PASS resource_policy_test
PASS lifecycle, scoped XT/TINKER, other AUTO unchanged, other busy process ignored, reboot rollback, no EXEs, stale-stage retry, cleanup failure, archive failure, active journal protection, rollback
PASS tool_sync_lifecycle_test
PASS tool path policy, limits, capability, rollback plan, auto state
PASS tool_sync_policy_test
PASS actual transaction helpers: 36 swap/rollback interruption pairs, repeated recovery, type mismatch
PASS tool_sync_transaction_mock_test
vpn recovery policy PASS
PASS vpn_recovery_test
PASS vram_policy_test
PASS actual VRAM watcher with mocked Win32: independent dialogs, owner/session, hold, retry, unrelated dialog, PID reuse
PASS vram_recovery_mock_test
PASS game_update_policy_test
PASS production manifest + real OpenSSL SHA-256 via mocked Windows I/O: known vectors, all-existing same-size stale file rejected, correct content accepted, missing/unreadable/dir/empty/cancel
PASS tool_sync_manifest_openssl_test
PASS lifecycle, scoped XT/TINKER, other AUTO unchanged, other busy process ignored, reboot rollback, no EXEs, stale-stage retry, cleanup failure, archive failure, active journal protection, rollback
UBSAN PASS tool_sync_lifecycle_test
PASS tool path policy, limits, capability, rollback plan, auto state
UBSAN PASS tool_sync_policy_test
PASS actual transaction helpers: 36 swap/rollback interruption pairs, repeated recovery, type mismatch
UBSAN PASS tool_sync_transaction_mock_test


===== V4.8-TEST-RESULTS.txt =====
app-close-test PASS (four games, asynchronous exit, XT/TK, deny, PID reuse)
PASS app_close_test
PASS: crash signatures, ACK guards, cooldown and launch gates
PASS app_crash_test
app-identity-test PASS
PASS app_identity_test
app-launch-test PASS
PASS app_launch_test
app-profile-cycle-test PASS (10 quick restarts, persistence, failed writes, selected-tool refresh, renamed runtime, one-shot trial)
PASS app_profile_cycle_test
device-status-test OK
PASS device_status_test
PASS game_update_protocol_test
master-selection-test OK
PASS master_selection_test
master-status-test PASS
PASS master_status_test
PASS priority apply/restore, verified scope, restart, PID reuse and failed persistence/API (mock)
PASS priority_mock_test
reconnect-test OK
PASS reconnect_test
PASS resource metrics, column order, protocol capability and command IDs
PASS resource_policy_test
PASS lifecycle, scoped XT/TINKER, other AUTO unchanged, other busy process ignored, reboot rollback, no EXEs, stale-stage retry, cleanup failure, archive failure, active journal protection, rollback
PASS tool_sync_lifecycle_test
PASS tool path policy, limits, capability, rollback plan, auto state
PASS tool_sync_policy_test
PASS actual transaction helpers: 36 swap/rollback interruption pairs, repeated recovery, type mismatch
PASS tool_sync_transaction_mock_test
vpn recovery policy PASS
PASS vpn_recovery_test
PASS vram_policy_test
PASS actual VRAM watcher with mocked Win32: independent dialogs, owner/session, hold, retry, unrelated dialog, PID reuse
PASS vram_recovery_mock_test
PASS game_update_policy_test
PASS production manifest + real OpenSSL SHA-256 via mocked Windows I/O: known vectors, all-existing same-size stale file rejected, correct content accepted, missing/unreadable/dir/empty/cancel
PASS tool_sync_manifest_openssl_test
app-profile-cycle-test PASS (10 quick restarts, persistence, failed writes, selected-tool refresh, renamed runtime, one-shot trial)
UBSAN PASS app_profile_cycle_test
PASS lifecycle, scoped XT/TINKER, other AUTO unchanged, other busy process ignored, reboot rollback, no EXEs, stale-stage retry, cleanup failure, archive failure, active journal protection, rollback
UBSAN PASS tool_sync_lifecycle_test
app-identity-test PASS
UBSAN PASS app_identity_test


===== V4.9-TEST-RESULTS.txt =====
app-close-test PASS (four games, asynchronous exit, XT/TK, deny, PID reuse)
PASS app_close_test
PASS: crash signatures, ACK guards, cooldown and launch gates
PASS app_crash_test
app-identity-test PASS
PASS app_identity_test
app-launch-test PASS
PASS app_launch_test
app-profile-cycle-test PASS (10 quick restarts, persistence, failed writes, selected-tool refresh, renamed runtime, one-shot trial)
PASS app_profile_cycle_test
device-status-test OK
PASS device_status_test
PASS game_update_protocol_test
master-selection-test OK
PASS master_selection_test
master-status-test PASS
PASS master_status_test
PASS priority apply/restore, verified scope, restart, PID reuse and failed persistence/API (mock)
PASS priority_mock_test
reconnect-test OK
PASS reconnect_test
PASS resource metrics, column order, protocol capability and command IDs
PASS resource_policy_test
PASS full-copy hold, skip, independent scoped lifecycle, scoped XT/TINKER, other AUTO unchanged, other busy process ignored, reboot rollback, no EXEs, stale-stage retry, cleanup failure, archive failure, active journal protection, rollback
PASS tool_sync_lifecycle_test
PASS tool path policy, limits, capability, rollback plan, auto state
PASS tool_sync_policy_test
PASS actual transaction helpers: 36 swap/rollback interruption pairs, repeated recovery, type mismatch
PASS tool_sync_transaction_mock_test
vpn recovery policy PASS
PASS vpn_recovery_test
PASS vram_policy_test
PASS actual VRAM watcher with mocked Win32: independent dialogs, owner/session, hold, retry, unrelated dialog, PID reuse
PASS vram_recovery_mock_test
PASS game_update_policy_test
PASS production full-copy worker: overwrite, locked skip, new directory, local-only retained, cancellation
PASS production manifest + real OpenSSL SHA-256 via mocked Windows I/O: known vectors, all-existing same-size stale file rejected, correct content accepted, missing/unreadable/dir/empty/cancel
PASS tool_sync_manifest_openssl_test
PASS full-copy hold, skip, independent scoped lifecycle, scoped XT/TINKER, other AUTO unchanged, other busy process ignored, reboot rollback, no EXEs, stale-stage retry, cleanup failure, archive failure, active journal protection, rollback
UBSAN PASS tool_sync_lifecycle_test
PASS tool path policy, limits, capability, rollback plan, auto state
UBSAN PASS tool_sync_policy_test
PASS production full-copy worker: overwrite, locked skip, new directory, local-only retained, cancellation
PASS production manifest + real OpenSSL SHA-256 via mocked Windows I/O: known vectors, all-existing same-size stale file rejected, correct content accepted, missing/unreadable/dir/empty/cancel
UBSAN PASS full-copy-worker


===== V5.0-TEST-RESULTS.txt =====
app-close-test PASS (four games, asynchronous exit, XT/TK, deny, PID reuse)
PASS app_close_test
PASS: crash signatures, ACK guards, cooldown and launch gates
PASS app_crash_test
app-identity-test PASS
PASS app_identity_test
app-launch-test PASS
PASS app_launch_test
app-profile-cycle-test PASS (10 quick restarts, persistence, failed writes, selected-tool refresh, renamed runtime, one-shot trial)
PASS app_profile_cycle_test
device-status-test OK
PASS device_status_test
PASS game_update_protocol_test
master-selection-test OK
PASS master_selection_test
master-status-test PASS
PASS master_status_test
PASS priority apply/restore, verified scope, restart, PID reuse and failed persistence/API (mock)
PASS priority_mock_test
reconnect-test OK
PASS reconnect_test
PASS resource metrics, column order, protocol capability and command IDs
PASS resource_policy_test
PASS full-copy hold, skip, independent scoped lifecycle, scoped XT/TINKER, other AUTO unchanged, other busy process ignored, reboot rollback, no EXEs, stale-stage retry, cleanup failure, archive failure, active journal protection, rollback
PASS tool_sync_lifecycle_test
PASS tool path policy, limits, capability, rollback plan, auto state
PASS tool_sync_policy_test
PASS actual transaction helpers: 36 swap/rollback interruption pairs, repeated recovery, type mismatch
PASS tool_sync_transaction_mock_test
vpn-key-policy PASS: 16 format cases + all 19 VPN states
PASS vpn_key_policy_test
vpn recovery policy PASS
PASS vpn_recovery_test
PASS vram_policy_test
PASS actual VRAM watcher with mocked Win32: independent dialogs, owner/session, hold, retry, unrelated dialog, PID reuse
PASS vram_recovery_mock_test
PASS game_update_policy_test
PASS production full-copy worker: overwrite, locked skip, new directory, local-only retained, cancellation
PASS production manifest + real OpenSSL SHA-256 via mocked Windows I/O: known vectors, all-existing same-size stale file rejected, correct content accepted, missing/unreadable/dir/empty/cancel
PASS tool_sync_manifest_openssl_test
vpn-key-policy PASS: 16 format cases + all 19 VPN states
UBSAN PASS vpn_key_policy_test


===== V5.0.1-TEST-RESULTS.txt =====
app-close-test PASS (four games, asynchronous exit, XT/TK, deny, PID reuse)
PASS app_close_test
PASS: crash signatures, ACK guards, cooldown and launch gates
PASS app_crash_test
app-identity-test PASS
PASS app_identity_test
app-launch-test PASS
PASS app_launch_test
app-profile-cycle-test PASS (10 quick restarts, persistence, failed writes, selected-tool refresh, renamed runtime, one-shot trial)
PASS app_profile_cycle_test
device-status-test OK
PASS device_status_test
PASS game_update_protocol_test
master-selection-test OK
PASS master_selection_test
master-status-test PASS
PASS master_status_test
PASS priority apply/restore, verified scope, restart, PID reuse and failed persistence/API (mock)
PASS priority_mock_test
reconnect-test OK
PASS reconnect_test
PASS resource metrics, column order, protocol capability and command IDs
PASS resource_policy_test
PASS full-copy hold, skip, independent scoped lifecycle, scoped XT/TINKER, other AUTO unchanged, other busy process ignored, reboot rollback, no EXEs, stale-stage retry, cleanup failure, archive failure, active journal protection, rollback
PASS tool_sync_lifecycle_test
PASS tool path policy, limits, capability, rollback plan, auto state
PASS tool_sync_policy_test
PASS actual transaction helpers: 36 swap/rollback interruption pairs, repeated recovery, type mismatch
PASS tool_sync_transaction_mock_test
vpn-key-policy PASS: 16 format cases + all 19 VPN states
PASS vpn_key_policy_test
VPN UI mock PASS (mask, key validation, application, cleanup, no _countof dependency)
PASS vpn_key_ui_mock_test
vpn recovery policy PASS
PASS vpn_recovery_test
PASS vram_policy_test
PASS actual VRAM watcher with mocked Win32: independent dialogs, owner/session, hold, retry, unrelated dialog, PID reuse
PASS vram_recovery_mock_test
PASS game_update_policy_test
PASS production full-copy worker: overwrite, locked skip, new directory, local-only retained, cancellation
PASS production manifest + real OpenSSL SHA-256 via mocked Windows I/O: known vectors, all-existing same-size stale file rejected, correct content accepted, missing/unreadable/dir/empty/cancel
PASS tool_sync_manifest_openssl_test
VPN UI mock PASS (mask, key validation, application, cleanup, no _countof dependency)
UBSAN-PASS vpn_key_ui_mock_test


===== V5.1-TEST-RESULTS.txt =====
app-close-test PASS (four games, asynchronous exit, XT/TK, deny, PID reuse)
PASS app_close_test
PASS: crash signatures, ACK guards, cooldown and launch gates
PASS app_crash_test
app-identity-test PASS
PASS app_identity_test
app-launch-test PASS
PASS app_launch_test
app-profile-cycle-test PASS (10 quick restarts, persistence, failed writes, selected-tool refresh, renamed runtime, one-shot trial)
PASS app_profile_cycle_test
device-status-test OK
PASS device_status_test
PASS game_update_protocol_test
master-selection-test OK
PASS master_selection_test
master-status-test PASS
PASS master_status_test
PASS priority apply/restore, verified scope, restart, PID reuse and failed persistence/API (mock)
PASS priority_mock_test
reconnect-test OK
PASS reconnect_test
PASS resource metrics, column order, protocol capability and command IDs
PASS resource_policy_test
PASS full-copy hold, skip, independent scoped lifecycle, scoped XT/TINKER, other AUTO unchanged, other busy process ignored, reboot rollback, no EXEs, stale-stage retry, cleanup failure, archive failure, active journal protection, rollback
PASS tool_sync_lifecycle_test
PASS tool path policy, limits, capability, rollback plan, auto state
PASS tool_sync_policy_test
PASS actual transaction helpers: 36 swap/rollback interruption pairs, repeated recovery, type mismatch
PASS tool_sync_transaction_mock_test
vpn-key-policy PASS: 16 format cases + all 19 VPN states
PASS vpn_key_policy_test
VPN UI mock PASS (mask, key validation, application, cleanup, no _countof dependency)
PASS vpn_key_ui_mock_test
vpn recovery policy PASS
PASS vpn_recovery_test
PASS vram_policy_test
PASS actual VRAM watcher: EN/ZH, numbered owner, background command, alternate ID, failure/hold/expiry, destruction-only count, persistence
PASS vram_recovery_mock_test
PASS game_update_policy_test
PASS production full-copy worker: overwrite, locked skip, new directory, local-only retained, cancellation
PASS production manifest + real OpenSSL SHA-256 via mocked Windows I/O: known vectors, all-existing same-size stale file rejected, correct content accepted, missing/unreadable/dir/empty/cancel
PASS tool_sync_manifest_openssl_test
PASS VRAM report wire layout, legacy/new capability markers, SHA-256 HMAC count/tag/key tamper rejection
PASS vram_wire_openssl_test
PASS actual VRAM watcher: EN/ZH, numbered owner, background command, alternate ID, failure/hold/expiry, destruction-only count, persistence
UBSAN-PASS vram_recovery_mock_test
UBSAN-PASS vram_policy_test
UBSAN-PASS game_update_protocol_test
PASS resource metrics, column order, protocol capability and command IDs
UBSAN-PASS resource_policy_test


=== V5.2 ===
app-close-test PASS (four games, asynchronous exit, XT/TK, deny, PID reuse)
PASS app_close_test
PASS: crash signatures, ACK guards, cooldown and launch gates
PASS app_crash_test
app-identity-test PASS
PASS app_identity_test
app-launch-test PASS
PASS app_launch_test
app-profile-cycle-test PASS (10 quick restarts, persistence, failed writes, selected-tool refresh, renamed runtime, one-shot trial)
PASS app_profile_cycle_test
device-status-test OK
PASS device_status_test
PASS game_update_protocol_test
master-selection-test OK
PASS master_selection_test
master-status-test PASS
PASS master_status_test
PASS priority apply/restore, verified scope, restart, PID reuse and failed persistence/API (mock)
PASS priority_mock_test
reconnect-test OK
PASS reconnect_test
PASS resource metrics, column order, protocol capability and command IDs
PASS resource_policy_test
PASS full-copy hold, skip, independent scoped lifecycle, scoped XT/TINKER, other AUTO unchanged, other busy process ignored, reboot rollback, no EXEs, stale-stage retry, cleanup failure, archive failure, active journal protection, rollback
PASS tool_sync_lifecycle_test
PASS tool path policy, limits, capability, rollback plan, auto state
PASS tool_sync_policy_test
PASS actual transaction helpers: 36 swap/rollback interruption pairs, repeated recovery, type mismatch
PASS tool_sync_transaction_mock_test
vpn-key-policy PASS: 16 format cases + all 19 VPN states
PASS vpn_key_policy_test
VPN UI mock PASS (mask, key validation, application, cleanup, no _countof dependency)
PASS vpn_key_ui_mock_test
vpn recovery policy PASS
PASS vpn_recovery_test
PASS vram_policy_test
PASS V5.2 watcher: EN/ZH, 5 bounded attempts, alternate game path/class, nested controls, IDOK unreadable, text fallback, rejected prefix collision, failure/hold/expiry, destruction-only count, persistence
PASS vram_recovery_mock_test
PASS game_update_policy_test
PASS production full-copy worker: overwrite, locked skip, new directory, local-only retained, cancellation
PASS production manifest + real OpenSSL SHA-256 via mocked Windows I/O: known vectors, all-existing same-size stale file rejected, correct content accepted, missing/unreadable/dir/empty/cancel
PASS tool_sync_manifest_openssl_test
PASS VRAM report wire layout, legacy/new capability markers, SHA-256 HMAC count/tag/key tamper rejection
PASS vram_wire_openssl_test
UBSAN-PASS vram_policy_test
PASS V5.2 watcher: EN/ZH, 5 bounded attempts, alternate game path/class, nested controls, IDOK unreadable, text fallback, rejected prefix collision, failure/hold/expiry, destruction-only count, persistence
UBSAN-PASS vram_recovery_mock_test
UBSAN-PASS game_update_protocol_test
PASS resource metrics, column order, protocol capability and command IDs
UBSAN-PASS resource_policy_test


=== V5.3 (Linux portable, no real Win32) ===
app-close-test PASS (four games, asynchronous exit, XT/TK, deny, PID reuse)
PASS app_close_test
PASS: crash signatures, ACK guards, cooldown and launch gates
PASS app_crash_test
app-identity-test PASS
PASS app_identity_test
app-launch-test PASS
PASS app_launch_test
app-profile-cycle-test PASS (10 quick restarts, persistence, failed writes, selected-tool refresh, renamed runtime, one-shot trial)
PASS app_profile_cycle_test
device-status-test OK
PASS device_status_test
PASS game_update_protocol_test
master-selection-test OK
PASS master_selection_test
master-status-test PASS
PASS master_status_test
PASS priority apply/restore, verified scope, restart, PID reuse and failed persistence/API (mock)
PASS priority_mock_test
reconnect-test OK
PASS reconnect_test
PASS resource metrics, column order, protocol capability and command IDs
PASS resource_policy_test
PASS full-copy hold, skip, independent scoped lifecycle, scoped XT/TINKER, other AUTO unchanged, other busy process ignored, reboot rollback, no EXEs, stale-stage retry, cleanup failure, archive failure, active journal protection, rollback
PASS tool_sync_lifecycle_test
PASS tool path policy, limits, capability, rollback plan, auto state
PASS tool_sync_policy_test
PASS actual transaction helpers: 36 swap/rollback interruption pairs, repeated recovery, type mismatch
PASS tool_sync_transaction_mock_test
vpn-key-policy PASS: 16 format cases + all 19 VPN states
PASS vpn_key_policy_test
VPN UI mock PASS (mask, key validation, application, cleanup, no _countof dependency)
PASS vpn_key_ui_mock_test
vpn recovery policy PASS
PASS vpn_recovery_test
PASS vram_policy_test
PASS V5.2 watcher: EN/ZH, 5 bounded attempts, alternate game path/class, nested controls, IDOK unreadable, text fallback, rejected prefix collision, failure/hold/expiry, destruction-only count, persistence
PASS vram_recovery_mock_test
XT recovery mock PASS: headless grace, startup grace, two residuals, other slots untouched, async exit, job gate, pending persistence, AUTO off, visible window, PID verification, unsafe image, uncertainty, missing profile, denied termination
PASS xt_recovery_mock_test
PASS game_update_policy_test
PASS production full-copy worker: overwrite, locked skip, new directory, local-only retained, cancellation
PASS production manifest + real OpenSSL SHA-256 via mocked Windows I/O: known vectors, all-existing same-size stale file rejected, correct content accepted, missing/unreadable/dir/empty/cancel
PASS tool_sync_manifest_openssl_test
PASS VRAM report wire layout, legacy/new capability markers, SHA-256 HMAC count/tag/key tamper rejection
PASS vram_wire_openssl_test
XT recovery mock PASS: headless grace, startup grace, two residuals, other slots untouched, async exit, job gate, pending persistence, AUTO off, visible window, PID verification, unsafe image, uncertainty, missing profile, denied termination
UBSAN-PASS xt_recovery_mock_test
app-launch-test PASS
UBSAN-PASS app_launch_test
app-identity-test PASS
UBSAN-PASS app_identity_test
app-profile-cycle-test PASS (10 quick restarts, persistence, failed writes, selected-tool refresh, renamed runtime, one-shot trial)
UBSAN-PASS app_profile_cycle_test

```


## V5.4 — RenderScaleDX11 1.1 integration

Local Linux tests: 24/24 portable Manager executables passed, including existing XT recovery, TINKER recovery/policy, VRAM mock, TOOL MIR lifecycle/manifest, CPU/resource policy, VPN, game update and selection. Three pre-existing minified files (`app_control.h`, `app_crash_policy.h`, `tool_sync_lifecycle.h`) trigger GCC misleading-indentation warnings; tests were rerun with `-Wno-misleading-indentation` only, without editing those modules. The new FPS tests in `game_update_protocol_test.c` passed with `-Wall -Wextra -Werror`: 168 valid settings pairs, invalid syntax, 16 distinct command IDs, nonce marker and preservation of remaining bytes, 240 operation-policy combinations (5 × 3 × 2 × 2 × 2 × 2 = 240). UBSan 5/5 (new game-update/FPS policy, XT recovery, app launch, identity, profile cycle). Original RenderScale `test_settings.c` and `test_rect.c` both passed; original `build.sh` cross-compiled DLL successfully (rebuild hash differs, so the exact original binary remains embedded). SHA-256 of embedded bytes matches supplied binary.

Native Windows test added to the existing `protocol-test` target: disposable directory and real filesystem, fake Agent busy state, first install, foreign DLL/config refusal, FPS preserve scale with Auto on, restore 0, busy refusal, graphics restore, invalid config refusal, removal preserving log. The target also checks signed capability marker tampering. **This Windows test has not run in this Linux environment.** The same applies to MSVC build, installer, real LAN/VPN, process/window tracking and MIR4 DLL behavior. Run GitHub Actions and manual acceptance checklist before deployment.

No existing tests removed. Archived history text moved into this file; V5.3 guide moved into LICH-SU-PHIEN-BAN.md.

## V5.4.1 hotfix validation (Linux, 2026-12-06)
- 24 portable executable suites passed (21 C suites, one C++ game update policy, two OpenSSL portable suites). Existing misleading-indentation warnings not promoted to errors.
- VRAM policy and production-header mock tests passed with UBSan. Exact ID2 OK, texture and rendering-resource signatures, Cancel/blank/disabled and unrelated errors, overlapping dialogs, command and click escalation, 60-second cooldown/retry, count confirmation, canonical RenderScale path and existing regression tests.
- Windows-only suites, MSVC, installer and real MIR4 runtime not run.
