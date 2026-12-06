# Lịch sử tài liệu phiên bản (V3.2–V5.1)

Tài liệu lưu trữ; dùng hướng dẫn V5.2 cho BUILD hiện tại.

## Tài liệu gốc: HUONG-DAN-V3.2.md

# HƯỚNG DẪN PHAMHUNG LINK V3.2

## 1. Cập nhật GitHub BOOTMANAGERC

1. Giải nén ZIP. Mở thư mục `PhamHung-Link-V3.2`, không tải cả thư mục ngoài lên dưới dạng một thư mục lồng.
2. Để dễ giữ đúng cấu trúc, dùng GitHub Desktop (https://desktop.github.com/), đăng nhập và Clone repo `phamhung-1508/BOOTMANAGERC`. Trong GitHub Desktop chọn Repository > Show in Explorer. Sao chép toàn bộ nội dung gói V3.2 vào repo, chọn Replace khi trùng. Không xóa thư mục `.git`. Có thể xóa tài liệu `HUONG-DAN-V3.md` và `HUONG-DAN-V3.1.md` cũ; không xóa các thư mục mã nguồn. Commit to main và Push origin.
3. Nếu dùng trình duyệt: https://github.com/phamhung-1508/BOOTMANAGERC/upload/main . Kéo nguyên các folder `src`, `installer`, `scripts`, `tests`, `assets`, `.github` và file gốc vào trang Upload files. Nếu `.github` không lên, mở `.github/workflows/build.yml` trên GitHub, dùng Edit và thay toàn bộ bằng file build.yml mới. Chỉ commit một lần nếu có thể. File `.gitignore` không bắt buộc cho build. Không upload ZIP như một file duy nhất.
4. Kiểm tra file `src/setup_config.c`, `src/firewall.c`, `src/firewall.h`, `src/reconnect.h`, `tests/reconnect_test.c`, `tests/persistence_test.c`, `assets/master.ico`, `assets/master.rc`, `assets/agent.ico`, `assets/agent.rc`, `HUONG-DAN-V3.2.md` và workflow V3.2 có mặt. CMakeLists.txt phải có version 3.2.0. Không cần tải MSI thủ công hoặc nhập GitHub Secrets.
5. Mở https://github.com/phamhung-1508/BOOTMANAGERC/actions . Chọn Build Windows All In One x64. Khi push vào main, workflow tự chạy; hoặc chọn Run workflow > main > Run workflow.
6. Chờ job thành công (dấu xanh). Nếu đỏ, mở bước lỗi đầu tiên và sao chép log (che thông tin riêng tư). Tải Artifact `PhamHung-Link-V3.2-All-In-One-x64` trong trang của lần chạy thành công mới nhất, giải nén một lần.
7. Kết quả mong đợi: `PhamHung-Master.exe`, `PhamHung-Agent.exe`, SHA256SUMS.txt và tài liệu. Mỗi PC chỉ nhận một bộ cài EXE đúng vai trò. Chúng không phải portable EXE; sau cài có file chương trình, helper, dịch vụ, shortcut. Không cần tải thêm Tailscale MSI, VS, CMake hoặc Inno Setup thủ công trên PC sử dụng.

## 2. Nâng cấp V3.0 / V3.1 đang dùng

- Dùng đúng tài khoản Windows đã tạo khóa/cấu hình ở bản trước; DPAPI phụ thuộc tài khoản. Đóng Master/Agent hiện tại bình thường. Nên sao lưu gói EXE V3.1 đã build thành công để có thể quay lại nếu cần. Nếu đang truy cập qua Tailscale thì phải có đường điều khiển khác trước khi đóng (VPN riêng có thể dừng).
- Chạy bộ cài V3.2, cấp quyền quản trị khi Windows hỏi. Cài đè đúng đường dẫn `C:\Program Files\PhamHung Link`. Không gỡ Tailscale hoặc xóa Registry. Khóa gốc Master, Config Agent, cache, bản nháp và task name giữ nguyên định dạng của V3.1. Không đổi mật khẩu/đổi tài khoản Windows trong quá trình nâng cấp.
- Nếu đã dùng V3.1, tên máy cấp khóa gần nhất, khóa tương ứng và danh sách máy được khôi phục từ dữ liệu cũ. Nếu nâng cấp thẳng từ V3.0, tên cấp khóa gần nhất chưa từng được lưu: nhập lại tên đúng một lần. Không tạo khóa gốc mới.
- Shortcut `PhamHung Link - Master` (xanh lam) hoặc `PhamHung Link - Agent` (xanh lục) trên Desktop. Mở shortcut, không chạy lại bộ cài mỗi lần.

## 3. VPN và tùy chọn cài đặt

- Tailscale đang tồn tại ở đường dẫn mặc định: bỏ qua MSI, không thay đổi tài khoản, không hỏi lại Auth Key. Tailscale ở đường dẫn không chuẩn hoặc cài chưa đủ: không cài đè; setup cảnh báo, vẫn cài PhamHung Link để dùng LAN. Nếu VPN cũ vẫn kết nối, có thể sử dụng IP VPN hiện tại.
- Chưa có Tailscale: bộ cài dùng MSI x64 1.104.7 chính thức đã xác minh chữ ký khi build. Nếu lỗi, tiếp tục cài LAN và thông báo. Không tự gỡ driver/cài lại cưỡng bức. Mã 3010/1641 có thể yêu cầu restart; kiểm tra lại VPN sau restart.
- Muốn chỉ dùng LAN: bỏ tích cài Tailscale nếu chưa có.
- Auth Key là tùy chọn cho lần cài mới; không gửi KEY cho người khác, không ghi vào GitHub hoặc EXE. Để trống nếu chỉ dùng LAN hoặc đăng nhập Tailscale sau. Với Tailscale cũ chưa đăng nhập, dùng client chính thức để xác thực. Tạo/thu hồi khóa: https://login.tailscale.com/admin/settings/keys .
- Tùy chọn thứ hai: chỉ tích "Dung dich vu Tailscale khi dong PhamHung Link" trên PC dành riêng VPN cho PhamHung Link. Khi tích, bộ cài chuyển service sang Manual và lưu lựa chọn; nếu bỏ tích thì để lại/khôi phục chính sách trước đó. Không dùng tùy chọn này nếu RDP/SSH/exit node/subnet router phụ thuộc VPN. V3.0 không lưu loại khởi động trước đó, khi bỏ chế độ riêng từ V3.0 mặc định khôi phục Automatic. Service Disabled do admin sẽ không tự bật. Một vai trò trên mỗi PC.
- Tailscale chính thức: https://tailscale.com/download/windows ; tài liệu MSI: https://tailscale.com/docs/install/windows/msi .

## 4. Thiết lập máy chính và máy con

Máy chính: mở shortcut, quan sát IP LAN/VPN, nhập tên đúng chính tả của máy con, bấm Tạo khóa riêng, sao chép 64 ký tự qua kênh riêng. Chỉ cổng TCP 47321 trên mạng Private/LAN và adapter Tailscale được phép. V3.2 kiểm tra/cấu hình quy tắc riêng khi mở Master, lặp lại mỗi 15 giây nếu LAN hoặc VPN chưa cấu hình được, mỗi 60 giây nếu đã tạo được cả hai. Nếu VPN khởi động chậm, Master sẽ thử lại khi card Tailscale xuất hiện và có IPv4. Không cần chạy lại bộ cài hoặc gõ PowerShell. Các dòng Firewall OK chỉ xác nhận quy tắc cục bộ, không chứng minh đường truyền hoặc ACL Tailscale hoạt động.

**Nếu mạng LAN Public:** dưới bảng máy con có nút **Kiểm tra / sửa mạng LAN - VPN**. Bấm nút, xác nhận kiểm tra mạng; nếu có adapter Ethernet/Wi-Fi đang dùng IP nội bộ và hồ sơ Public, chương trình hỏi YES/NO riêng cho hồ sơ đó. Chỉ bấm YES nếu đó là mạng nội bộ riêng đáng tin cậy. Windows sẽ chuyển hồ sơ đó sang Private; có thể áp dụng các quy tắc Private của ứng dụng khác. Không tự động đổi toàn bộ mạng Public. Nếu Windows từ chối, dùng Settings > Network & Internet > Ethernet (hoặc Wi-Fi) > Network profile > Private khi phù hợp. Master tự thử lại Firewall. Không vô hiệu hóa Block, không tắt Firewall, không mở cổng modem. Nếu có Block trên hồ sơ đang hoạt động, kiểm tra Windows Security > Firewall & network protection > Advanced settings (với quản trị viên chịu trách nhiệm).

Máy con: chọn EXE XT/TINKER/Mir4global, nhập tên, IP LAN/VPN của Master và khóa riêng. Bấm Liên kết LAN / VPN để lưu cấu hình hoạt động. Nếu sửa các ô mà chưa bấm Liên kết, đây chỉ là bản nháp được lưu; kết nối vẫn dùng cấu hình đã áp dụng. Ngắt liên kết không tự xóa đường dẫn hoặc khóa đã nhập và sẽ lưu lựa chọn không tự kết nối. Khi đã bấm Liên kết, Agent tự dùng cấu hình đã áp dụng sau khi đăng nhập Windows, thử lại khoảng 2,5 giây sau mỗi vòng trao đổi (có thời gian chờ TCP/handshake). Nếu có cả hai IP, ưu tiên LAN, lỗi LAN thì thử VPN; khi LAN trở lại sẽ ưu tiên LAN ở vòng tiếp theo. Bấm Liên kết hoặc Ngắt liên kết đánh thức vòng lặp ngay, bỏ qua kết quả cũ. Tự chạy sau reset cần bật tích chạy cùng Windows và đăng nhập tài khoản đã cấp quyền. Không cần nhập lại IP/tên/khóa.

XT/TINKER tự động chạy elevated chỉ khi thư mục chứa ứng dụng được quản trị viên bảo vệ: cài toàn bộ ứng dụng đáng tin cậy vào `C:\Program Files\PhamHung Link\Apps\XT` và `...\Apps\TINKER`, không chỉ chép riêng EXE. Nếu quyền file không phù hợp, dùng File Explorer > Properties > Security > Advanced để kiểm tra và chuẩn hóa quyền trên cây Apps: owner Administrators hoặc SYSTEM; Users chỉ Read & execute, không Modify/Write; Administrators và SYSTEM Full control. Chỉ thay quyền trên Apps đã kiểm tra nội dung đáng tin cậy, không thay quyền thư mục Windows hay thư mục khác. Script bảo trì cũ vẫn có trong source nếu quản trị viên muốn dùng, không phải bước cài đặt hoặc kết nối. Mir4global chỉ giám sát. Lệnh UPDATE GAME chỉ đóng Mir4G số trong đúng thư mục đã chọn.

Master lưu tên cấp khóa cuối và tái tạo khóa, tên/IP máy từng kết nối. Máy chưa gửi heartbeat mới luôn hiện MẤT KẾT NỐI, không hiển thị uptime hoặc trạng thái app cũ như dữ liệu hiện tại. Agent lưu đường dẫn, IP, tên, khóa, trạng thái liên kết, chế độ auto, lựa chọn task và bản nháp. Vị trí/kích thước lưu khi đóng cửa sổ. Không lưu lệnh remote chờ qua khởi động lại. Chỉ giữ tối đa 256 máy như V3.0.

## 5. Kiểm tra lỗi

- Bộ cài tự bật logging. Khi lỗi, xem `Setup Log ... .txt` trong `%TEMP%` (hoặc chạy bộ cài từ cửa sổ cmd với `/LOG="C:\Users\...\Desktop\PhamHung-setup.log"`, chọn đường dẫn thật đã tồn tại). Nhật ký MSI: `%LOCALAPPDATA%\PhamHungLink-tailscale-msi.log` của tài khoản cài đặt; log tạo khi thực sự gọi MSI. Kiểm tra và che thông tin cá nhân/khóa trước khi chia sẻ.
- Khi lỗi cấu hình bắt buộc, trang cuối báo Installation incomplete, exit code 1; file có thể đã được chép, không coi là cài thành công. Khi chỉ VPN lỗi, trang cuối báo cảnh báo và ứng dụng LAN vẫn được cài. Không có cam kết MSI/VPN luôn thành công.
- Không cần PowerShell: mở Services bằng Windows Search hoặc `services.msc` để kiểm tra Tailscale. Mở Task Scheduler bằng Windows Search, Task Scheduler Library > PhamHungLink-Agent để kiểm tra task. Trong Master dùng nút Kiểm tra / sửa mạng LAN - VPN và đọc mã HRESULT. Agent dùng thanh trạng thái xanh lá (LAN), xanh dương (VPN), cam (đang kết nối lại) và xám (chưa liên kết), có dòng lý do lỗi. V3.2 không gọi PS1 trong setup hoặc tự cấu hình mạng. Nếu có VPN riêng chưa sẵn sàng, hiển thị thông báo trong ứng dụng, không bắt bấm OK mới bắt đầu kết nối.
- Nếu không đọc được khóa/cấu hình cũ, mở lại bằng đúng tài khoản cũ; không xóa Registry hoặc tạo seed mới vì sẽ mất liên kết. Nếu master có khóa gốc cũ, tất cả tên máy và khóa tương ứng vẫn hợp lệ.
- Chỉ triển khai sau khi build và kiểm thử trên Windows thật. Xem TESTING.md. Không phát hành rộng khi còn lỗi. UAC vẫn cần cấp phép khi cài; shortcut Master có thể yêu cầu Administrator khi mở. Agent task chạy sau đăng nhập bằng tài khoản được cấp quyền; không bypass UAC.


---

## Tài liệu gốc: HUONG-DAN-V3.3.md

# HƯỚNG DẪN PHAMHUNG LINK V3.3

## 1. Cập nhật GitHub BOOTMANAGERC

1. Giải nén ZIP. Mở thư mục `PhamHung-Link-V3.3`, không tải cả thư mục ngoài lên dưới dạng một thư mục lồng.
2. Để dễ giữ đúng cấu trúc, dùng GitHub Desktop (https://desktop.github.com/), đăng nhập và Clone repo `phamhung-1508/BOOTMANAGERC`. Trong GitHub Desktop chọn Repository > Show in Explorer. Sao chép toàn bộ nội dung gói V3.3 vào repo, chọn Replace khi trùng. Không xóa thư mục `.git`. Có thể xóa tài liệu `HUONG-DAN-V3.md`, `HUONG-DAN-V3.1.md` và `HUONG-DAN-V3.2.md` cũ; không xóa các thư mục mã nguồn. Commit to main và Push origin.
3. Nếu dùng trình duyệt: https://github.com/phamhung-1508/BOOTMANAGERC/upload/main . Kéo nguyên các folder `src`, `installer`, `scripts`, `tests`, `assets`, `.github` và file gốc vào trang Upload files. Nếu `.github` không lên, mở `.github/workflows/build.yml` trên GitHub, dùng Edit và thay toàn bộ bằng file build.yml mới. Chỉ commit một lần nếu có thể. File `.gitignore` không bắt buộc cho build. Không upload ZIP như một file duy nhất.
4. Kiểm tra file `src/setup_config.c`, `src/firewall.c`, `src/firewall.h`, `src/reconnect.h`, `tests/reconnect_test.c`, `tests/persistence_test.c`, `assets/master.ico`, `assets/master.rc`, `assets/agent.ico`, `assets/agent.rc`, `HUONG-DAN-V3.3.md` và workflow V3.3 có mặt. CMakeLists.txt phải có version 3.3.0. Không cần tải MSI thủ công hoặc nhập GitHub Secrets.
5. Mở https://github.com/phamhung-1508/BOOTMANAGERC/actions . Chọn Build Windows All In One x64. Khi push vào main, workflow tự chạy; hoặc chọn Run workflow > main > Run workflow.
6. Chờ job thành công (dấu xanh). Nếu đỏ, mở bước lỗi đầu tiên và sao chép log (che thông tin riêng tư). Tải Artifact `PhamHung-Link-V3.3-All-In-One-x64` trong trang của lần chạy thành công mới nhất, giải nén một lần.
7. Kết quả mong đợi: `PhamHung-Master.exe`, `PhamHung-Agent.exe`, SHA256SUMS.txt và tài liệu. Mỗi PC chỉ nhận một bộ cài EXE đúng vai trò. Chúng không phải portable EXE; sau cài có file chương trình, helper, dịch vụ, shortcut. Không cần tải thêm Tailscale MSI, VS, CMake hoặc Inno Setup thủ công trên PC sử dụng.

## 2. Nâng cấp V3.0 / V3.1 / V3.2 đang dùng

- Dùng đúng tài khoản Windows đã tạo khóa/cấu hình ở bản trước; DPAPI phụ thuộc tài khoản. Đóng Master/Agent hiện tại bình thường. Nên sao lưu gói EXE V3.2 đã build thành công để có thể quay lại nếu cần. Nếu đang truy cập qua Tailscale thì phải có đường điều khiển khác trước khi đóng (VPN riêng có thể dừng).
- Chạy bộ cài V3.3, cấp quyền quản trị khi Windows hỏi. Cài đè đúng đường dẫn `C:\Program Files\PhamHung Link`. Không gỡ Tailscale hoặc xóa Registry. Khóa gốc Master, Config Agent, cache, bản nháp và task name giữ nguyên định dạng của V3.1. Không đổi mật khẩu/đổi tài khoản Windows trong quá trình nâng cấp.
- Nếu đã dùng V3.1, tên máy cấp khóa gần nhất, khóa tương ứng và danh sách máy được khôi phục từ dữ liệu cũ. Nếu nâng cấp thẳng từ V3.0, tên cấp khóa gần nhất chưa từng được lưu: nhập lại tên đúng một lần. Không tạo khóa gốc mới.
- Shortcut `PhamHung Link - Master` (xanh lam) hoặc `PhamHung Link - Agent` (xanh lục) trên Desktop. Mở shortcut, không chạy lại bộ cài mỗi lần.

## 3. VPN và tùy chọn cài đặt

- Tailscale đang tồn tại ở đường dẫn mặc định: bỏ qua MSI, không thay đổi tài khoản, không hỏi lại Auth Key. Tailscale ở đường dẫn không chuẩn hoặc cài chưa đủ: không cài đè; setup cảnh báo, vẫn cài PhamHung Link để dùng LAN. Nếu VPN cũ vẫn kết nối, có thể sử dụng IP VPN hiện tại.
- Chưa có Tailscale: bộ cài dùng MSI x64 1.104.7 chính thức đã xác minh chữ ký khi build. Nếu lỗi, tiếp tục cài LAN và thông báo. Không tự gỡ driver/cài lại cưỡng bức. Mã 3010/1641 có thể yêu cầu restart; kiểm tra lại VPN sau restart.
- Muốn chỉ dùng LAN: bỏ tích cài Tailscale nếu chưa có.
- Auth Key là tùy chọn cho lần cài mới; không gửi KEY cho người khác, không ghi vào GitHub hoặc EXE. Để trống nếu chỉ dùng LAN hoặc đăng nhập Tailscale sau. Với Tailscale cũ chưa đăng nhập, dùng client chính thức để xác thực. Tạo/thu hồi khóa: https://login.tailscale.com/admin/settings/keys .
- Tùy chọn thứ hai: chỉ tích "Dung dich vu Tailscale khi dong PhamHung Link" trên PC dành riêng VPN cho PhamHung Link. Khi tích, bộ cài chuyển service sang Manual và lưu lựa chọn; nếu bỏ tích thì để lại/khôi phục chính sách trước đó. Không dùng tùy chọn này nếu RDP/SSH/exit node/subnet router phụ thuộc VPN. V3.0 không lưu loại khởi động trước đó, khi bỏ chế độ riêng từ V3.0 mặc định khôi phục Automatic. Service Disabled do admin sẽ không tự bật. Một vai trò trên mỗi PC.
- Tailscale chính thức: https://tailscale.com/download/windows ; tài liệu MSI: https://tailscale.com/docs/install/windows/msi .

## 4. Thiết lập máy chính và máy con

Máy chính: mở shortcut, quan sát IP LAN/VPN, nhập tên đúng chính tả của máy con, bấm Tạo khóa riêng, sao chép 64 ký tự qua kênh riêng. Chỉ cổng TCP 47321 trên mạng Private/LAN và adapter Tailscale được phép. V3.3 kiểm tra/cấu hình quy tắc riêng khi mở Master, lặp lại mỗi 15 giây nếu LAN hoặc VPN chưa cấu hình được, mỗi 60 giây nếu đã tạo được cả hai. Nếu VPN khởi động chậm, Master sẽ thử lại khi card Tailscale xuất hiện và có IPv4. Không cần chạy lại bộ cài hoặc gõ PowerShell. Các dòng Firewall OK chỉ xác nhận quy tắc cục bộ, không chứng minh đường truyền hoặc ACL Tailscale hoạt động.

**Nếu mạng LAN Public:** dưới bảng máy con có nút **Kiểm tra / sửa mạng LAN - VPN**. Bấm nút, xác nhận kiểm tra mạng; nếu có adapter Ethernet/Wi-Fi đang dùng IP nội bộ và hồ sơ Public, chương trình hỏi YES/NO riêng cho hồ sơ đó. Chỉ bấm YES nếu đó là mạng nội bộ riêng đáng tin cậy. Windows sẽ chuyển hồ sơ đó sang Private; có thể áp dụng các quy tắc Private của ứng dụng khác. Không tự động đổi toàn bộ mạng Public. Nếu Windows từ chối, dùng Settings > Network & Internet > Ethernet (hoặc Wi-Fi) > Network profile > Private khi phù hợp. Master tự thử lại Firewall. Không vô hiệu hóa Block, không tắt Firewall, không mở cổng modem. Nếu có Block trên hồ sơ đang hoạt động, kiểm tra Windows Security > Firewall & network protection > Advanced settings (với quản trị viên chịu trách nhiệm).

Máy con: chọn EXE XT/TINKER/Mir4global, nhập tên, IP LAN/VPN của Master và khóa riêng. Bấm Liên kết LAN / VPN để lưu cấu hình hoạt động. Nếu sửa các ô mà chưa bấm Liên kết, đây chỉ là bản nháp được lưu; kết nối vẫn dùng cấu hình đã áp dụng. Ngắt liên kết không tự xóa đường dẫn hoặc khóa đã nhập và sẽ lưu lựa chọn không tự kết nối. Khi đã bấm Liên kết, Agent tự dùng cấu hình đã áp dụng sau khi đăng nhập Windows, thử lại khoảng 2,5 giây sau mỗi vòng trao đổi (có thời gian chờ TCP/handshake). Nếu có cả hai IP, ưu tiên LAN, lỗi LAN thì thử VPN; khi LAN trở lại sẽ ưu tiên LAN ở vòng tiếp theo. Bấm Liên kết hoặc Ngắt liên kết đánh thức vòng lặp ngay, bỏ qua kết quả cũ. Tự chạy sau reset cần bật tích chạy cùng Windows và đăng nhập tài khoản đã cấp quyền. Không cần nhập lại IP/tên/khóa.

XT/TINKER tự động chạy elevated chỉ khi thư mục chứa ứng dụng được quản trị viên bảo vệ: cài toàn bộ ứng dụng đáng tin cậy vào `C:\Program Files\PhamHung Link\Apps\XT` và `...\Apps\TINKER`, không chỉ chép riêng EXE. Nếu quyền file không phù hợp, dùng File Explorer > Properties > Security > Advanced để kiểm tra và chuẩn hóa quyền trên cây Apps: owner Administrators hoặc SYSTEM; Users chỉ Read & execute, không Modify/Write; Administrators và SYSTEM Full control. Chỉ thay quyền trên Apps đã kiểm tra nội dung đáng tin cậy, không thay quyền thư mục Windows hay thư mục khác. Script bảo trì cũ vẫn có trong source nếu quản trị viên muốn dùng, không phải bước cài đặt hoặc kết nối. Mir4global chỉ giám sát. Lệnh UPDATE GAME chỉ đóng Mir4G số trong đúng thư mục đã chọn.

Master lưu tên cấp khóa cuối và tái tạo khóa, tên/IP máy từng kết nối. Máy chưa gửi heartbeat mới luôn hiện MẤT KẾT NỐI, không hiển thị uptime hoặc trạng thái app cũ như dữ liệu hiện tại. Agent lưu đường dẫn, IP, tên, khóa, trạng thái liên kết, chế độ auto, lựa chọn task và bản nháp. Vị trí/kích thước lưu khi đóng cửa sổ. Không lưu lệnh remote chờ qua khởi động lại. Chỉ giữ tối đa 256 máy như V3.0.

## 5. Kiểm tra lỗi

- Bộ cài tự bật logging. Khi lỗi, xem `Setup Log ... .txt` trong `%TEMP%` (hoặc chạy bộ cài từ cửa sổ cmd với `/LOG="C:\Users\...\Desktop\PhamHung-setup.log"`, chọn đường dẫn thật đã tồn tại). Nhật ký MSI: `%LOCALAPPDATA%\PhamHungLink-tailscale-msi.log` của tài khoản cài đặt; log tạo khi thực sự gọi MSI. Kiểm tra và che thông tin cá nhân/khóa trước khi chia sẻ.
- Khi lỗi cấu hình bắt buộc, trang cuối báo Installation incomplete, exit code 1; file có thể đã được chép, không coi là cài thành công. Khi chỉ VPN lỗi, trang cuối báo cảnh báo và ứng dụng LAN vẫn được cài. Không có cam kết MSI/VPN luôn thành công.
- Không cần PowerShell: mở Services bằng Windows Search hoặc `services.msc` để kiểm tra Tailscale. Mở Task Scheduler bằng Windows Search, Task Scheduler Library > PhamHungLink-Agent để kiểm tra task. Trong Master dùng nút Kiểm tra / sửa mạng LAN - VPN và đọc mã HRESULT. Agent dùng thanh trạng thái xanh lá (LAN), xanh dương (VPN), cam (đang kết nối lại) và xám (chưa liên kết), có dòng lý do lỗi. V3.3 không gọi PS1 trong setup hoặc tự cấu hình mạng. Nếu có VPN riêng chưa sẵn sàng, hiển thị thông báo trong ứng dụng, không bắt bấm OK mới bắt đầu kết nối.
- Nếu không đọc được khóa/cấu hình cũ, mở lại bằng đúng tài khoản cũ; không xóa Registry hoặc tạo seed mới vì sẽ mất liên kết. Nếu master có khóa gốc cũ, tất cả tên máy và khóa tương ứng vẫn hợp lệ.
- Chỉ triển khai sau khi build và kiểm thử trên Windows thật. Xem TESTING.md. Không phát hành rộng khi còn lỗi. UAC vẫn cần cấp phép khi cài; shortcut Master có thể yêu cầu Administrator khi mở. Agent task chạy sau đăng nhập bằng tài khoản được cấp quyền; không bypass UAC.


## 7. V3.3: sửa lỗi MSI 1603 và cấu hình task

- Log của máy thử ghi `iphlpsvc StartType: 4`, sau đó `LaunchConditions Return value 3`. Sau khi bật IP Helper và cài lại, người dùng xác nhận VPN hoạt động. V3.3 kiểm tra `Dnscache`, `iphlpsvc`, `netprofm`, `WinHttpAutoProxySvc` bằng Windows Service Control Manager trước khi cài MSI.
- Trang VPN của bộ cài có ô cho phép khôi phục bốn dịch vụ cần thiết. Ô được tích mặc định trong wizard tương tác; bỏ tích nếu chính sách máy không cho phép. Nếu dịch vụ bị Disabled, helper chuyển DNS Client/IP Helper sang Automatic, hai dịch vụ còn lại sang Manual; chỉ khởi động các dịch vụ chưa chạy. Không đổi startup type của dịch vụ đã được bật. Không thay đổi Group Policy, không tắt Firewall hoặc sửa driver. Nếu bị từ chối, tiếp tục cài LAN và ghi chính xác dịch vụ/mã lỗi. Cài silent không tự khôi phục dịch vụ.
- MSI được chạy sau preflight thành công; 1618 (Windows Installer bận) thử lại một lần. Không thử lại mù lỗi 1603; nếu lỗi khác, đọc log. Bản Tailscale hiện có ở đường dẫn chuẩn vẫn được tái sử dụng; không logout hoặc xóa dữ liệu VPN. Bản không chuẩn/cài dở vẫn được giữ nguyên và cảnh báo. Kiểm tra IP cục bộ sau cài không thay thế kiểm thử kết nối TCP/HMAC.
- Task Scheduler đăng ký bằng helper C qua API COM native với SID tài khoản đang cài. Không dùng WScript.Network hoặc PowerShell. Giữ tên task `PhamHungLink-Agent`, trạng thái Enabled của task có sẵn, chạy interactive khi đăng nhập và restart-on-failure. Nếu không đăng ký/kiểm tra được, setup báo chưa hoàn tất và mã HRESULT; nếu chỉ không mở ngay được, dùng shortcut Desktop và kiểm tra sau đăng nhập. Lỗi `Configuration FAILED` cũ chưa có HRESULT nên chưa thể khẳng định nguyên nhân gốc đã hết.
- Log setup: Win+R > `%TEMP%` > `Setup Log ... .txt` mới nhất; có kết quả helper, mã lỗi Windows/HRESULT. MSI log: `%LOCALAPPDATA%\PhamHungLink-tailscale-msi.log`, hoặc `PhamHungLink-tailscale-msi-retry.log`. Không gửi key/ảnh hiện khóa công khai.
- Không đổi phần giao thức, kết nối lại, firewall và quản lý VPN V3.2; nếu Ethernet Public, dùng nút Kiểm tra / sửa mạng LAN - VPN, chỉ xác nhận Private cho mạng nội bộ tin cậy. Không tắt các quy tắc Block.

## 8. Xoá máy đã mất kết nối

Master: chuột phải đúng máy báo MẤT KẾT NỐI > Xoá máy đã mất kết nối > Yes. Chỉ xóa một máy được chọn và lưu cache ngay; nếu máy vừa online, hủy xóa. Máy chưa gửi heartbeat sau khoảng 12 giây được xem là offline. Lệnh chờ cục bộ của bản ghi bị xóa. Không xóa cài đặt Agent, không thu hồi khóa, không xóa thiết bị Tailscale; nếu máy kết nối lại hợp lệ, nó tự xuất hiện.

## 9. Các file mới và kiểm thử

`src/setup_services.c`, `src/setup_services.h`, `src/setup_task.c`, `src/setup_task.h`, `src/device_status.h`, `tests/device_status_test.c`. CMake và workflow đã cập nhật. Trên Linux đã chạy 2 test thuần C: reconnect-test và device-status-test; chưa build MSVC/Inno hoặc chạy setup trên Windows. Test hồi quy Windows theo TESTING.md trước khi triển khai.


---

## Tài liệu gốc: HUONG-DAN-V3.4.md

# HƯỚNG DẪN PHAMHUNG LINK V3.4

## 1. Cập nhật GitHub BOOTMANAGERC

1. Giải nén ZIP. Mở thư mục `PhamHung-Link-V3.4`, không tải cả thư mục ngoài lên dưới dạng một thư mục lồng.
2. Để dễ giữ đúng cấu trúc, dùng GitHub Desktop (https://desktop.github.com/), đăng nhập và Clone repo `phamhung-1508/BOOTMANAGERC`. Trong GitHub Desktop chọn Repository > Show in Explorer. Sao chép toàn bộ nội dung gói V3.4 vào repo, chọn Replace khi trùng. Không xóa thư mục `.git`. Có thể xóa tài liệu `HUONG-DAN-V3.md`, `HUONG-DAN-V3.1.md` và `HUONG-DAN-V3.2.md` cũ; không xóa các thư mục mã nguồn. Commit to main và Push origin.
3. Nếu dùng trình duyệt: https://github.com/phamhung-1508/BOOTMANAGERC/upload/main . Kéo nguyên các folder `src`, `installer`, `scripts`, `tests`, `assets`, `.github` và file gốc vào trang Upload files. Nếu `.github` không lên, mở `.github/workflows/build.yml` trên GitHub, dùng Edit và thay toàn bộ bằng file build.yml mới. Chỉ commit một lần nếu có thể. File `.gitignore` không bắt buộc cho build. Không upload ZIP như một file duy nhất.
4. Kiểm tra file `src/setup_config.c`, `src/firewall.c`, `src/firewall.h`, `src/reconnect.h`, `tests/reconnect_test.c`, `tests/persistence_test.c`, `assets/master.ico`, `assets/master.rc`, `assets/agent.ico`, `assets/agent.rc`, `HUONG-DAN-V3.4.md` và workflow V3.4 có mặt. CMakeLists.txt phải có version 3.4.0. Không cần tải MSI thủ công hoặc nhập GitHub Secrets.
5. Mở https://github.com/phamhung-1508/BOOTMANAGERC/actions . Chọn Build Windows All In One x64. Khi push vào main, workflow tự chạy; hoặc chọn Run workflow > main > Run workflow.
6. Chờ job thành công (dấu xanh). Nếu đỏ, mở bước lỗi đầu tiên và sao chép log (che thông tin riêng tư). Tải Artifact `PhamHung-Link-V3.4-All-In-One-x64` trong trang của lần chạy thành công mới nhất, giải nén một lần.
7. Kết quả mong đợi: `PhamHung-Master.exe`, `PhamHung-Agent.exe`, SHA256SUMS.txt và tài liệu. Mỗi PC chỉ nhận một bộ cài EXE đúng vai trò. Chúng không phải portable EXE; sau cài có file chương trình, helper, dịch vụ, shortcut. Không cần tải thêm Tailscale MSI, VS, CMake hoặc Inno Setup thủ công trên PC sử dụng.

## 2. Nâng cấp từ V3.3 (hoặc các phiên bản cũ)

- Dùng đúng tài khoản Windows đã tạo khóa/cấu hình ở bản trước; DPAPI phụ thuộc tài khoản. Đóng Master/Agent hiện tại bình thường. Nên sao lưu gói EXE V3.3 đã build thành công để có thể quay lại nếu cần. Nếu đang truy cập qua Tailscale thì phải có đường điều khiển khác trước khi đóng (VPN riêng có thể dừng).
- Chạy bộ cài V3.4, cấp quyền quản trị khi Windows hỏi. Cài đè đúng đường dẫn `C:\Program Files\PhamHung Link`. Không gỡ Tailscale hoặc xóa Registry. Khóa gốc Master, Config Agent, cache, bản nháp và task name giữ nguyên định dạng của V3.1. Không đổi mật khẩu/đổi tài khoản Windows trong quá trình nâng cấp.
- Nếu đã dùng V3.1, tên máy cấp khóa gần nhất, khóa tương ứng và danh sách máy được khôi phục từ dữ liệu cũ. Nếu nâng cấp thẳng từ V3.0, tên cấp khóa gần nhất chưa từng được lưu: nhập lại tên đúng một lần. Không tạo khóa gốc mới.
- Shortcut `PhamHung Link - Master` (xanh lam) hoặc `PhamHung Link - Agent` (xanh lục) trên Desktop. Mở shortcut, không chạy lại bộ cài mỗi lần.

## 3. VPN và tùy chọn cài đặt

- Tailscale đang tồn tại ở đường dẫn mặc định: bỏ qua MSI, không thay đổi tài khoản, không hỏi lại Auth Key. Tailscale ở đường dẫn không chuẩn hoặc cài chưa đủ: không cài đè; setup cảnh báo, vẫn cài PhamHung Link để dùng LAN. Nếu VPN cũ vẫn kết nối, có thể sử dụng IP VPN hiện tại.
- Chưa có Tailscale: bộ cài dùng MSI x64 1.104.7 chính thức đã xác minh chữ ký khi build. Nếu lỗi, tiếp tục cài LAN và thông báo. Không tự gỡ driver/cài lại cưỡng bức. Mã 3010/1641 có thể yêu cầu restart; kiểm tra lại VPN sau restart.
- Muốn chỉ dùng LAN: bỏ tích cài Tailscale nếu chưa có.
- Auth Key là tùy chọn cho lần cài mới; không gửi KEY cho người khác, không ghi vào GitHub hoặc EXE. Để trống nếu chỉ dùng LAN hoặc đăng nhập Tailscale sau. Với Tailscale cũ chưa đăng nhập, dùng client chính thức để xác thực. Tạo/thu hồi khóa: https://login.tailscale.com/admin/settings/keys .
- Tùy chọn thứ hai: chỉ tích "Dung dich vu Tailscale khi dong PhamHung Link" trên PC dành riêng VPN cho PhamHung Link. Khi tích, bộ cài chuyển service sang Manual và lưu lựa chọn; nếu bỏ tích thì để lại/khôi phục chính sách trước đó. Không dùng tùy chọn này nếu RDP/SSH/exit node/subnet router phụ thuộc VPN. V3.0 không lưu loại khởi động trước đó, khi bỏ chế độ riêng từ V3.0 mặc định khôi phục Automatic. Service Disabled do admin sẽ không tự bật. Một vai trò trên mỗi PC.
- Tailscale chính thức: https://tailscale.com/download/windows ; tài liệu MSI: https://tailscale.com/docs/install/windows/msi .

## 4. Thiết lập máy chính và máy con

Máy chính: mở shortcut, quan sát IP LAN/VPN, nhập tên đúng chính tả của máy con, bấm Tạo khóa riêng, sao chép 64 ký tự qua kênh riêng. Chỉ cổng TCP 47321 trên mạng Private/LAN và adapter Tailscale được phép. V3.4 kiểm tra/cấu hình quy tắc riêng khi mở Master, lặp lại mỗi 15 giây nếu LAN hoặc VPN chưa cấu hình được, mỗi 60 giây nếu đã tạo được cả hai. Nếu VPN khởi động chậm, Master sẽ thử lại khi card Tailscale xuất hiện và có IPv4. Không cần chạy lại bộ cài hoặc gõ PowerShell. Các dòng Firewall OK chỉ xác nhận quy tắc cục bộ, không chứng minh đường truyền hoặc ACL Tailscale hoạt động.

**Nếu mạng LAN Public:** dưới bảng máy con có nút **Kiểm tra / sửa mạng LAN - VPN**. Bấm nút, xác nhận kiểm tra mạng; nếu có adapter Ethernet/Wi-Fi đang dùng IP nội bộ và hồ sơ Public, chương trình hỏi YES/NO riêng cho hồ sơ đó. Chỉ bấm YES nếu đó là mạng nội bộ riêng đáng tin cậy. Windows sẽ chuyển hồ sơ đó sang Private; có thể áp dụng các quy tắc Private của ứng dụng khác. Không tự động đổi toàn bộ mạng Public. Nếu Windows từ chối, dùng Settings > Network & Internet > Ethernet (hoặc Wi-Fi) > Network profile > Private khi phù hợp. Master tự thử lại Firewall. Không vô hiệu hóa Block, không tắt Firewall, không mở cổng modem. Nếu có Block trên hồ sơ đang hoạt động, kiểm tra Windows Security > Firewall & network protection > Advanced settings (với quản trị viên chịu trách nhiệm).

Máy con: chọn EXE XT/TINKER/Mir4global, nhập tên, IP LAN/VPN của Master và khóa riêng. Bấm Liên kết LAN / VPN để lưu cấu hình hoạt động. Nếu sửa các ô mà chưa bấm Liên kết, đây chỉ là bản nháp được lưu; kết nối vẫn dùng cấu hình đã áp dụng. Ngắt liên kết không tự xóa đường dẫn hoặc khóa đã nhập và sẽ lưu lựa chọn không tự kết nối. Khi đã bấm Liên kết, Agent tự dùng cấu hình đã áp dụng sau khi đăng nhập Windows, thử lại khoảng 2,5 giây sau mỗi vòng trao đổi (có thời gian chờ TCP/handshake). Nếu có cả hai IP, ưu tiên LAN, lỗi LAN thì thử VPN; khi LAN trở lại sẽ ưu tiên LAN ở vòng tiếp theo. Bấm Liên kết hoặc Ngắt liên kết đánh thức vòng lặp ngay, bỏ qua kết quả cũ. Tự chạy sau reset cần bật tích chạy cùng Windows và đăng nhập tài khoản đã cấp quyền. Không cần nhập lại IP/tên/khóa.

XT/TINKER tự động chạy elevated chỉ khi thư mục chứa ứng dụng được quản trị viên bảo vệ: cài toàn bộ ứng dụng đáng tin cậy vào `C:\Program Files\PhamHung Link\Apps\XT` và `...\Apps\TINKER`, không chỉ chép riêng EXE. Nếu quyền file không phù hợp, dùng File Explorer > Properties > Security > Advanced để kiểm tra và chuẩn hóa quyền trên cây Apps: owner Administrators hoặc SYSTEM; Users chỉ Read & execute, không Modify/Write; Administrators và SYSTEM Full control. Chỉ thay quyền trên Apps đã kiểm tra nội dung đáng tin cậy, không thay quyền thư mục Windows hay thư mục khác. Script bảo trì cũ vẫn có trong source nếu quản trị viên muốn dùng, không phải bước cài đặt hoặc kết nối. Mir4global chỉ giám sát. Lệnh UPDATE GAME chỉ đóng Mir4G số trong đúng thư mục đã chọn.

Master lưu tên cấp khóa cuối và tái tạo khóa, tên/IP máy từng kết nối. Máy chưa gửi heartbeat mới luôn hiện MẤT KẾT NỐI, không hiển thị uptime hoặc trạng thái app cũ như dữ liệu hiện tại. Agent lưu đường dẫn, IP, tên, khóa, trạng thái liên kết, chế độ auto, lựa chọn task và bản nháp. Vị trí/kích thước lưu khi đóng cửa sổ. Không lưu lệnh remote chờ qua khởi động lại. Chỉ giữ tối đa 256 máy như V3.0.

## 5. Kiểm tra lỗi

- Bộ cài tự bật logging. Khi lỗi, xem `Setup Log ... .txt` trong `%TEMP%` (hoặc chạy bộ cài từ cửa sổ cmd với `/LOG="C:\Users\...\Desktop\PhamHung-setup.log"`, chọn đường dẫn thật đã tồn tại). Nhật ký MSI: `%LOCALAPPDATA%\PhamHungLink-tailscale-msi.log` của tài khoản cài đặt; log tạo khi thực sự gọi MSI. Kiểm tra và che thông tin cá nhân/khóa trước khi chia sẻ.
- Khi lỗi cấu hình bắt buộc, trang cuối báo Installation incomplete, exit code 1; file có thể đã được chép, không coi là cài thành công. Khi chỉ VPN lỗi, trang cuối báo cảnh báo và ứng dụng LAN vẫn được cài. Không có cam kết MSI/VPN luôn thành công.
- Không cần PowerShell: mở Services bằng Windows Search hoặc `services.msc` để kiểm tra Tailscale. Mở Task Scheduler bằng Windows Search, Task Scheduler Library > PhamHungLink-Agent để kiểm tra task. Trong Master dùng nút Kiểm tra / sửa mạng LAN - VPN và đọc mã HRESULT. Agent dùng thanh trạng thái xanh lá (LAN), xanh dương (VPN), cam (đang kết nối lại) và xám (chưa liên kết), có dòng lý do lỗi. V3.4 không gọi PS1 trong setup hoặc tự cấu hình mạng. Nếu có VPN riêng chưa sẵn sàng, hiển thị thông báo trong ứng dụng, không bắt bấm OK mới bắt đầu kết nối.
- Nếu không đọc được khóa/cấu hình cũ, mở lại bằng đúng tài khoản cũ; không xóa Registry hoặc tạo seed mới vì sẽ mất liên kết. Nếu master có khóa gốc cũ, tất cả tên máy và khóa tương ứng vẫn hợp lệ.
- Chỉ triển khai sau khi build và kiểm thử trên Windows thật. Xem TESTING.md. Không phát hành rộng khi còn lỗi. UAC vẫn cần cấp phép khi cài; shortcut Master có thể yêu cầu Administrator khi mở. Agent task chạy sau đăng nhập bằng tài khoản được cấp quyền; không bypass UAC.


## 7. Các bản sửa MSI 1603 và cấu hình task kế thừa từ V3.3

- Log của máy thử ghi `iphlpsvc StartType: 4`, sau đó `LaunchConditions Return value 3`. Sau khi bật IP Helper và cài lại, người dùng xác nhận VPN hoạt động. V3.4 kiểm tra `Dnscache`, `iphlpsvc`, `netprofm`, `WinHttpAutoProxySvc` bằng Windows Service Control Manager trước khi cài MSI.
- Trang VPN của bộ cài có ô cho phép khôi phục bốn dịch vụ cần thiết. Ô được tích mặc định trong wizard tương tác; bỏ tích nếu chính sách máy không cho phép. Nếu dịch vụ bị Disabled, helper chuyển DNS Client/IP Helper sang Automatic, hai dịch vụ còn lại sang Manual; chỉ khởi động các dịch vụ chưa chạy. Không đổi startup type của dịch vụ đã được bật. Không thay đổi Group Policy, không tắt Firewall hoặc sửa driver. Nếu bị từ chối, tiếp tục cài LAN và ghi chính xác dịch vụ/mã lỗi. Cài silent không tự khôi phục dịch vụ.
- MSI được chạy sau preflight thành công; 1618 (Windows Installer bận) thử lại một lần. Không thử lại mù lỗi 1603; nếu lỗi khác, đọc log. Bản Tailscale hiện có ở đường dẫn chuẩn vẫn được tái sử dụng; không logout hoặc xóa dữ liệu VPN. Bản không chuẩn/cài dở vẫn được giữ nguyên và cảnh báo. Kiểm tra IP cục bộ sau cài không thay thế kiểm thử kết nối TCP/HMAC.
- Task Scheduler đăng ký bằng helper C qua API COM native với SID tài khoản đang cài. Không dùng WScript.Network hoặc PowerShell. Giữ tên task `PhamHungLink-Agent`, trạng thái Enabled của task có sẵn, chạy interactive khi đăng nhập và restart-on-failure. Nếu không đăng ký/kiểm tra được, setup báo chưa hoàn tất và mã HRESULT; nếu chỉ không mở ngay được, dùng shortcut Desktop và kiểm tra sau đăng nhập. Lỗi `Configuration FAILED` cũ chưa có HRESULT nên chưa thể khẳng định nguyên nhân gốc đã hết.
- Log setup: Win+R > `%TEMP%` > `Setup Log ... .txt` mới nhất; có kết quả helper, mã lỗi Windows/HRESULT. MSI log: `%LOCALAPPDATA%\PhamHungLink-tailscale-msi.log`, hoặc `PhamHungLink-tailscale-msi-retry.log`. Không gửi key/ảnh hiện khóa công khai.
- Không đổi phần giao thức, kết nối lại, firewall và quản lý VPN V3.2; nếu Ethernet Public, dùng nút Kiểm tra / sửa mạng LAN - VPN, chỉ xác nhận Private cho mạng nội bộ tin cậy. Không tắt các quy tắc Block.

## 8. Xoá máy đã mất kết nối

Master: chuột phải đúng máy báo MẤT KẾT NỐI > Xoá máy đã mất kết nối > Yes. Chọn một hoặc nhiều máy. Chỉ xóa các bản ghi offline trong nhóm và lưu cache ngay; nếu một máy vừa online, bỏ qua máy đó. Máy chưa gửi heartbeat sau khoảng 12 giây được xem là offline. Lệnh chờ cục bộ của bản ghi bị xóa. Không xóa cài đặt Agent, không thu hồi khóa, không xóa thiết bị Tailscale; nếu máy kết nối lại hợp lệ, nó tự xuất hiện.

## 9. Các file kế thừa V3.3 và kiểm thử

`src/setup_services.c`, `src/setup_services.h`, `src/setup_task.c`, `src/setup_task.h`, `src/device_status.h`, `tests/device_status_test.c`. CMake và workflow đã cập nhật. Trên Linux đã chạy 3 test thuần C: reconnect-test, device-status-test và master-selection-test; chưa build MSVC/Inno hoặc chạy setup V3.4 trên Windows. Test hồi quy Windows theo TESTING.md trước khi triển khai.

## 10. V3.4 – Chọn nhiều máy và cột STT

- Click: chọn một máy. Ctrl+click: thêm hoặc bỏ chọn từng máy. Shift+click: chọn dãy liên tiếp. Giữ chuột trái và kéo dọc qua các hàng để quét chọn; Ctrl+kéo để thêm dãy vào nhóm hiện có. Có thể kéo qua mép trên/dưới để cuộn danh sách. Ctrl+A khi bảng có focus: chọn tất cả.
- Chuột phải vào một máy đang chọn sẽ giữ nguyên nhóm; chuột phải vào máy chưa chọn sẽ chuyển sang chỉ chọn máy đó. Menu và thanh trạng thái ghi số máy đang chọn.
- Mọi lệnh điều khiển cũ áp dụng cho các máy đủ điều kiện trong nhóm. Khi chọn nhiều máy, xác nhận số lượng/tên trước khi gửi. Lệnh đóng, update, reset, shutdown luôn cần xác nhận. Máy offline hoặc đang có lệnh chờ được bỏ qua; không gửi bù khi online sau này. Hộp thoại kết quả ghi số máy đã xếp lệnh, không có nghĩa là máy đã thực hiện thành công. Xem cột Kết quả lệnh để kiểm tra ACK.
- Xóa máy mất kết nối: áp dụng cho các máy offline được chọn, bỏ qua máy online; kiểm tra lại danh tính và heartbeat sau xác nhận. Lưu danh sách ngay; máy có thể xuất hiện lại khi kết nối hợp lệ.
- STT bắt đầu từ 1, liên tục theo thứ tự dòng hiện tại, cập nhật khi thêm/xóa. Không phải mã danh tính máy. Vùng chọn, dòng focus và mốc Shift được giữ theo tên + device ID khi refresh; bảng tạm không đổi trong lúc quét hoặc mở menu, mạng vẫn hoạt động.
- V3.4 chỉ thay UI và cách xếp lệnh trên Master; Agent chỉ đổi chữ phiên bản. Có thể chỉ cài Master V3.4, giữ Agent V3.3. Bộ cài Master/Agent vẫn được build đầy đủ, không đổi key, cấu hình, port, giao thức hay dịch vụ. Không cần PowerShell trên máy sử dụng.
- Các file mới: src/master_selection.h, tests/master_selection_test.c; test CTest được thêm vào workflow hiện có. Kiểm thử UI Win32 và nhóm máy thật theo TESTING.md; chưa xác nhận bằng Windows trong môi trường này.


---

## Tài liệu gốc: HUONG-DAN-V3.5.md

# PHAMHUNG LINK V3.5 – ALL IN ONE

## Nâng cấp từ V3.4

- Giữ lại bộ cài V3.4 đã thử nghiệm để quay lại nếu cần. Đóng Agent/Master trước khi cài đè, dùng cùng tài khoản Windows. Không gỡ Tailscale, không xóa Registry, không nhập lại IP/khóa nếu cấu hình cũ còn đọc được.
- Có thể nâng cấp Agent V3.5 trước trên một máy con; Master V3.4 vẫn tương thích giao thức. Master V3.5 chỉ đổi nhãn phiên bản và cách hiển thị ONLINE dựa vào PID thay vì số cửa sổ; STT, chọn nhóm, menu và mã lệnh cũ giữ nguyên.
- Không cần CMD hoặc PowerShell trên máy sử dụng để chọn EXE. Bộ cài vẫn cần quyền quản trị hợp lệ. PowerShell trong GitHub Actions chỉ chạy trên runner build.

## Chọn EXE và quyền bảo mật

1. Đặt **toàn bộ ứng dụng đáng tin cậy** vào một thư mục con bất kỳ trong `C:\Program Files\PhamHung Link\Apps`. Không cần đặt tên XT, TINKER hay Mir4global. Có thể dùng thư mục lồng nhau, dấu cách và tên tiếng Việt, ví dụ `Apps\XT-0.3.84\Xt.exe`, `Apps\Công cụ\Bản mới\Tinker.exe`.
2. Đóng ứng dụng cần liên kết, chọn EXE trong Agent. Agent kiểm tra thư mục cài, Apps, đường dẫn thực tế và toàn bộ thư mục gói (thư mục cấp một ngay dưới Apps), gồm EXE, DLL và các file phụ trợ.
3. Nếu quyền chưa đạt, hộp thoại hiển thị chính xác thư mục sẽ được bảo vệ. Chỉ bấm Yes nếu tin cậy **toàn bộ** nội dung. Windows API thiết lập owner Administrators, Administrators/SYSTEM full control, Users đọc/chạy. Các ACL tùy chỉnh có thể bị thay thế; không xóa dữ liệu. Chỉ sửa phạm vi thư mục gói đã xác nhận; không sửa cả Apps hoặc thư mục bên ngoài. Nếu từ chối hoặc thất bại, giữ nguyên đường dẫn cũ. Có thể có sửa quyền một phần nếu Windows trả lỗi giữa chừng.
4. Agent kiểm tra lại và lưu đường dẫn nếu thành công. Nếu ứng dụng đã được bảo vệ đúng, không cần hộp thoại sửa quyền. Sau cập nhật ứng dụng, nếu xuất hiện file/quyền chưa đạt, chọn EXE lại và xác nhận bảo vệ phiên bản mới.
5. Không cho tự mở elevated từ Downloads/Desktop, junction, symlink, hard link, đường dẫn không chuẩn hoặc thư mục chưa được bảo vệ. Nếu EXE nằm trực tiếp trong Apps, chỉ chấp nhận khi toàn bộ Apps đã được bảo vệ; không tự sửa cả Apps. Nên dùng thư mục con riêng cho từng gói. Giới hạn duyệt cây 32 cấp/100.000 mục; các giới hạn đường dẫn Windows vẫn áp dụng. Không cố vượt qua lỗi truy cập hay chính sách Windows. Ứng dụng yêu cầu người dùng thường ghi vào thư mục chương trình cần bố trí dữ liệu theo hướng dẫn nhà cung cấp.

## Tự mở đúng một phiên cho mỗi liên kết

- XT, TINKER, Mir4global: mỗi ô EXE có chế độ Dừng tự động/Tiếp tục tự động riêng. XT và TINKER giữ trạng thái cũ. Mir4 có thiết lập mới `AutoGame35` lưu riêng, mặc định bật khi chưa có thiết lập; chỉ tự mở nếu đường dẫn nằm trong Apps và đạt kiểm tra an toàn. Mir4 cũ ngoài Apps vẫn lưu đường dẫn và giám sát, không tự mở elevated. Chọn lại EXE trong Apps để dùng tự mở.
- Agent ưu tiên phát hiện tiến trình thật (PID/đường dẫn thực), không dựa vào số cửa sổ. Nếu đang chạy ở chế độ ẩn, đang khởi động hoặc có nhiều cửa sổ thì không mở thêm. Nếu đã có nhiều tiến trình từ trước, Agent không tạo thêm và không tự tắt chúng.
- Giữ handle tiến trình do Agent tạo. Khi Windows cho phép, gắn vào Job Object không có giới hạn tài nguyên/kill-on-close để theo dõi các tiến trình con; đặt tên theo device/slot để có thể tìm lại job còn tồn tại khi Agent mở lại. Nếu không gắn được job, vẫn theo dõi tiến trình EXE chính. Các tiến trình được tạo bởi launcher thông qua dịch vụ khác hoặc thoát job có thể không được nhận diện; cần thử với XT/TINKER/Mir4 thực tế. Không bảo đảm ngăn phần mềm khác hoặc người dùng tự mở bản sao, và không tự ép ứng dụng bên thứ ba thành single-instance.
- Trước CreateProcess, kiểm tra lại tiến trình trên tất cả session, ưu tiên an toàn khi không đọc được danh tính; không mở nếu kết quả không chắc chắn. Mutex toàn máy tuần tự hóa thao tác mở từ các Agent V3.5. Vòng quét 2 giây, giữ khoảng nghỉ tối thiểu 15 giây giữa các lần thử mở. Khi ứng dụng thực sự thoát và tự động bật thì mở lại. Nếu job còn helper chạy, Agent chờ helper thoát để tránh tạo trùng.
- Dừng tự động không tắt tiến trình hiện có. Lệnh Master Dừng/Bắt đầu cả hai vẫn chỉ áp dụng XT và TINKER như V3.4. Lệnh Dừng chờ UPDATE GAME tắt tự động cả XT, TINKER, Mir4 trước khi đóng game; Mir4 tiếp tục tự động bằng nút trên Agent. Lệnh đóng XT+TINKER không tự đóng Mir4. Không thay mã lệnh hay cấu trúc dữ liệu mạng.
- Master V3.5 dùng PID để xác định ONLINE, số trong ngoặc vẫn là số cửa sổ. Trạng thái có thể tạm thời chưa phản ánh helper có tên khác; cơ chế chống mở trùng vẫn kiểm tra job/handle độc lập.

## Build GitHub

1. Giải nén gói, upload toàn bộ thư mục bên trong vào repo BOOTMANAGERC, gồm `.github/workflows/build.yml` (thư mục ẩn). Có thể tạo nhánh V3.5 riêng để giữ nhánh V3.4 ổn định trong lúc thử.
2. Actions → `Build Windows All In One x64` → Run workflow. Workflow dùng MSVC C17, CTest, tải MSI Tailscale chính thức đã pin như V3.4, kiểm tra chữ ký, Inno Setup tạo bộ cài.
3. Tải artifact `PhamHung-Link-V3.5-All-In-One-x64`, gồm `PhamHung-Master.exe`, `PhamHung-Agent.exe` và SHA256SUMS. Không cần nhúng Auth Key vào source/EXE.
4. Kiểm tra một máy con, trước khi triển khai hàng loạt. Xem TESTING.md, đặc biệt các bước V3.5.

## Giới hạn kiểm thử

Bốn kiểm thử logic C độc lập đã chạy trong môi trường Linux; Win32 API, MSVC, Inno Setup và ứng dụng XT/TINKER/Mir4 thực tế chưa được chạy ở đây. Không coi V3.5 là bản đã xác nhận ổn định cho toàn hệ thống trước khi hoàn tất build/test Windows. Các hướng dẫn V3.2–V3.4 đi kèm là tài liệu lịch sử, mục V3.5 này ưu tiên khi có khác biệt về EXE, trạng thái ONLINE và Mir4.


---

## Tài liệu gốc: HUONG-DAN-V3.6.md

# PhamHung Link V3.6 – Hướng dẫn nâng cấp

## Nâng cấp từ V3.5 Hotfix 2
- Giữ bản EXE/ZIP V3.5 Hotfix 2 dự phòng. Đóng Agent và Master cũ trước khi cài đè. Không gỡ Tailscale, không xóa Registry, không đổi khóa. Dùng cùng tài khoản Windows.
- Upload toàn bộ nội dung gói V3.6 (kể cả `.github/workflows/build.yml`) vào repository của bạn. Chạy workflow **Build Windows All In One x64**. Chỉ triển khai khi compile, CTest và đóng gói đều thành công. Artifact `PhamHung-Link-V3.6-All-In-One-x64` chứa `PhamHung-Master.exe` và `PhamHung-Agent.exe`.
- Cài thử cả Master và Agent trên một cặp máy trước khi triển khai hàng loạt. Không cần chạy CMD hay PowerShell trên máy người dùng. Các script bảo trì cũ vẫn được giữ nguyên, không bắt buộc dùng.
- Giao thức/mã lệnh không đổi: Agent cũ vẫn liên kết với Master mới, nhưng muốn có sửa nhận diện và điều khiển phải cập nhật Agent. Master mới bỏ dòng UPDATE trùng chức năng. Agent mới vẫn xử lý mã UPDATE cũ.

## Nhận diện ứng dụng – lần đầu sau khi nâng cấp
1. Giữ EXE khởi động cũ (hoặc chọn EXE trong Apps như trước). Nếu ứng dụng đã chạy, Agent quét đường dẫn thật và PID. Nếu trùng chính xác EXE hoặc có bằng chứng job + thư mục ứng dụng riêng và cửa sổ ổn định ít nhất 6 giây, Agent có thể tự lưu hồ sơ.
2. Với launcher như TINKER, nên mở **một phiên** đúng ứng dụng, rồi bấm **Nhận diện** ngay trên dòng liên kết tương ứng. Chọn cửa sổ thực tế trong menu; đối chiếu đầy đủ đường dẫn EXE trong hộp thoại xác nhận. Ví dụ, Xddg.Desktop / Xiaodingdang nếu đó là tiến trình thật của TINKER. XT cũng làm tương tự nếu cần. Không chọn tiến trình phụ trình duyệt WebView2 hoặc chương trình không liên quan.
3. Nếu ứng dụng chạy ngầm hoặc không có trong menu, dùng **Chọn đường dẫn EXE thật đang chạy**. Có thể tìm đường dẫn bằng Task Manager > Details > Open file location. Agent kiểm tra đường dẫn đó thực sự đang chạy trong cùng phiên/tài khoản.
4. Hồ sơ chỉ lưu đường dẫn nhận diện (DPAPI, ba giá trị AppIdentity36-*), không lưu PID cố định. Hồ sơ không được dùng làm đường dẫn chạy quyền Administrator. EXE khởi động vẫn phải nằm trong Apps và đạt các điều kiện bảo mật V3.5.
5. Nếu ứng dụng chưa chạy và bạn chắc chắn không còn phiên nào, chọn **Xác nhận ứng dụng đã đóng – cho phép mở thử một lần** trong menu Nhận diện. Bật tự động. Agent đợi tối thiểu 15 giây rồi thử một lần khi đủ hai lần quét vắng tiến trình; nếu không nhận diện được tiến trình thật ổn định sẽ chờ người dùng xác nhận, không mở liên tục. Điều này cũng áp dụng với cấu hình cũ chưa có hồ sơ. Sau khi hồ sơ đã được học/xác nhận, các lần mở lại bình thường không cần thao tác. Nếu ứng dụng đổi EXE hoặc launcher đặc biệt, nhận diện lại.
6. Nếu còn các bản sao mở từ phiên bản cũ, dừng tự động trước và đóng các bản sao bằng menu hoặc Task Manager. V3.6 không tự ý tắt bản sao khi vừa mở Agent.

## Menu Master
- Đóng XT + TINKER + Mir4G và dừng tự động: lưu trạng thái tắt tự động cả 3 trước khi đóng, gửi WM_CLOSE, chờ và buộc dừng tiến trình xác minh được nếu không phản hồi. PID và thời gian tạo được kiểm tra lại, chỉ điều khiển tiến trình của cùng tài khoản/phiên Windows. Đối với cửa sổ Mir4G[n] chỉ nhận diện bằng tiêu đề, chỉ gửi WM_CLOSE tới cửa sổ tương ứng, không buộc dừng cả tiến trình chỉ vì tiêu đề. Một số tab của phần mềm bên thứ ba không phải HWND riêng nên không thể đóng từng tab bằng cơ chế này; hãy liên kết và nhận diện EXE game thực tế nếu phù hợp. Kiểm tra tác vụ đang lưu trước khi đóng.
- Giải phóng RAM: EmptyWorkingSet trên tiến trình xác minh được; ghi số thành công/bỏ qua và mức giảm working set tức thời trên Agent. Không đụng tiến trình hệ thống, không dọn cache toàn máy, không cam kết giảm RAM vĩnh viễn. Tiến trình chỉ nhận diện bằng tiêu đề và chưa xác minh ảnh thực thi được bỏ qua, trừ tên EXE game khớp mẫu Mir4G và cửa sổ phù hợp.
- Bỏ dòng Dừng chờ UPDATE GAME trên Master. Mã lệnh cũ vẫn được hỗ trợ để không thay đổi giao thức.
- Nếu Master báo lỗi khi đóng, kiểm tra thông báo Agent và Task Manager: có thể còn tiến trình chưa nhận diện, cửa sổ từ chối đóng hoặc quyền truy cập bị hạn chế. Không báo thành công nếu chưa xác minh đóng hết.

## Giới hạn và kiểm thử
V3.6 có một hồ sơ EXE chính cho mỗi liên kết; theo dõi bổ sung các ứng dụng được job quản lý và đã xác minh trong thư mục gói. Không có phương pháp bảo đảm tự nhận diện mọi launcher, tiến trình dịch vụ hoặc ứng dụng tự sinh nhiều tiến trình. Nếu nhận diện mơ hồ hoặc còn job hoạt động, ưu tiên không mở trùng. Xem TESTING.md. Bản source chưa biên dịch MSVC/Inno Setup hay thử XT/TINKER thật trong môi trường này.


---

## Tài liệu gốc: HUONG-DAN-V3.7.md

# PHAMHUNG LINK V3.7 — ALL IN ONE

Bản nâng cấp từ V3.6 Hotfix 1 đã được người dùng kiểm thử. Hai nội dung chính: buộc kết thúc tiến trình Mir4 đã xác minh khi đóng toàn bộ, và giao diện Master có màu nền trạng thái.

## BUILD và cài đặt

1. Giải nén ZIP GitHub Ready. Upload **nội dung** ở cấp gốc: `CMakeLists.txt`, `src`, `tests`, `installer`, `scripts`, `assets`, `.github/workflows/build.yml` và tài liệu. Không tạo thêm thư mục bao ngoài trên repo. Giữ bản V3.6 Hotfix 1 và commit cũ để quay lại khi cần.
2. Commit trên nhánh chính (main/master), chạy workflow **Build Windows All In One x64**. CTest chạy trước khi đóng gói. Không bỏ kiểm tra chữ ký số MSI Tailscale.
3. Tải Artifact `PhamHung-Link-V3.7-All-In-One-x64`, gồm hai bộ cài `PhamHung-Master.exe` và `PhamHung-Agent.exe`. Đóng phần mềm cũ; cài đè bằng cùng tài khoản Windows. Cần nâng cấp cả hai phía để có giao diện mới và lệnh kill game mới. Không gỡ Tailscale, không xóa Registry, không nhập lại khóa nếu cấu hình cũ vẫn đọc được. Agent V3.6 vẫn có thể kết nối với Master V3.7, nhưng xử lý lệnh đóng game theo hành vi cũ.

## Lệnh đóng XT + TINKER + Mir4G và dừng tự động

Master vẫn yêu cầu xác nhận trước khi xếp lệnh (có thể mất dữ liệu chưa lưu). Agent lưu trạng thái dừng auto của cả ba như Hotfix 1. XT/TINKER dùng cách đóng cũ: WM_CLOSE và buộc dừng tiến trình đã xác minh nếu chưa thoát sau thời gian chờ. Riêng Mir4 đã xác minh dùng `TerminateProcess` trực tiếp trên handle đã kiểm tra PID, thời điểm tạo, tài khoản và phiên đăng nhập. Không gửi WM_CLOSE cho Mir4; không xuất hiện hộp thoại hỏi thoát do lệnh này. Chờ handle báo tiến trình đã kết thúc; scan lại; ACK thành công chỉ khi các kiểm tra cũ và mới đều đạt.

Nếu cửa sổ có tên chính xác `Mir4G[n]` và EXE thực tế có tên Mir4G.exe/Mir4G[n].exe/Mir4G<number>.exe hoặc MirMobile-Win64-Shipping.exe, trong cùng session/tài khoản và vượt qua lọc image, lệnh có thể kill trực tiếp. Tên file chỉ là ứng viên; không kill theo tên cửa sổ đơn độc. Tiến trình khác tên cần có hồ sơ đã xác minh. Nếu game báo ONLINE nhưng không thể kill, ở Agent bấm **Nhận diện** tại dòng Mir4global (không cần Chọn EXE khởi động), chọn đúng tiến trình game đang chạy và xác nhận đường dẫn thật. Các lần sau hồ sơ được giữ. Nếu có nhiều EXE thật khác đường dẫn ngoài nhóm tên nhận diện tự động, một hồ sơ chỉ lưu một đường dẫn; các tiến trình chưa xác minh khác sẽ bị bỏ qua. Kiểm tra cột Kết quả lệnh và Task Manager nếu có lỗi. Không sửa quyền hệ thống để cưỡng ép tiến trình bị bảo vệ.

Không kill tiến trình chỉ vì cùng một tên mô tả trong Task Manager, không tắt Explorer, dịch vụ hay tiến trình Windows. Game dùng chung tiến trình với cửa sổ khác sẽ đóng toàn bộ cửa sổ của chính tiến trình được kill. Không có xác nhận trong game nhưng vẫn giữ xác nhận ở Master.

## Master: màu nền

- Nền xanh lá đậm (#147541), chữ trắng: KẾT NỐI, ONLINE (số cửa sổ), XT BẬT, TK BẬT.
- Nền đỏ đậm (#B52732), chữ trắng: MẤT KẾT NỐI, OFFLINE (số cửa sổ), XT TẮT, TK TẮT.
- Auto XT/TK tách thành hai cột để biểu thị độc lập. Khi mất kết nối, các trạng thái ứng dụng và auto chưa biết được biểu thị bằng `--` trung tính; không dùng dữ liệu cũ như trạng thái hiện thời. Dòng chọn giữ highlight Windows trên các cột thường và viền highlight trên các ô màu. Cần kiểm tra hiển thị thực tế Windows/DPI.

## Kiểm thử trước triển khai

Xem TESTING.md phần V3.7. Bộ mã đã được kiểm tra logic thuần C và mô phỏng Win32 trên Linux, chưa build bằng MSVC/Inno hoặc chạy game thật tại đây. Cài thử một Master và một Agent trước; dùng lại V3.6 Hotfix 1 nếu có lỗi.


---

## Tài liệu gốc: HUONG-DAN-V3.8.md

# PhamHung Link V3.8 — tự phục hồi VPN

Nền: V3.7 GitHub Ready. Không đổi giao thức HMAC, cấu trúc Config/Report/Reply, khóa, hồ sơ nhận diện, lệnh quản lý tiến trình hoặc logic Master chọn nhóm/màu trạng thái. Master chỉ đổi tiêu đề phiên bản.

## Build và nâng cấp

Giải nén ZIP, tải toàn bộ nội dung cấp gốc (CMakeLists.txt, src, tests, assets, installer, scripts, .github/workflows/build.yml) lên GitHub. Chạy workflow Build Windows All In One x64. Artifact: PhamHung-Link-V3.8-All-In-One-x64. Cài đè Agent bằng cùng tài khoản Windows. Master V3.7 có thể giữ nguyên; Master V3.8 chỉ đổi tên phiên bản. Không gỡ Tailscale hay xóa cấu hình. Giữ bộ cài V3.7 dự phòng.

## Tự phục hồi

Trong bộ cài Agent tương tác, tùy chọn “Tu phuc hoi VPN khi loi” được chọn mặc định nếu chưa có tùy chọn V3.8; có thể bỏ chọn. Cài silent không thay đổi tùy chọn. Agent có ô “Tự phục hồi VPN” để bật/tắt sau cài, có xác nhận khi bật. Chỉ bật trên thiết bị được phép quản trị và có thể chịu gián đoạn Tailscale; không bật nếu cần giữ phiên RDP/SSH hoặc công việc khác liên tục. Nếu Master quản lý dịch vụ VPN riêng trên cùng máy, Agent không thay đổi dịch vụ đó.

Khi liên kết đã lưu có IP VPN, một luồng riêng kiểm tra dịch vụ, IP Helper, trạng thái backend qua CLI JSON và IPv4 Tailscale; khoảng nghỉ 15 giây giữa lần kiểm tra. LAN vẫn ưu tiên và luồng xác thực gốc không đổi. Không restart Tailscale đang Running có IP hoặc đang xác thực qua VPN. Sau 3 lần kiểm tra liên tiếp cùng lỗi, nếu được phép:
- Service stopped: thử StartService rồi up.
- NoState: kiểm tra lại, restart đúng dịch vụ Tailscale rồi up.
- Stopped: thử up.
- NeedsLogin: thử up một lần mỗi đợt lỗi; nếu vẫn chưa đăng nhập, mở ứng dụng Tailscale chính thức từ Start để xác thực hoặc dùng quy trình quản trị Tailscale. Không lưu Auth Key mới, không tự force-reauth/logout. NeedsMachineAuth phải được quản trị tailnet phê duyệt.
- IP Helper lỗi/disabled: báo trạng thái; không tự thay đổi chính sách dịch vụ lúc chạy. Bộ cài giữ chức năng khôi phục dependencies có sự đồng ý từ V3.7.
- CLI không phản hồi, Starting hoặc Running chưa có IP: báo/chờ, không restart mù.

Sau khi up thành công, đặt unattended=true theo quyền đã cấp. Không reset các tùy chọn DNS/route, không tự thay đổi ACL hoặc Firewall. Khoảng cách tối thiểu 120 giây giữa các lần khôi phục; tối đa 3 lần trong cửa sổ một giờ tính trong một phiên Agent. Không tự đăng nhập nếu khóa hết hạn hoặc thiết bị bị thu hồi. Tắt ô phục hồi để chỉ giám sát. Ngắt liên kết dừng lịch kiểm tra tự động; một thao tác phục hồi đang tiến hành có thể cần kết thúc để đưa dịch vụ về trạng thái đã khởi động.

## Kiểm tra VPN

Nút Kiểm tra VPN chạy kiểm tra ngay và thử kết nối TCP 47321 tới IP VPN đã lưu nếu Tailscale Running và có IP hợp lệ. Không thay thế xác thực HMAC. Nếu LAN đang hoạt động, Agent vẫn tiếp tục dùng LAN; muốn kiểm tra HMAC qua VPN, tạm bỏ IP LAN, lưu lại liên kết rồi kiểm tra banner. Sau khi thử xong nhập lại IP LAN nếu cần. Dòng VPN ở cuối cửa sổ hiển thị trạng thái và IP cục bộ. Trạng thái TCP từ lần kiểm tra thủ công sẽ được cập nhật bởi lần kiểm tra kế tiếp.

Nhật ký chẩn đoán tối giản trong Registry HKLM\SOFTWARE\PhamHungLink\VPN: LastStatus38 và LastRecovery38 ghi lần gần nhất, thời gian, trạng thái, hành động và kết quả. Không ghi JSON, URL đăng nhập, Auth Key hay danh sách peer. Có thể dùng Registry Editor để xem nếu cần hỗ trợ. Không cần CMD hoặc PowerShell khi dùng chức năng thường ngày.

## Phạm vi xác minh

9 bài kiểm thử C portable chạy thành công trên Linux; YAML đọc được, đối chiếu ZIP gốc. Chưa chạy MSVC, Inno Setup, Windows API thật, Tailscale thật. Thử trên 1 máy từng gặp lỗi NoState trước khi cài hàng loạt. Chỉ mô phỏng lỗi ở máy thử nghiệm không dùng VPN để truy cập từ xa.


---

## Tài liệu gốc: HUONG-DAN-V3.9.md

# PhamHung Link V3.9 — TINKER crash recovery

Nâng cấp từ V3.8. Build GitHub Actions Windows x64 như trước; ZIP có CMakeLists.txt tại gốc. Cài đè Agent; Master V3.8 vẫn dùng được vì không đổi giao thức. Giữ bản cũ để dự phòng.

## Tự xử lý lỗi TINKER

Khi tự động TINKER đang bật, Agent kiểm tra hộp thoại native Windows mỗi chu kỳ giám sát 2 giây. Nhận diện hai mẫu: `小叮当` + `小叮当异常退出` + `退出码` + `启动诊断.cmd`; hoặc `小叮当 · 程序异常` + `程序无法启动或运行已中断` + `错误类型` + `错误代码` + `诊断日志`. Không dựa vào giá trị mã lỗi. Hộp thoại phải có nút OK native IDOK duy nhất, cùng PID, tài khoản và phiên Windows; chủ sở hữu phải khớp đường dẫn launcher TINKER hoặc hồ sơ đã lưu. Dashboard hoặc tiến trình chính khác còn hoạt động sẽ chặn thao tác. Cần hai lần quét liên tiếp không thấy dashboard. Không đóng thông báo cập nhật, câu hỏi hoặc hộp thoại không xác minh.

Agent gửi BM_CLICK trực tiếp đến nút OK; nếu vẫn tồn tại sau ít nhất 2 giây và xác minh lại đúng hộp lỗi, gửi một lần WM_COMMAND IDOK/BN_CLICKED (tương đương xác nhận nút OK native). Không gửi phím Enter toàn cục, không dùng dấu X, không kill tiến trình chỉ vì lỗi. Sau đó chờ hộp thoại và toàn bộ tiến trình TINKER đã nhận diện thoát, mới cho phép vòng lặp chống mở trùng cũ tự mở lại. Hồ sơ đã xác minh được giữ lại. Nếu chưa có hồ sơ hoặc tiến trình thực tế không xác minh được, cần dùng Nhận diện như V3.8. Không tự mở khi Dừng tự động. Không chạy file chẩn đoán .cmd.

Nghỉ tối thiểu 15 giây từ lúc gửi OK, tăng lên 60 giây khi có ít nhất 3 lỗi trong 5 phút. Khi đủ 5 lỗi trong 5 phút, tạm dừng mở lại cho đến khi người dùng chủ động Tiếp tục tự động (có thể bấm Dừng rồi Tiếp tục). Bộ đếm theo phiên Agent; nhật ký cuối cùng ghi ngày giờ, mã lỗi nếu đọc được, PID và trạng thái gửi OK trong HKLM\\Software\\PhamHungLink\\Agent, giá trị LastCrash39. Gửi OK không đồng nghĩa đã đóng thành công; phải kiểm tra lại thực tế.

## Giới hạn

Hộp thoại giao diện tùy chỉnh không cung cấp text/button native, chủ sở hữu nằm ngoài launcher/hồ sơ đã xác minh, hoặc Windows từ chối thao tác sẽ không được tự bấm. Đọc nội dung có thời hạn; không mở thêm TINKER nếu có hộp lỗi chưa xác minh hoặc chưa thoát. Cần kiểm thử với TINKER thật trên Windows trước khi triển khai.


---

## Tài liệu gốc: HUONG-DAN-V4.1.md

# PHAMHUNG LINK V4.1 — RAM / CPU / BỐ CỤC CỘT

## 1. Phạm vi

Bản này lấy ZIP V3.9 làm nền (bản trước khi tích hợp Auto Update). Đối chiếu với V4.0: thay đổi trong module VPN/SetupConfig của V4.0 phục vụ cập nhật EXE, không cần giữ khi bỏ updater. Gói V4.1 không chứa ReleaseManager, mã nguồn Updater, khóa ký hay workflow phát hành UPDATE. Bộ cài xóa đúng file PhamHung-Updater.exe cũ nếu có; không xóa Registry, Apps, Tailscale hoặc hồ sơ nhận diện. Không chạy đồng thời Updater V4.0 và bộ cài V4.1.

## 2. BUILD trên GitHub

1. Giải nén ZIP, đảm bảo CMakeLists.txt, src, assets, installer, tests và .github nằm ngay gốc repository.
2. Nên tạo repository mã nguồn Private mới (ví dụ MANAGERMIR4v4.1) hoặc tạo nhánh/commit riêng thay toàn bộ cây mã nguồn cũ bằng ZIP. Nếu upload đè lên V4.0 ReleaseManager Edition thì phải cập nhật `.github/workflows/build.yml` và xóa workflow `.github/workflows/release-manager.yml` còn sót; xóa các file Updater/ReleaseManager cũ khỏi repository nếu không cần. Không đưa khóa ký cũ hoặc Tailscale auth key vào repository.
3. Chọn Actions > Build Windows All In One x64 > Run workflow. Workflow biên dịch MSVC x64, chạy CTest và đóng gói MSI Tailscale đã kiểm tra chữ ký bằng Inno Setup.
4. Tải Artifact `PhamHung-Link-V4.1-All-In-One-x64` chứa PhamHung-Master.exe và PhamHung-Agent.exe. Đây là hai bộ cài; ZIP nguồn không phải EXE biên dịch sẵn.
5. Giữ EXE V3.9/V4.0 đã chạy tốt làm dự phòng. Thử trên một Master và 1–2 Agent trước, sau đó triển khai các máy còn lại. Cài đè bằng cùng tài khoản Windows; không xóa cấu hình. Đóng PhamHung Link cũ và kết thúc mọi UPDATE đang chạy trước khi cài. Không cần Python, ReleaseManager, CMD hay PowerShell trên máy sử dụng.

## 3. Sắp xếp cột trên Master

Giữ chuột trái trên tiêu đề cột, kéo sang vị trí mong muốn rồi thả. Có thể kéo cả cột STT, tên, IP, CPU, RAM, trạng thái và các cột khác theo khả năng điều khiển ListView của Windows. Kéo đường phân cách tiêu đề để chỉnh độ rộng. Thứ tự và độ rộng được lưu riêng theo tài khoản Windows mỗi 5 giây nếu thay đổi và khi đóng Master. Độ rộng lưu được giới hạn 35–2000 pixel. Không đổi thứ tự máy, không đổi danh tính máy được chọn hoặc ý nghĩa các cột. Bảng có thể cuộn ngang khi không đủ chỗ.

## 4. CPU/RAM

CPU hiển thị phần trăm sử dụng theo chênh lệch GetSystemTimes (kernel gồm idle) giữa hai mẫu; RAM hiển thị % sử dụng và dung lượng RAM vật lý đã dùng / tổng, từ GlobalMemoryStatusEx. Dung lượng dùng đơn vị 1024^3 byte (hiển thị GB). Trên máy trên 64 bộ xử lý logic, GetSystemTimes có thể chỉ đo nhóm bộ xử lý của luồng gọi. Số liệu không nhất thiết trùng tuyệt đối với Task Manager. Mẫu đầu tiên hoặc máy chưa hỗ trợ hiển thị `--`. Dữ liệu đi cùng heartbeat đã xác thực qua LAN/VPN. Master làm mới bảng mỗi giây, Agent lấy mẫu khoảng 2 giây/lần, mạng gửi theo chu kỳ hiện có.

Màu nền CPU/RAM: xanh dưới 65%, cam 65–84%, đỏ từ 85%; trạng thái cũ vẫn giữ màu V3.7. Chữ `(ON)` ở cột CPU là chế độ ưu tiên thấp được bật, không có nghĩa CPU chắc chắn giảm.

## 5. Menu chuột phải

- **Giải phóng RAM:** giữ logic V3.9, EmptyWorkingSet trên tiến trình đã nhận diện, thu gọn tức thời, không đóng chương trình.
- **Tối ưu CPU (Below Normal):** bật chế độ lưu riêng; chỉ giảm tiến trình đang có priority Normal xuống Below Normal. Không đặt affinity, không giới hạn phần trăm CPU, không nâng ưu tiên, không thay đổi High/Realtime/Idle, không chỉnh dịch vụ Windows. Xác minh tiến trình, user, session, PID và thời gian tạo. Bỏ qua tiến trình chỉ có tiêu đề không đáng tin cậy. Mỗi 10 giây kiểm tra để áp dụng cho phiên mới phù hợp; không cần mở lại game. Chế độ mặc định tắt, vẫn giữ khi Agent khởi động lại. Các tiến trình đã được ghi nhận không bị cưỡng ép thay đổi lại nếu một chương trình khác đã chỉnh mức ưu tiên.
- **Tối ưu RAM + CPU:** chạy hai thao tác trên; RAM chỉ thu gọn một lần, CPU tiếp tục ở chế độ đã bật. Nếu một phần lỗi, Agent báo kết quả lỗi và vẫn giữ kết quả phần thành công.
- **Khôi phục ưu tiên CPU ban đầu:** tắt chế độ trước; chỉ đổi lại Normal cho tiến trình đã được chính Agent đổi sang Below Normal, còn cùng PID + thời gian tạo + user/session. Nếu quyền bị từ chối, giữ hồ sơ để thử lại khi có thể. Không nâng ưu tiên tiến trình mà Agent chưa từng chỉnh. Nếu một tiến trình con thừa hưởng priority thấp từ launcher, hoặc ứng dụng tự đổi priority, Agent không suy đoán mức ưu tiên trước đó; có thể cần đóng/mở lại ứng dụng sau khi tắt chế độ để về mặc định. Khi hoàn tác trước khi hạ cấp/gỡ Agent, bấm Khôi phục ưu tiên CPU ban đầu; nếu không, priority có thể còn trên tiến trình đang chạy đến khi thoát.

Các nút CPU cũng có trên Agent để khôi phục tại chỗ. Master hỗ trợ chọn nhóm Ctrl/Shift/quét chuột như cũ. Không gửi lệnh CPU đến Agent cũ; chỉ các máy V4.1 online đủ điều kiện nhận. Master hiển thị `--` nếu Agent V3.x/V4.0 hoặc offline. Agent V4.1 cũng dùng heartbeat cũ khi kết nối Master cũ. Đây là tương thích được thiết kế từ mã nguồn, cần kiểm thử chéo Windows. Cả Master và Agent cần V4.1 để dùng đầy đủ tính năng.

**CPU không phải RAM:** giảm priority không bảo đảm giảm % CPU; tác dụng chủ yếu khi nhiều tiến trình cạnh tranh CPU. Có thể làm chậm game hoặc XT/TINKER. Không tự tối ưu CPU theo ngưỡng và không tự dọn RAM định kỳ. Thử trên 1–2 máy, đo trước/sau; nếu chậm, khôi phục. Không thay đổi GPU/VRAM hoặc tần số CPU.

## 6. Những chức năng giữ nguyên

Module VPN, tự phục hồi VPN, Firewall, Task Scheduler, cơ chế lưu Config/DPAPI, hồ sơ nhận diện tiến trình, chống mở trùng, tự bấm OK lỗi TINKER, đóng Mir4, giải phóng RAM và các module chọn nhóm đều giữ nguyên từ V3.9. Mã lệnh cũ 1–11 và cấu trúc Challenge/Report/Reply giữ kích thước cũ; mở rộng dữ liệu riêng có HMAC, gắn với tag báo cáo hiện tại. Mã 12–13 cũ của Auto Update không được sử dụng lại; CPU dùng 14–16. Không bổ sung cổng mạng. Các khóa và bản ghi máy cũ không cần đổi.

## 7. Kiểm thử thực tế trước khi triển khai

- BUILD GitHub thành công và CTest 14 bài PASS.
- Thử Master V4.1 với Agent V4.0/V3.9: vẫn kết nối, cột CPU/RAM `--`, lệnh cũ hoạt động; lệnh CPU bị bỏ qua. Thử Agent V4.1 với Master cũ không dùng chức năng Auto Update.
- Master + Agent V4.1: kiểm tra LAN/VPN, dữ liệu CPU/RAM; kéo cột CPU/RAM ra trước, kéo STT qua lại, đổi độ rộng, đóng/mở Master và kiểm tra đúng bố cục; quét nhiều dòng và kiểm tra đúng đối tượng nhận lệnh.
- Chọn một máy V4.1; đo CPU/RAM Task Manager trước/sau, kiểm tra Details > Set priority (Below normal). Tắt/mở Agent, tắt/mở XT/TINKER nhiều lần; nhận diện không mở trùng; kiểm tra priority trên phiên mới. Khôi phục và xem Normal trên các tiến trình mà Agent đã thay đổi. Kiểm tra cả khi tiến trình đã bị đóng và khi PID được tái sử dụng. Không dùng lệnh trên 40 máy trước khi thử.
- Kiểm tra TINKER crash (hai loại hộp thoại đã biết), kill Mir4, VPN NoState/NeedsLogin, chọn nhiều máy, lệnh đóng ứng dụng, giải phóng RAM. Những kiểm thử Win32 và build MSVC/Inno Setup chưa được chạy tại môi trường tạo ZIP.


---

## Tài liệu gốc: HUONG-DAN-V4.2.md

# PhamHung Link V4.2 – UPDATE TOOL MIR

**Nền:** `PhamHung-Link-V4.1-Hotfix1-GitHub-Ready.zip`, đã giữ lời gọi `cpu_btn=ctl(h,L"BUTTON",...)` sửa lỗi C2198. Không có Auto Update phần mềm Master/Agent hay ReleaseManager. Đây là tính năng đồng bộ các tool XT/TINKER qua kết nối Master–Agent do quản trị viên cho phép, không phải cập nhật Mir4G.

## 1. Build và cài đặt

- Giải nén ZIP, upload tất cả file kể cả `.github` vào repo Private mới (ví dụ `MANAGERMIR4v4.2`), `CMakeLists.txt` ở root.
- GitHub Actions > Build Windows All In One x64 > Run workflow. Artifact `PhamHung-Link-V4.2-All-In-One-x64` gồm hai bộ cài Master/Agent sau khi build/test/package thành công.
- Cài đè cả Master/Agent trên 1–2 máy thử trước. Giữ bộ cài V4.1 Hotfix 1 và sao lưu thư mục tool. Không cài đè hoặc hạ cấp khi còn giao dịch TOOL MIR chưa phục hồi. Không cần Python/PowerShell khi sử dụng. Build CI vẫn dùng PowerShell có sẵn của runner.
- Cấu hình kết nối, khóa máy, đường dẫn EXE, bố cục cột, tùy chọn CPU, VPN giữ format V4.1. Agent cũ vẫn có thể trao đổi báo cáo cũ theo logic tương thích, nhưng không nhận UPDATE TOOL MIR; chưa kiểm thử chéo phiên bản trên Windows.

## 2. Chuẩn bị nguồn trên Master

Ví dụ cấu trúc (tên file thực tế có thể khác):

```
D:\TOOL MIR\
    XT\
        XT.exe
        data\...
    TINKER\
        TINKER.exe
        lib\...
```

Hai thư mục con `XT` và `TINKER` là bắt buộc; không đặt hai EXE trực tiếp ở root nguồn. Master > TOOL MIR > Chọn thư mục nguồn TOOL MIR... > chọn `D:\TOOL MIR`. Xem đường dẫn đã lưu bằng mục Xem thư mục nguồn hiện tại. Dùng thư mục cục bộ đáng tin cậy, không chỉnh sửa file trong khi bất kỳ máy nào đang chờ/đồng bộ. Không gửi game hoặc file của PhamHung Link, không chứa symlink/junction/hardlink. Tên bắt đầu `Mir4G` hoặc `PhamHung-` và `MirMobile-Win64-Shipping.exe` bị từ chối bảo thủ.

Trên Agent, các launcher đã chọn phải nằm trong hai thư mục con khác nhau dưới `C:\Program Files\PhamHung Link\Apps`. Ví dụ `...\Apps\XT-V3\XT.exe` và `...\Apps\TK\TINKER.exe`. Tên thư mục con có thể khác Master: slot XT ánh xạ vào thư mục con cấp đầu tiên của launcher XT đã chọn; slot TINKER tương tự. Đường dẫn tương đối của launcher trong hai thư mục phải trùng bản nguồn; ví dụ launcher Agent `...\Apps\TK\bin\TINKER.exe` thì nguồn phải có `TINKER\bin\TINKER.exe`. Không tự đổi đường dẫn EXE nếu tên bản mới đổi. Cần nhận diện đúng tiến trình trước và bảo vệ thư mục qua chức năng Chọn EXE của Agent.

**Chính sách ghi file:** sao chép toàn bộ file/thư mục nguồn vào hai slot, file cùng đường dẫn bị thay thế (kể cả `.ini`, `.json`, cấu hình tài khoản nếu có trong nguồn); file chỉ có ở máy con giữ nguyên. Không phải đồng bộ mirror xóa file thừa, không tự loại bỏ file cũ, không chỉ chép file thay đổi. Nên loại dữ liệu riêng/nhạy cảm khỏi nguồn và sao lưu trước khi cập nhật. Không đồng bộ nếu cây gốc có tên game bị cấm, liên kết hoặc cấu trúc bất hợp lệ. Cần đủ dung lượng để tạo bản sao của cả hai tool và nhận bản mới; giới hạn cây nguồn 4 GiB / 10.000 entry, cây cũ sao lưu cũng 4 GiB / 10.000 entry, độ sâu 24, đường dẫn tương đối dưới 480 ký tự (Windows có thể từ chối đường dẫn dài sớm hơn).

## 3. Cho phép Agent một lần

Agent V4.2 > menu TOOL MIR > Cho phép UPDATE TOOL MIR từ Master > Yes. Mặc định tắt; chỉ bật cho Master mà bạn tin cậy, vì nó có thể thay EXE/DLL được Agent chạy với quyền Administrator. Có thể bỏ chọn khi không cần. Không dùng khóa đã bị lộ; không gửi khóa máy con, thông tin tài khoản hoặc file nhạy cảm vào repo. Tùy chọn lưu bằng DPAPI ở cấu hình Agent. Tính năng không mở dịch vụ/port mới, không dùng SMB, GitHub Releases, token hoặc Python.

## 4. Thực hiện từ Master

Chọn một hoặc nhiều máy đang online bằng Ctrl/Shift/quét chuột > chuột phải > UPDATE TOOL MIR > xác nhận nguồn và nhóm máy. Tối đa hai máy đồng bộ đồng thời, các máy khác chờ lượt, lệnh chờ hết hạn một giờ, không lưu hàng đợi khi đóng Master. Agent cũ, chưa cấp quyền, offline hoặc đang có lệnh khác bị bỏ qua. Không thay đổi thư mục nguồn hoặc nội dung khi đang chờ/đồng bộ.

Cột Kết quả lệnh: `TOOL MIR: chờ lượt`, `TOOL MIR: đang đồng bộ`, `TOOL MIR: hoàn tất`, `TOOL MIR: Agent từ chối / lỗi`, `TOOL MIR: cần phục hồi Agent`, hoặc `TOOL MIR: mất kết nối / chưa xác nhận`. Trong quá trình truyền, heartbeat thường tạm dừng trên socket đó; cột Máy con hiển thị `ĐANG UPDATE`, dữ liệu tài nguyên có thể thành `--`. Nếu mất ACK cuối nhưng nhận lại ACK đúng lệnh ở heartbeat sau, Master cập nhật kết quả. Thành công là đã thay file và lưu bật auto XT/TINKER, không chứng minh tool mới đã đăng nhập/hoạt động; xem trạng thái XT/TINKER sau khi kết nối lại.

## 5. Quy trình Agent

1. Kiểm tra quyền, HMAC, capability, cấu hình, đường dẫn an toàn, profile nhận diện, hai thư mục riêng. Lưu nhật ký trạng thái DPAPI và trạng thái auto trước đó.
2. Tắt auto XT và TINKER, không thay `auto_game`. Chỉ kết thúc tiến trình XT/TINKER đã xác minh bằng PID/thời điểm tạo/user/session/đường dẫn; không dùng lệnh đóng cả 3, không gửi WM_CLOSE cho tool, không kill job, không gửi lệnh kết thúc Mir4G. Nếu có job chỉ chứa game đã xác minh, không coi nó là tool đang chạy; nếu có helper/tiến trình không xác minh được hoặc game nằm trong hai thư mục cần thay, từ chối update. Do hành vi nội bộ ứng dụng bên thứ ba không kiểm soát được, không bảo đảm tuyệt đối cửa sổ game không bị ảnh hưởng.
3. Tạo vùng staging `C:\Program Files\PhamHung Link\ToolSync42` (hai cây `new0/new1`), sao chép cây cũ rồi nhận dữ liệu từ Master theo các slot cố định. Kênh dùng HMAC hiện có để dẫn xuất khóa phiên, AES-256-GCM xác thực và mã hóa mỗi frame (nonce theo chiều và số thứ tự, kiểm tra số byte), không chuyển khóa Master. Chỉ nhận relative path hợp lệ, không ADS/traversal/device/alias/reparse/hardlink; chỉ ghi staging. Kiểm tra dữ liệu và quyền, bắt buộc cả hai launcher có trong nguồn. Không dùng đường dẫn đích do Master cung cấp.
4. Kiểm tra lại đã hết tiến trình tool. Ghi journal SWAP, đổi hai thư mục cũ thành `old0/old1`, đưa staging vào vị trí thật cùng ổ đĩa, xác minh launcher/quyền. Các thao tác đổi tên riêng lẻ; không phải transaction nguyên tử toàn bộ hai thư mục.
5. Hoàn tất: ghi journal DONE, bật auto XT/TINKER cả hai (theo yêu cầu), giữ auto Mir4G, reset cooldown TINKER, để cơ chế tự mở app V4.1 chạy lại. Nếu không hoàn tất, cố khôi phục thư mục cũ và trạng thái auto trước đó. Dọn staging/bản sao khi đã hoàn tất hoặc rollback; nếu không dọn được, bản sao tồn tại và sẽ ngăn cập nhật tiếp. Không tự rollback chỉ vì bản mới có lỗi sau khi khởi chạy.
6. Nếu reset/Agent bị ngắt giữa quá trình, lần mở Agent tiếp theo thử phục hồi theo journal trước khi cho auto XT/TINKER chạy. Nếu không phục hồi được, Agent giữ XT/TINKER dừng, khóa thay đổi cấu hình, giữ dữ liệu ToolSync42. Không xóa journal/ToolSync42 hoặc cài bản cũ để bỏ qua cảnh báo; sao lưu và kiểm tra thủ công trước. Trong thời gian update không thao tác cục bộ hoặc gửi lệnh nguồn; Agent chặn đóng cửa sổ bình thường. Tắt máy cưỡng bức vẫn có thể làm gián đoạn.

## 6. Giới hạn và kiểm thử

- Giới hạn phiên truyền 30 phút, chuẩn bị/đợi kết quả trên Master tối đa 5 phút cho mỗi pha. Không có resume file, không xếp lại tự động khi máy offline, không phần trăm tiến độ từng file. Nếu lỗi, kiểm tra Agent rồi gửi lại thủ công. Nguồn không được snapshot thành một gói cố định; giữ nguyên nội dung nguồn cả đợt.
- Không tự nhận diện phiên bản XT/TINKER theo số V3.0/V3.1, không tự lấy trên Internet, không đồng bộ ngược dữ liệu từ Agent. Nguồn có toàn bộ file chính xác là trách nhiệm người quản trị.
- Thao tác dừng tiến trình và kiểm tra/đổi thư mục có thể làm giao diện Agent bận tạm thời; truyền dữ liệu chạy ở luồng mạng. Tối đa 2 socket truyền trong pool 16. Heartbeat thường không tiếp tục trên cùng Agent cho tới khi giao dịch kết thúc.
- 13 bài test C portable đã chạy đạt; thêm bài Windows CNG GCM vào CTest, chưa chạy Windows/MSVC/Inno Setup, chưa thử TINKER/Mir4 thật, chưa thử phục hồi khi mất điện thực. Đây là bản mã nguồn thử nghiệm, không phải bản EXE đã xác nhận ổn định. Xem TESTING.md.


---

## Tài liệu gốc: HUONG-DAN-V4.3.md

# MANAGERMIR4v4.3.2 — PhamHung Link 4.3.2

## 1. BUILD

Dựa trên mã nguồn V4.2 đã BUILD được, kế thừa bản sửa V4.1 Hotfix 1. Tạo repository Private `MANAGERMIR4v4.3`. Giải nén ZIP, upload tất cả nội dung (gồm `.github/workflows/build.yml`) sao cho `CMakeLists.txt` ở thư mục gốc. Chạy Actions → Build Windows All In One x64 trên commit đầy đủ mới nhất. Artifact: `MANAGERMIR4v4.3.2-All-In-One-x64`. Hai bộ cài PhamHung-Master-Setup.exe và PhamHung-Agent-Setup.exe giữ AppId/đường dẫn/định dạng cấu hình cũ để cài đè. Không cần Python khi sử dụng.

## 2. UPDATE TOOL MIR toàn bộ cây thư mục

Ở Master, ô **Nguồn UPDATE TOOL MIR** và nút **Chọn thư mục...** nằm ngay phía trên bảng máy con. Đường dẫn được lưu theo tài khoản Windows (kế thừa ToolSource42 nếu đã lưu). Menu TOOL MIR cũ vẫn có thể chọn/xem nguồn. Chọn thư mục chứa tất cả nội dung muốn gửi; KHÔNG cần hai thư mục tên XT/TINKER. Ví dụ:

```
D:\TOOL MIR\
  XT-New\XT.exe
  Tinker v3.1\bin\tool.dll
  Data\sub\file.txt
  Empty folder\
  readme.txt
```

Agent nhận vào:

```
C:\Program Files\PhamHung Link\Apps\
  XT-New\XT.exe
  Tinker v3.1\bin\tool.dll
  Data\sub\file.txt
  Empty folder\
  readme.txt
```

Không tạo thêm lớp `TOOL MIR` ở đích. Gửi cả file cấp gốc, thư mục con lồng nhau, thư mục rỗng, file thông thường kể cả file ẩn; giữ đường dẫn/tên nguồn. Ghi đè file trùng tên, giữ file/thư mục chỉ có ở máy con. Không phải chế độ mirror xóa file thừa. Không đồng bộ ACL/timestamp/ADS; áp dụng ACL bảo vệ theo quy tắc Apps cũ. File cấu hình trùng tên cũng bị ghi đè: bỏ file chứa tài khoản riêng khỏi nguồn nếu không muốn cập nhật chúng. Không thay đổi thư mục nguồn trong khi đợt UPDATE đang diễn ra.

## 3. Máy con

Cài V4.3.2 cho cả Master và Agent (sửa lỗi nhận file nằm ở Agent). Trên Agent bật menu TOOL MIR → Cho phép UPDATE TOOL MIR từ Master một lần (quyền ToolOpt43, giữ quyền đã cấp từ V4.3.1, mặc định tắt khi chưa cấp). Không dùng giao thức cập nhật V4.2 cũ với V4.3; kết nối/trạng thái CPU/RAM cũ vẫn có thể hoạt động. Không cần chọn EXE, không cần cài XT/TINKER hoặc nhận diện trước khi đồng bộ. Nếu đang chạy tiến trình tool đã xác minh thì Agent dừng an toàn; nếu không có thì bỏ qua bước đóng. Cấu hình EXE chỉ dùng để đóng/mở đúng ứng dụng, không dùng để chặn nhận file hoặc commit/rollback. Nếu chưa chọn EXE, file vẫn được nhận đầy đủ nhưng Agent không tự đoán file để chạy. Chọn một hoặc nhiều máy trên Master, chuột phải → UPDATE TOOL MIR → xác nhận nguồn và nhóm máy.

Agent lưu trạng thái tự động cũ, tắt tự động XT/TINKER rồi dừng tiến trình XT/TINKER đã xác minh (không terminate job, không gửi WM_CLOSE có thể đóng game). Nhận file vào staging, hợp nhất file riêng chưa có trong nguồn. Chỉ đổi các mục cấp gốc mà nguồn cung cấp, không đổi toàn bộ Apps và không động đến các mục không liên quan. Trước khi đổi, kiểm tra không còn tiến trình chạy trong vùng sẽ thay, kể cả game, và không chồng lên đường dẫn game đã xác minh. Nếu xung đột thì từ chối toàn bộ giao dịch. Sau thành công bật lại cả hai chế độ tự động; lỗi thì cố khôi phục phiên bản và trạng thái cũ. Không gửi lệnh kill Mir4G. Vẫn cần thử thực tế vì tool có thể ảnh hưởng gián tiếp đến game khi dừng.

Nếu phiên bản mới đổi tên thư mục hoặc tên EXE, file được chép đúng tên mới nhưng Agent không tự đoán đường dẫn chạy mới. Để tự mở bản mới ngay, giữ tên đường dẫn EXE tương đối trùng bản đang dùng trên Agent; nếu đổi tên, chọn lại EXE/nhận diện trên Agent. Các thư mục cũ không tự bị xóa.

## 4. Giới hạn và bảo vệ

- 2 máy truyền đồng thời, dùng cổng TCP 47321 và xác thực khóa riêng/HMAC, frame AES-GCM như V4.2 với marker T43 và magic riêng. Không GitHub Releases, SMB, Python hoặc PowerShell cho thao tác này.
- Tối đa 128 mục cấp gốc, 10.000 mục trong cây nguồn, 4 GiB dữ liệu nguồn, 24 cấp, tên thành phần tối đa 200 ký tự, đường dẫn tương đối tối đa 479 ký tự; còn giới hạn đường dẫn Windows. Phần hợp nhất file riêng cũng giới hạn 10.000 mục/4 GiB. Cần dung lượng trống cho staging. Thời hạn truyền 30 phút, chờ nhóm tối đa 60 phút; giới hạn này không đảm bảo mọi thao tác đĩa sẽ xong trong thời hạn.
- Không chấp nhận junction/symlink, hard link, đường dẫn thiết bị/ADS/traversal, tên alias dấu ~, tên EXE game đã biết hay EXE điều khiển PhamHung. Folder tên thông thường không cần quy định XT/TINKER; nếu có file không an toàn hoặc kiểu file/thư mục trùng tên xung đột, giao dịch bị từ chối, không bỏ qua âm thầm. Thư mục nguồn rỗng bị từ chối.
- Staging và backup ở `C:\Program Files\PhamHung Link\ToolSync43`. Nhật ký DPAPI `ToolJournal43` ghi trước đổi tên; khôi phục theo từng mục, kể cả mục mới không có bản cũ. Nếu không thể phục hồi, Agent giữ XT/TINKER tạm dừng, giữ bản sao, báo cần kiểm tra thủ công. Không xóa thư mục backup tùy tiện. Cần hoàn tất giao dịch V4.2 còn dở trước khi cài V4.3; nhật ký cũ không được đọc như V4.3.
- Không thay file của Mir4G đang chạy. Nếu không xác minh được đường dẫn tiến trình game hoặc một tiến trình nằm trong thư mục nguồn tương ứng ở máy con thì từ chối. Không bảo đảm game không bị tác động gián tiếp bởi chính XT/TINKER. Không dùng để cập nhật Windows hay phần mềm khác ngoài thư mục Apps đã cấp quyền.

## 5. Tối ưu tài nguyên và tính năng cũ

Bỏ Giải phóng RAM, Tối ưu RAM + CPU, Khôi phục ưu tiên CPU ban đầu trên cả hai giao diện; Agent V4.3 từ chối ba mã lệnh cũ (không tái sử dụng ID). Bỏ hàm EmptyWorkingSet thực thi. Chỉ còn Tối ưu CPU (Below Normal), có lưu ON và tự áp dụng cho tiến trình đã nhận diện. Vì yêu cầu bỏ khôi phục ưu tiên, không còn nút tắt chế độ tối ưu CPU trong bản này. Logic dọn trạng thái khôi phục còn dở từ V4.1/4.2 được giữ nội bộ để tương thích. Không đảm bảo giảm % CPU. Giữ cột theo dõi CPU/RAM, kéo thả cột, chọn nhóm, phục hồi TINKER và VPN, chống mở trùng, khóa riêng và các chức năng khác.

## 6. Kiểm thử

13 test portable C17 đã chạy trên Linux, gồm kiểm tra đường dẫn, marker phiên bản, 16 tổ hợp trạng thái rollback, và các test cũ. Chưa chạy MSVC, CNG, bộ cài Inno Setup hay đồng bộ thực tế Windows. Xem TESTING.md. Sao lưu Apps và thử một máy trước; không triển khai hàng loạt khi chưa thử thành công, kiểm tra số cửa sổ Mir4G, file/thư mục, tên Unicode, file trùng, file riêng, đường dẫn lưu sau khi mở lại, và trường hợp mất kết nối.

## 7. Bản làm lại 4.3.1: bộ cài và kiểm thử

- Nền là ZIP V4.2. Áp dụng có chọn lọc các thay đổi đồng bộ toàn cây và giao diện đã đối chiếu từ V4.3, không lấy V4.3 làm nền toàn bộ. Cài bằng tên mới có hậu tố Setup; chương trình bên trong và AppId cũ không đổi.
- Helper bảo vệ ACL, cấu hình VPN, Firewall và Task Scheduler được giám sát thời hạn 90 giây; riêng sửa bốn dịch vụ VPN 180 giây. Mã 124 là hết thời hạn. Setup ghi tên bước và kết quả; lỗi thiết yếu không báo thành công. Không tự diệt Master/Agent, game hay dịch vụ Windows bằng watchdog.
- Kiểm tra IPv4 Tailscale đọc adapter cục bộ, không chờ RPC từ CLI; đăng nhập tùy chọn gọi CLI qua helper có hạn 65 giây, key vẫn lưu tạm trong thư mục chỉ Admin/SYSTEM. Không ghi Auth Key vào log. Không tắt Firewall. MSI Tailscale vẫn dùng Windows Installer bình thường, không cưỡng bức kết thúc giao dịch MSI.
- GitHub Actions thêm kiểm thử filesystem Windows (hàm swap/rollback dùng chung với Agent), sau đó cài sạch LAN-only Master/Agent và cài đè Master trên runner dùng một lần. Nếu bước cài thử thất bại, workflow giữ log `Windows-Installer-Smoke-Logs` và không xuất bộ cài thành công. Không phải kiểm thử Tailscale thật hay game thật.
- Kiểm tra Windows thực tế: thử máy sạch không có Tailscale và chọn không cài VPN; sau đó thử máy có Tailscale hoạt động, thử cài đè V4.2 có cấu hình. Nếu kẹt, lấy Setup Log trong `%TEMP%` (che thông tin bí mật); kiểm tra dòng `Setup helper:` cuối cùng, không tự xóa cấu hình hoặc kill dịch vụ.
- Cần thử đồng bộ trên 1 máy có bản sao dữ liệu; kiểm tra Mir4G không bị ảnh hưởng gián tiếp, tên file/thư mục, tự mở đúng EXE, mất mạng, và quyền truy cập trước khi triển khai nhóm.

Kiểm thử bổ sung đã chạy: tổng 14/14 test C portable, gồm mô phỏng 36 tổ hợp lỗi rename/rollback với đúng hàm dùng trên Agent; 34/34 lời gọi/khai báo ctl đúng số tham số. CTest Windows và cài thử Windows chưa được chạy trong môi trường tạo ZIP.

## 8. Sửa lỗi 4.3.2 — nhận file không phụ thuộc EXE

- Nền: ZIP V4.3.1 Rebuild. Loại bỏ điều kiện bắt buộc cấu hình XT/TINKER ở cả ba giai đoạn chuẩn bị, hoàn tất và rollback. Phạm vi dừng tiến trình chỉ được tra cứu khi cần đóng tiến trình đã xác minh; không mở rộng sang tiến trình lạ.
- Cây file không phụ thuộc tên XT/TINKER. Apps rỗng hoặc chỉ có dữ liệu/ứng dụng khác vẫn có thể nhận toàn bộ cây nguồn hợp lệ. Nếu có tiến trình không thể dừng an toàn, xung đột file hoặc đường dẫn không an toàn, giao dịch vẫn bị từ chối; không bỏ qua âm thầm.
- Sau thành công bật lại hai chế độ auto. Logic mở EXE vẫn kiểm tra đường dẫn và quyền/nhận diện như cũ. Không cần chọn EXE để nhận file; chọn lại chỉ khi muốn tự mở đúng tool.
- Giao thức, giới hạn, xác thực, mã hóa, thư mục staging, quyền opt-in và bộ cài Rebuild giữ nguyên về logic. Agent ghi lý do từ chối cụ thể hơn ở bước chuẩn bị.
- Kiểm thử Linux: 15/15 test C portable (bao gồm test lifecycle mới thực thi chính các hàm Agent với I/O mô phỏng và không có trường cấu hình đường dẫn EXE). Windows MSVC, CNG, installer và truyền file thật chưa chạy trong môi trường tạo ZIP. Xem TESTING.md.


---

## Tài liệu gốc: HUONG-DAN-V4.4.md

# MANAGERMIR4v4.4 – PhamHung Link 4.4.0

## Nguyên nhân và bản sửa

Video `bandicam 2026-12-04 06-57-24-825.mp4`, khoảng 01:15, Agent V4.3.2 hiện "TOOL MIR: còn thư mục ToolSync43 từ lần trước; cần kiểm tra bản sao." Apps vẫn chỉ có thư mục cũ. Agent đã xác thực LAN. Trong 4.3.2, `tool_prepare()` từ chối nếu `ToolSync43` tồn tại, trước TF_READY và truyền file. `tool_recover()` xóa trạng thái giao dịch trước khi dọn thư mục; nếu dọn lỗi, thư mục còn và các lần sau luôn bị chặn. Không có log filesystem để kết luận tại sao thư mục ban đầu còn tồn tại.

V4.4 giữ nguyên tên nhật ký `ToolJournal43` và staging `ToolSync43` để đọc/khôi phục giao dịch của 4.3.x. Nếu nhật ký đã hoàn tất và được lưu bền vững, hoặc không có nhật ký và backup xác nhận rỗng, Agent có thể chuyển thư mục cũ đã được bảo vệ sang `ToolSync43-saved-<tick>-<n>` cùng cấp, không ghi đè hoặc tự xóa bản sao đó. Sau đó tạo staging mới và tiếp tục. Nếu nhật ký còn hoạt động, lỗi đọc, backup không rõ, quyền không đúng hoặc file bị khóa không thể di chuyển, từ chối an toàn và báo lý do. Không xóa ToolSync43 thủ công khi chưa biết trạng thái nhật ký. Cần giữ archive tới khi kiểm tra dữ liệu; các archive chiếm dung lượng đĩa.

## BUILD và cài

1. Tạo repository Private `MANAGERMIR4v4.4`. Giải nén ZIP và upload toàn bộ nội dung vào thư mục gốc, gồm `CMakeLists.txt`, `.github/workflows/build.yml`, assets, installer, scripts, src, tests.
2. Actions -> Build Windows All In One x64 -> Run workflow với commit có đầy đủ mã nguồn. CI chạy MSVC, CTest, Inno Setup, smoke test cài sạch LAN-only và cài đè. Khi hoàn tất tải Artifact `MANAGERMIR4v4.4-All-In-One-x64`. Nếu lỗi cài thử, tải `Windows-Installer-Smoke-Logs`.
3. Cài đè `PhamHung-Master-Setup.exe`, `PhamHung-Agent-Setup.exe` trên 1 máy thử nghiệm. Không gỡ bản cũ hoặc xóa dữ liệu Apps/registry trước khi thử. Hai EXE sau khi cài giữ tên cũ, khóa liên kết và cài đặt trước đây. Kiểm tra tiêu đề V4.4. Không cần Python/CMD/PowerShell khi sử dụng.
4. Agent: TOOL MIR -> Cho phép UPDATE TOOL MIR từ Master (nếu chưa bật). Chỉ cấp quyền với Master tin cậy. Master: chọn thư mục nguồn trực tiếp trên giao diện, chọn máy con, menu chuột phải -> UPDATE TOOL MIR -> xác nhận. Đường dẫn tự lưu, không cần XT/TINKER có sẵn.

## Kiểm tra đồng bộ

Ví dụ nguồn `D:\TOOL MIR`: toàn bộ file và folder hợp lệ bên trong, bao gồm file cấp gốc, thư mục rỗng, tên Unicode, thư mục nhiều cấp, được sao chép theo đường dẫn tương đối tới `C:\Program Files\PhamHung Link\Apps`. Không thêm một cấp TOOL MIR. Chép đè file trùng tên, giữ file chỉ có ở Agent; nếu trùng file/thư mục khác kiểu thì từ chối. File cấu hình trùng tên cũng bị ghi đè. Không dùng nguồn không tin cậy. Giới hạn hiện tại: 4 GiB, 10.000 mục, 128 mục gốc, 24 cấp, tên và đường dẫn theo policy; junction, symlink, hard link, tên thiết bị, file game/điều khiển bị cấm. Giới hạn Windows và file đang khóa vẫn có thể từ chối.

Master hiển thị chờ chuẩn bị, Agent sẵn sàng, số KiB đã gửi từ Master và số mục đang duyệt (không phải số byte đã ghi vào Apps), chờ Agent xác nhận và hoàn tất hoặc lỗi cụ thể. Chỉ hoàn tất sau khi Agent xác nhận commit. Dữ liệu nhận trước tiên nằm ở ToolSync43/incoming; Explorer Apps không có file mới cho tới commit. Tối đa 2 máy truyền đồng thời. Agent tạm dừng auto XT/TINKER, chỉ đóng tiến trình đã xác minh, không gửi lệnh đóng Mir4G. Nếu tool chưa có thì không bắt buộc chọn EXE; sau thành công bật lại auto, chỉ mở EXE đã cấu hình hợp lệ. Nếu đổi đường dẫn cần chọn lại EXE. Không tự đoán EXE. Nếu không an toàn, dừng và giữ/khôi phục dữ liệu cũ. Chưa xác nhận ảnh hưởng gián tiếp của việc tắt tool lên game thực tế.

## Kiểm thử cần thực hiện

Trước triển khai 40 máy, dùng 1 máy có Apps chỉ chứa dữ liệu thường hoặc trống. Dùng thư mục test nhỏ có file gốc, file lồng, tên Unicode, folder rỗng. Kiểm tra chính xác nội dung nhận, chạy lại lần thứ hai, sau đó thử với XT/TINKER thật và theo dõi Mir4G. Nếu lỗi, chụp dòng Kết quả lệnh Master và dòng thông báo Agent. Không gửi khóa máy hoặc Auth Key.

15 bài portable đã chạy thành công tại môi trường Linux; 3 bài liên quan TOOL MIR chạy thêm UBSan thành công. Các kiểm thử Windows gồm CNG TCP loopback, truyền cây thư mục bằng hàm production và đổi thư mục thật, archive/rollback filesystem, protocol/persistence, cài sạch và cài đè; đã thêm vào CI nhưng chưa chạy Windows tại đây. Xem TESTING.md. Không khẳng định V4.4 đã đồng bộ thành công trên Windows trước khi CI và máy thử nghiệm xác nhận.


---

## Tài liệu gốc: HUONG-DAN-V4.5.md

# MANAGERMIR4v4.5 Official — UPDATE GAME MIR4 + VRAM ERROR

Nền: MANAGERMIR4v4.4 (đã được người dùng xác nhận đồng bộ TOOL MIR hoạt động). Module cập nhật game độc lập, dựa trên MIR4 Update Test Hotfix 3 đã được thử trên game tiếng Anh. Chưa kiểm thử tích hợp trên Windows.

## BUILD
Tạo repo Private `MANAGERMIR4v4.5`, giải nén toàn bộ ZIP vào gốc (CMakeLists.txt, .github/workflows/build.yml, src, assets, installer, scripts, tests...). Chạy Build Windows All In One x64 trên nhánh chứa mã nguồn mới. CI chạy CTest, đóng gói hai Setup và smoke test cài sạch LAN-only / cài đè Master. Tải Artifact `MANAGERMIR4v4.5-Official-All-In-One-x64` khi thành công. Cài `PhamHung-Master-Setup.exe` và `PhamHung-Agent-Setup.exe`. Không gửi khóa riêng, không cần Python/PowerShell khi sử dụng.

## Sử dụng
1. Agent: bấm Chọn Launcher, chọn đúng file chính thức `C:\Wemade\Mir4Global\Mir4Launcher\Mir4Launcher.exe` (không chọn thư mục). Xác nhận cho phép Master đã liên kết thực hiện cập nhật. Đường dẫn được lưu riêng, không đổi đường dẫn EXE XT/TINKER/Mir4 cũ.
2. Master: chọn máy online, chuột phải → UPDATE GAME MIR4, xác nhận. Nên thử trên một máy riêng. Đảm bảo Windows đã đăng nhập, desktop không bị khóa, không sử dụng chuột khi helper đang thao tác, đủ dung lượng đĩa và mạng ổn định.
3. Agent lưu trạng thái giữ dừng trước khi tắt auto XT/TINKER/Mir4; dùng logic đóng ứng dụng V4.4, kiểm tra đã thoát an toàn. Nếu đóng thất bại, không khởi động helper. Helper chạy ẩn console; chỉ dùng UI Automation ở Launcher, ưu tiên Game Start số 1 nếu đã sẵn sàng; tự bỏ qua các bước trước khi phát hiện trạng thái sau. Không tải từ nguồn không chính thức.
4. Mir4G[1]: chỉ cửa sổ đúng đường dẫn tiến trình đã xác minh trong cùng tài khoản/session. Đưa về (0,0) kích thước ngoài 811×475. Kiểm tra foreground/hình ảnh trước khi dùng chuột; nhận diện Start game và đúng bảng xác nhận bản vá (OCR hoặc OCR nội dung + bố cục nút). Không tự bấm OK chung trên mọi thông báo.
5. Hoàn tất: màn hình đăng nhập/chọn server có dấu hiệu rõ ràng, hoặc điều kiện tiến độ ổn định qua 3 lần đọc. Không dùng riêng 100% của Launcher. Khi thành công, dừng thao tác, đóng Mir4G[1] đã xác minh (WM_CLOSE, sau đó kết thúc tiến trình nếu cần) và Launcher đúng cài đặt; helper thoát. Agent báo kết quả, giữ trạng thái dừng và tiếp tục kết nối Master. Không đăng nhập, không tự mở XT/TINKER, không mở slot 2. Nếu không đóng được hết, báo lỗi riêng. Nếu cập nhật thất bại, giữ trạng thái dừng để kiểm tra, không tự đóng game đang tải dở.
6. Master gửi Bắt đầu tự động XT/TINKER/cả hai khi muốn tiếp tục. Chỉ lệnh Master mới giải phóng trạng thái giữ dừng; UPDATE TOOL MIR bị chặn khi đang giữ dừng vì chức năng đó có thể bật lại auto. VPN/heartbeat vẫn hoạt động. Trạng thái giữ dừng vẫn còn sau khi reboot. Không có lệnh tự động khôi phục ưu tiên CPU hoặc giải phóng RAM.

## Ngôn ngữ / OCR
Hỗ trợ nhãn tiếng Anh và tiếng Trung giản thể trong policy; bản tiếng Trung chưa được chạy trên game thật. UI Automation không cần OCR. Game cần Windows OCR en-US hoặc zh-Hans; nếu thiếu zh-Hans, các màn tiếng Trung có thể không đọc được. Windows Settings → Time & Language → Language & region (Windows 10: Language) → Add a language → Chinese (Simplified, China) → Language options → cài Basic typing/OCR nếu có. Không đổi ngôn ngữ hiển thị Windows nếu không muốn. Bộ cài không tự tải gói OCR. Helper báo ngôn ngữ thiếu trong log; nếu không có engine nào thì dừng. Không đảm bảo chạy qua màn hình khóa, desktop khác, hộp thoại chưa biết hoặc foreground bị chặn. Cấu trúc thư mục game dự kiến Mir4Launcher và Mir4Client cùng cấp trong Mir4Global.

## Lỗi / kiểm tra
Xem cột Kết quả lệnh Master, thông báo Agent, `C:\Program Files\PhamHung Link\MIR4-Game-Update.txt` (mở bằng Notepad). Log ghi đè mỗi lần chạy. Lỗi/no OCR/không đóng được game/launcher có trạng thái riêng. Không tự xóa file dữ liệu game. Nếu màn hình xuất hiện thông báo chưa nhận diện, cần ảnh rõ nội dung và nút; không tự động bấm bỏ qua mọi thông báo.

## Giới hạn kiểm thử
Portable C/C++ đã kiểm thử logic, không phải kiểm thử trực tiếp Windows. Cần BUILD MSVC, cài sạch/cài đè, kiểm tra đồng bộ TOOL MIR hồi quy, thử game tiếng Anh và Trung, Launcher không cần update, popup tải bản vá, mất foreground, hoàn tất và giữ dừng sau reboot. Sao lưu bộ cài V4.4 trước triển khai.

## Tự xử lý lỗi VRAM (mới, Agent)
- Mặc định hoạt động khi Agent ở chế độ quản lý bình thường, quét theo timer 2 giây; không chạy khi UPDATE GAME, UPDATE TOOL MIR, đóng ứng dụng, lệnh nguồn hoặc giữ dừng chờ Master. Không có nút mới cần bật.
- Nhận diện hộp thoại Win32 `#32770` tiêu đề Error/错误/錯誤 với nội dung bắt đầu `Out of video memory trying to allocate a texture` và kết thúc `Exiting...`. Chỉ chấp nhận một nút IDOK loại pushbutton, có nhãn OK/确定/确认/確定/確認. Không cần OCR cho bảng lỗi này. Nội dung lỗi hoàn toàn bằng tiếng Trung chưa có mẫu xác thực, không tự suy đoán.
- Kiểm tra PID, thời điểm tạo tiến trình, cùng tài khoản/session, tên EXE game đã biết và đường dẫn đã xác minh (game đã liên kết, hồ sơ, đường dẫn chuẩn Wemade, cạnh Launcher đã chọn hoặc game đã nhận diện an toàn). Từ chối hộp thoại không xác minh được.
- Xác nhận hai lần; gửi BM_CLICK không dùng chuột; nếu cùng hộp thoại vẫn còn sau tối thiểu 4 giây và xác minh lại thành công, thử WM_COMMAND/IDOK đúng nút một lần. Không lặp vô hạn. Theo dõi riêng từng hộp thoại (tối đa 128 đang theo dõi, kiểm tra tối đa 12/lượt, thời hạn đọc danh nghĩa 400ms).
- Agent ghi thông báo đã gửi OK; giá trị chẩn đoán cuối nằm ở HKLM\Software\PhamHungLink\Agent, LastVram45. Không báo đã cứu game hoặc đã tăng VRAM; tiến trình lỗi có thể thoát theo thiết kế của game. Không kill game, không mở lại XT/TINKER/Mir4, không đổi trạng thái auto. Các tool đang bật có thể phục hồi phiên game theo cơ chế riêng của chúng. Chưa thêm bộ đếm VRAM lên Master để giữ nguyên giao thức V4.5.
- Windows thực tế chưa kiểm thử. Nếu hộp thoại không được đóng, gửi ảnh rõ và thông tin đường dẫn EXE/PID; không tắt các biện pháp xác minh.

## Official Hotfix 2 – khởi chạy Launcher khi chưa cài đủ game

- Nền chính xác V4.5 Official Hotfix 1, giữ ID 154 cho Chọn Launcher và 153 cho quyền UPDATE TOOL MIR.
- Không còn bắt buộc `Mir4G.exe` tồn tại trước khi chạy Launcher. Launcher chính thức có thể cài/tải client trước. Vẫn xác minh đúng tiến trình/đường dẫn khi game xuất hiện. Đường dẫn client hiện hữu là thư mục/reparse point hoặc lỗi truy cập sẽ bị từ chối.
- Agent đã được cấp quyền Administrator từ bộ cài hoặc tác vụ Windows đã được người quản trị chấp thuận. Helper yêu cầu cùng quyền và kiểm tra token của nó lẫn Agent. Launcher mới dùng CreateProcessW trong ngữ cảnh quyền này. Không tắt UAC, không chỉnh Registry UAC, không bỏ qua yêu cầu cấp quyền; nếu Launcher cũ không xác minh được hoặc chưa nâng quyền, đóng Launcher đó bình thường rồi gửi lại lệnh.
- Log `C:\Program Files\PhamHung Link\MIR4-Game-Update.txt` ghi từ đầu helper, gồm đường dẫn Launcher/client, kiểm tra quyền và lỗi Win32 CreateProcessW. Mã 1 = Launcher không hợp lệ; 21 = tham số; 22 = xác minh Agent; 23 = thiếu quyền admin; 24 = đường dẫn client không an toàn hoặc không truy cập được; 5 = không khởi chạy được Launcher (xem Win32 error trong log). Nếu không có log, kiểm tra thông báo Agent về khởi chạy helper hoặc mutex.
- Chỉ cần cài đè bộ Agent Hotfix 2 (bao gồm helper mới); Master V4.5 Official/Hotfix 1 tương thích. Không xóa cấu hình/khóa; có thể gửi lại UPDATE GAME khi Agent đang giữ dừng do lỗi cũ. Artifact: `MANAGERMIR4v4.5-Official-Hotfix2-All-In-One-x64`.
- Cài thử trên một máy chưa tải đủ client, rồi thử máy đã có game. Kiểm tra log ghi `Agent and helper administrator tokens verified` và `Launcher started with approved administrator context`, trạng thái hoàn tất/đóng Launcher/game/helper và giữ dừng. Nếu lỗi mới, gửi log (không gửi khóa riêng máy con). Chưa kiểm chứng Windows thực tế.

## Official Hotfix 3 – theo dõi giai đoạn và dừng UPDATE GAME
- Cài đè **cả Master và Agent** (Agent Setup chứa helper mới); không đổi khóa hoặc cấu hình. Artifact `MANAGERMIR4v4.5-Official-Hotfix3-All-In-One-x64`.
- Cột Kết quả lệnh: kiểm tra/mở Launcher → đang UPDATE Launcher → mở Mir4G[1]/xác nhận tải → đang tải dữ liệu game → hoàn tất hoặc gián đoạn. Nếu mất mạng, Master chỉ báo mất kết nối/chưa rõ kết quả.
- Nếu Launcher từng xuất hiện rồi mất khoảng 15 giây, helper báo gián đoạn; cho tối đa 90 giây để Launcher xuất hiện lần đầu hoặc game xuất hiện sau Invoke. Nếu cửa sổ Mir4G[1] đã nhận diện biến mất/đổi, helper dừng. Nếu helper không cập nhật heartbeat 120 giây, Agent cố kết thúc helper và báo gián đoạn. Không tự thử lại hoặc tự bật XT/TINKER.
- Chọn một hoặc nhiều máy online → chuột phải → **DỪNG UPDATE GAME MIR4** → xác nhận. Có thể dừng cả khi đang đóng XT/TINKER/Mir4G, đang cập nhật Launcher, đang tải game hoặc đang giữ dừng vì lỗi. Không cần chờ 100%. Lệnh dừng thay thế lệnh UPDATE GAME đang chờ của cùng máy, không thay thế lệnh khác.
- Agent giữ trạng thái tắt tự động, gửi yêu cầu dừng qua mapping riêng tới helper. Sau 20 giây không thoát, thử kết thúc đúng helper đã tạo. Sau khi helper đã thoát, chạy helper chỉ đóng Launcher và các cửa sổ Mir4G[1] được xác minh đúng đường dẫn cài đặt, tài khoản và session; không dùng chuột. Chỉ báo đã dừng khi xác nhận helper dọn dẹp thành công; nếu còn tiến trình không xác minh được hoặc lỗi quyền thì báo lỗi đóng cửa sổ. Helper dọn dẹp có giới hạn 90 giây. Không kill tiến trình chỉ dựa vào tên, không đóng CMD không liên quan.
- Sau khi dừng/hoàn tất/gián đoạn, Agent giữ kết nối và chờ lệnh Master; không tự mở lại XT/TINKER. Có thể gửi UPDATE GAME lại hoặc Bắt đầu tự động theo ý người quản lý. Việc dừng khi đang ghi bản vá có thể khiến Launcher cần kiểm tra/tải lại dữ liệu ở lần sau.
- Giao thức G46 thương lượng trạng thái mở rộng và lệnh dừng, vẫn giữ kích thước gói/HMAC. Master mới với Agent cũ vẫn có thể kết nối và dùng các chức năng cũ nhưng không điều khiển UPDATE GAME qua giao thức mới; cần nâng cấp cả hai đầu. Agent mới với Master Hotfix 2 chỉ báo trạng thái game theo giao thức cũ, không có lệnh dừng mới.
- Log: `C:\Program Files\PhamHung Link\MIR4-Game-Update.txt` (dọn dẹp sau lệnh dừng ghi nối tiếp). Mã 25: mất Launcher/chờ game quá hạn; 26: helper không phản hồi hoặc không xác nhận hoàn tất. Kiểm tra log nếu báo lỗi/gián đoạn.


---

## Tài liệu gốc: HUONG-DAN-V4.6.md

# MANAGERMIR4 V4.6 — PhamHung Link 4.6.0

Nền chính xác: `MANAGERMIR4v4.5-Official-Hotfix3.zip` do người dùng cung cấp. Sửa riêng UPDATE TOOL MIR, giữ UPDATE GAME MIR4, DỪNG UPDATE GAME, VRAM watcher, VPN, CPU/RAM, nhận diện tiến trình và quyền bảo mật hiện tại. Chưa sửa VRAM vì chưa có log chẩn đoán thực tế.

## 1. Sửa lỗi đồng bộ trùng tên

Đọc mã Hotfix 3: Master vốn gửi toàn bộ cây nguồn, Agent nhận vào staging mới, merge chỉ file cục bộ không có trong staging và swap từng mục cấp gốc. Không thấy nhánh bỏ qua file nguồn theo tên. Nhưng trước đây Agent không kiểm SHA-256 file cuối trong Apps, cũng không buộc EXE đang cấu hình nằm trong nguồn. Không có log thực tế nên chưa xác định chính xác nguyên nhân máy chạy bản cũ.

V4.6 giữ truyền đầy đủ, kể cả file trùng tên/kích thước/ngày sửa đổi; không tối ưu delta ở bản này. Master tính SHA-256 trên chính byte đọc từ file nguồn, gửi digest bằng frame xác thực AES-GCM. Agent lưu manifest trong RAM, merge local-only, kiểm tra nội dung staging, kiểm tra EXE đã cấu hình và EXE đã nhận diện (nếu có), đổi tên giao dịch có backup, kiểm tra từng file/dir nguồn trong Apps, rồi mới ghi DONE và bật AUTO. File trùng tên luôn lấy nội dung nguồn, kể cả config trùng tên. File chỉ có máy con được giữ. Không xóa toàn bộ Apps, không gửi lệnh đóng game. Hộp thoại Master vẫn cảnh báo ghi đè cấu hình.

Nếu sai SHA-256, thiếu EXE đã cấu hình/nhận diện, lỗi quyền, file khóa, thiếu dữ liệu, ngắt truyền hoặc lỗi swap: không báo thành công; giữ hoặc phục hồi bản cũ. Nếu giao dịch đã tạm dừng, AUTO XT/TINKER vẫn tắt đến khi người quản trị gửi lại update thành công hoặc chủ động bật lại. Nếu phục hồi không an toàn, giữ backup và khóa AUTO. Sau reboot có journal chưa dọn, phục hồi nhưng không tự bật AUTO, kể cả journal DONE cũ. Journal sạch thì giữ cấu hình AUTO đã lưu. Không tự đổi đường dẫn EXE.

Lưu ý: Cần chọn thư mục nguồn chứa đường dẫn tương đối chính xác của cả hai EXE đã cấu hình và EXE thực tế đã nhận diện (nếu khác launcher). Nếu muốn đổi tên thư mục/EXE hoặc nếu EXE đã nhận diện nằm ngoài cây Apps, V4.6 từ chối cập nhật thay vì chạy bản cũ. Cần xử lý cấu hình/nguồn trước khi thử lại. Máy chưa cấu hình EXE vẫn nhận dữ liệu và cần chọn EXE trước khi chạy. V4.6 xác minh nội dung file, không chứng minh nhà cung cấp phát hành đúng phiên bản, ứng dụng đăng nhập thành công, hoặc mọi plugin local-only tương thích. Không thay đổi nguồn trong khi có máy đang chờ/truyền.

## 2. BUILD và cài đè

1. Giải nén toàn bộ ZIP vào gốc repo (bao gồm `.github/workflows/build.yml`); có thể dùng repo Private `MANAGERMIR4v4.6`. Giữ bản Hotfix 3 và backup Apps của máy thử nghiệm.
2. GitHub Actions → `Build Windows All In One x64` → Run workflow. CI MSVC x64, CTest, Inno Setup, smoke test cài đặt. Chỉ triển khai khi workflow xanh.
3. Artifact `MANAGERMIR4v4.6-All-In-One-x64`: `PhamHung-Master-Setup.exe`, `PhamHung-Agent-Setup.exe`, `SHA256SUMS.txt` và hướng dẫn. Cài đè cả Master và Agent bằng tài khoản Windows đã dùng trước đó; không gỡ bản cũ hoặc xóa khóa/config. Không nâng cấp/hạ cấp khi giao dịch đang chạy hoặc cần phục hồi. Agent cũ vẫn có thể báo trạng thái/lệnh cũ theo khả năng, nhưng không đủ điều kiện UPDATE TOOL MIR mới (marker T46 / magic riêng). Phải cả hai đầu V4.6.
4. Chọn đúng thư mục nguồn: ví dụ `D:\TOOL MIR\XT\XT.exe` và `D:\TOOL MIR\TINKER\TINKER.exe` tương ứng `C:\Program Files\PhamHung Link\Apps\XT\XT.exe` và `...\Apps\TINKER\TINKER.exe`. Không thêm lớp TOOL MIR ở đích. Nếu tên thư mục nguồn khác tên thư mục EXE đang chạy, V4.6 báo thiếu EXE. Không đưa cấu hình riêng của máy con vào nguồn nếu không muốn ghi đè. Giữ các file riêng chỉ có ở máy con.
5. Trên một máy thử, cho phép UPDATE TOOL MIR, chọn lệnh từ Master, kiểm tra trạng thái SHA-256 khớp N/N file. Kiểm tra XT/TINKER mở đúng đường dẫn thực tế và phiên bản, MIR4 giữ nguyên. Nếu lỗi SHA-256 hoặc thiếu EXE, xem thông báo Agent (có đường dẫn lỗi), không bật AUTO trước khi kiểm tra.

## 3. Kiểm tra bằng PowerShell (chỉ để xác nhận độc lập)

Trên Master, dùng `Get-FileHash -Algorithm SHA256 -LiteralPath 'D:\TOOL MIR\XT\XT.exe'` (thay đường dẫn thực tế). Trên Agent, chạy `Get-FileHash -Algorithm SHA256 -LiteralPath 'C:\Program Files\PhamHung Link\Apps\XT\XT.exe'`. So sánh Hash; lặp với TINKER.exe và DLL liên quan. Không cần PowerShell khi vận hành chức năng.

## 4. Kiểm thử và giới hạn

Xem cuối TESTING.md. Portable test chạy trong Linux; Windows CNG, TCP, NTFS, MSVC và game thực tế cần xác nhận bằng CI và một máy thử. Kiểm tra bản cập nhật chỉ có file trùng tên, cùng kích thước, nội dung khác; không có file mới, sau đó kiểm tra file khóa/mất mạng/rollback. Không triển khai hàng loạt trước khi thử. V4.6 vẫn có giới hạn nguồn 4 GiB/10.000 mục/128 mục cấp gốc, truyền tối đa hai máy cùng lúc; xác minh đọc lại dữ liệu hai lần nên có thể lâu hơn Hotfix 3. Không có cơ chế đồng bộ delta trong bản này.


---

## Tài liệu gốc: HUONG-DAN-V4.7.md

# MANAGERMIR4 V4.7 — Tách UPDATE TINKER / XT / Apps

Nền: đúng ZIP MANAGERMIR4v4.6 đã phát hành. Giữ kiểm tra SHA-256 và ghi đè file trùng tên, bảo toàn file chỉ có ở máy con. Không sửa UPDATE GAME, DỪNG UPDATE GAME, VPN, VRAM, CPU/RAM, nhận diện ứng dụng hoặc khóa liên kết. Sửa điều kiện tự động để tool không được chọn vẫn được giám sát và khởi động bình thường. Chức năng đóng tool sử dụng kiểm tra tiến trình an toàn trước đây; không gửi lệnh đóng MIR4.

## BUILD

Giải nén toàn bộ ZIP vào gốc repo, bao gồm `.github`. Actions → Build Windows All In One x64 → Run workflow. Sau khi BUILD và CTest thành công tải `MANAGERMIR4v4.7-All-In-One-x64`. Cài đè cả Master và Agent; giữ khóa và cấu hình cũ. Không cài đè khi đang UPDATE TOOL. Lưu bộ cài V4.6 và sao lưu Apps trước khi thử. V4.7 dùng capability T47 và frame phạm vi được xác thực, không thực hiện TOOL MIR giữa V4.6 và V4.7; báo cáo cơ bản vẫn tương thích.

## Chọn nguồn trên Master

Thanh menu TOOL MIR có ba nguồn riêng biệt, lưu qua lần mở lại:

- Chọn nguồn TINKER...: chọn thư mục chứa **nội dung gói TINKER**, không chọn thư mục cha chứa cả XT.
- Chọn nguồn XT...: tương tự cho XT.
- Chọn nguồn toàn bộ Apps...: thư mục chứa toàn bộ cây nội dung cần gửi vào Apps. Nút Chọn thư mục... phía trên bảng là nguồn Apps cũ.
- Xem thư mục nguồn hiện tại: xem cả ba đường dẫn. Không sửa nội dung nguồn hoặc đổi nguồn trong lúc đang cập nhật.

Chuột phải một hay nhiều máy online → UPDATE TINKER / UPDATE XT / UPDATE toàn bộ thư mục Apps → đọc phạm vi, đường dẫn nguồn và xác nhận. Agent phải đã cấp quyền UPDATE TOOL MIR và không ở trạng thái giữ dừng UPDATE GAME. Tối đa hai phiên truyền đồng thời như V4.6, mỗi máy một giao dịch.

## Phạm vi đích

Ví dụ Agent có cấu hình `C:\Program Files\PhamHung Link\Apps\XT2026\bin\XT.exe` và `C:\Program Files\PhamHung Link\Apps\Tinker\Tinker.exe`. Khi UPDATE XT, đích là `Apps\XT2026` (gói cấp một dưới Apps, giữ cả thư mục bin và các DLL bên ngoài bin); nguồn cần chứa `bin\XT.exe`. Khi UPDATE TINKER, đích là `Apps\Tinker`, nguồn cần chứa `Tinker.exe`. Tên thư mục nguồn không cần giống tên gói ở Agent. Nếu chọn toàn bộ Apps, nguồn phải có `XT2026\bin\XT.exe` và `Tinker\Tinker.exe` theo đường dẫn tương đối đang cấu hình.

Agent không nhận đường dẫn đích tùy ý từ Master. Nếu chưa cấu hình EXE, EXE nằm trực tiếp tại gốc Apps, hai tool dùng chung gói cấp một, hoặc game nằm trong gói đó, lệnh cập nhật riêng bị từ chối trước khi dừng tool. Kiểm tra đường dẫn đã nhận diện cũng như đường dẫn cấu hình. Chọn nguồn phải chứa đủ EXE đã cấu hình/nhận diện thuộc phạm vi. Nếu một gói đang có tiến trình không thể xác minh hoặc file trong gói đang bị khóa, vẫn có thể bị từ chối an toàn; không ép đóng mọi tiến trình hoặc bỏ qua lỗi khóa file.

## AUTO và dữ liệu

UPDATE TINKER chỉ tạm dừng, kiểm tra và đóng tiến trình TINKER đã xác minh; AUTO XT không đổi, các file XT ngoài phạm vi không đụng tới. UPDATE XT ngược lại. UPDATE toàn bộ Apps dừng cả XT và TINKER như V4.6. Không chủ động đóng MIR4. Nếu file trùng tên, luôn nhận và thay thế theo nguồn (kể cả file cấu hình); bỏ file tài khoản riêng khỏi nguồn nếu muốn giữ dữ liệu chỉ có ở máy con. Giữ file chỉ có ở máy con, không mirror xóa file thừa. Sau ghi đè phải xác minh SHA-256 tất cả file nguồn tại đích. Thành công bật AUTO tool được chọn (toàn bộ: bật cả hai), lỗi thông thường rollback và giữ AUTO tool được chọn tắt. Tool còn lại giữ nguyên ON/OFF kể cả khi Agent khởi động lại để phục hồi giao dịch. Nếu không thể xác minh hoặc phục hồi nhật ký/giao dịch, khóa AUTO của cả hai để bảo vệ dữ liệu, giữ backup và báo lỗi; không tự xóa bản sao.

`ToolJournal47` lưu phạm vi và tên gói đích, `ToolSync47` chứa staging/backup. Không xóa thư mục này khi có lỗi. Nhật ký cũ `ToolJournal43` còn giao dịch hoặc bản sao cũ không rõ trạng thái sẽ được giữ nguyên và yêu cầu phục hồi bằng phiên bản cũ trước khi nâng cấp. Không tự sửa Registry. Không cài xuống bản cũ khi giao dịch V4.7 còn dở.

## Kiểm thử

20/20 chương trình kiểm thử portable đã chạy trên Linux; 3 chương trình logic có UBSan PASS. Có test lifecycle dùng header production và I/O giả lập, bao gồm cả hai tool đang chạy, chỉ tool được chọn bị dừng, trạng thái AUTO của tool khác ON/OFF không đổi, rollback và phục hồi sau khởi động lại. Kiểm thử SHA-256 với OpenSSL được giữ nguyên. Windows CI đã đăng ký thêm `tool-sync-scoped-transfer-test`: truyền/ghi đè trong thư mục TINKER với file XT bị khóa độc quyền ở thư mục anh em, kiểm tra SHA-256, rollback, file XT nguyên vẹn. Bài test này dùng các hàm transfer/transaction thực nhưng chưa chạy tại đây; không thay thế kiểm thử Agent thật. Xem TESTING.md và tests/portable/V4.7-TEST-RESULTS.txt.

Thử trên một máy trước: XT chạy ngầm, UPDATE TINKER và kiểm tra XT không bị đóng, PID và AUTO giữ nguyên; làm ngược lại; thử nguồn chứa EXE cũ mới cùng tên/kích thước; thử cả Apps; thử lỗi file khóa ở chính gói đích; thử mất kết nối/khởi động lại khi đang cập nhật, sau đó kiểm tra trạng thái và backup. Chưa có Windows/MSVC runtime tại môi trường tạo mã nguồn, không tuyên bố đã BUILD hoặc chạy thực tế. VRAM giữ nguyên chờ log chẩn đoán.


---

## Tài liệu gốc: HUONG-DAN-V4.8.md

# MANAGERMIR4 V4.8 — Làm mới nhận diện XT/TINKER sau UPDATE

Nền: đúng MANAGERMIR4v4.7.zip. Giữ ba lệnh cập nhật riêng, giao thức T47, SHA-256, thư mục ToolSync47, nhật ký ToolJournal47, khóa và cấu hình. Không đổi logic UPDATE GAME, VRAM, VPN, CPU/RAM.

## BUILD và cài đặt

Giải nén toàn bộ ZIP (kể cả `.github`) vào repo `MANAGERMIR4v4.8`. Actions → Build Windows All In One x64 → Run workflow. Chỉ triển khai khi build MSVC, CTest và đóng gói thành công. Artifact `MANAGERMIR4v4.8-All-In-One-x64`. Cài đè cả Master và Agent để đồng nhất phiên bản (giao thức T47 không đổi; Master V4.7 vẫn tương thích, nhưng Agent V4.7 không có bản sửa nhận diện). Không cài đè khi đang UPDATE. Sao lưu Apps và bộ cài V4.7.

## Khác biệt V4.8

- Số phiên bản hiển thị trên tiêu đề không phải khóa nhận diện. V4.7 đã dùng đường dẫn EXE cấu hình và hồ sơ đường dẫn tiến trình thật, nhưng yêu cầu cả EXE cũ trong manifest và không làm mới hồ sơ sau đồng bộ.
- Khi cập nhật, EXE khởi động đã cấu hình vẫn phải nằm đúng đường dẫn tương đối trong nguồn. EXE tiến trình thật trước đó có thể đổi tên hoặc đường dẫn trong cùng gói đã bảo vệ; không bắt buộc nó còn trong nguồn. Hồ sơ nằm ngoài gói bị từ chối thay vì bỏ qua xác minh an toàn.
- Sau khi thay thế và kiểm tra SHA-256 tại đích, lưu DONE. Trước khi bật AUTO, kiểm tra lại đường dẫn/quyền EXE, làm mới hồ sơ của đúng tool được chọn, lưu quyền mở thử một lần và xóa pending cũ. Khi mở, Agent vẫn dùng EXE cấu hình, không tự chọn EXE ngẫu nhiên. Quét tiến trình, kiểm tra tài khoản/session, đường dẫn chuẩn, bằng chứng EXE chính xác hoặc job của launcher và ứng viên duy nhất, ít nhất 3 lần quan sát ổn định trong 6 giây. Sau xác nhận, lưu đường dẫn thực mới để quản lý tiếp. Nếu không đủ bằng chứng, chờ nhận diện thủ công, không mở liên tục.
- UPDATE XT chỉ làm mới XT, UPDATE TINKER chỉ làm mới TINKER, UPDATE Apps làm mới cả hai đã cấu hình. Nếu chưa cấu hình EXE, người dùng vẫn phải chọn EXE. Các file trùng tên được ghi đè, file chỉ có ở máy con được giữ lại theo V4.7.
- Nếu lỗi trước DONE: giữ/rollback file cũ, không làm mới nhận diện. Nếu lỗi lưu hồ sơ sau DONE: giữ giao dịch và backup, khóa AUTO cả hai để bảo vệ dữ liệu, báo lỗi phục hồi; file mới đã được xác minh và không tự rollback ở trạng thái DONE. Khi Agent khởi động lại với DONE chưa dọn, thử làm mới hồ sơ rồi giữ AUTO tool thuộc phạm vi tắt theo chính sách phục hồi V4.7. Không xóa ToolSync47 hoặc sửa Registry thủ công.

## Kiểm tra trên máy đã gặp lỗi

Sau khi cài V4.8, chạy lại UPDATE XT hoặc UPDATE TINKER với nguồn đúng, không chỉ cài đè rồi chờ. Nếu launcher đã đổi tên/đường dẫn, phải chọn EXE khởi động mới trong Agent trước khi tự động quản lý; V4.8 không đoán EXE thay thế. Nếu tool đang chạy mà không xác minh được để dừng, đóng đúng tool bằng tay trước khi thử lại. Nếu launcher tạo tiến trình ngoài job/gói, chạy hoàn toàn ngầm hoặc có nhiều ứng viên, vẫn có thể cần Nhận diện thủ công.

Thử XT v0.3.84 → v0.3.85 và TINKER, quan sát AUTO, PID, cửa sổ và phiên bản thực; đóng tool và kiểm tra Agent tự mở lại đúng một phiên. Kiểm tra khởi động lại Agent, giữ trạng thái tool còn lại, cập nhật cả Apps, thất bại SHA-256, nguồn thiếu launcher, hồ sơ ngoài gói, reboot trước/sau DONE. Không dùng máy hàng loạt trước khi thử một máy.

## Giới hạn kiểm thử

20/20 bài portable chạy trên Linux, 3/3 UBSan (app_profile_cycle_test, tool_sync_lifecycle_test, app_identity_test). Test gọi trực tiếp header hồ sơ và lifecycle production với I/O mô phỏng. SHA-256 test dùng OpenSSL thật. Không có Windows runtime/MSVC ở môi trường tạo mã nguồn; chưa chạy Agent/XT/TINKER thật, Win32 job/ACL/DPAPI và giao dịch NTFS/TCP. Xem TESTING.md và tests/portable/V4.8-TEST-RESULTS.txt.


---

## Tài liệu gốc: HUONG-DAN-V4.9.md

# MANAGERMIR4 V4.9.0 — UPDATE toàn bộ Apps (sao chép từng file)

Nền: chính ZIP MANAGERMIR4v4.8.zip. Cài đè cả Master và Agent; giao thức TOOL MIR T49 mới để Agent cũ không tự bật AUTO sau lệnh Apps mới. Các cấu hình và khóa liên kết giữ nguyên.

## UPDATE toàn bộ thư mục Apps
- Chọn thư mục nguồn Apps trên Master. Chép nội dung vào `C:\Program Files\PhamHung Link\Apps`, không thêm lớp thư mục nguồn. Không cần cấu hình XT/TINKER hay có thư mục XT/TINKER ở đích.
- Agent lưu AUTO XT = OFF và AUTO TINKER = OFF, thử đóng từng nhóm tiến trình đã xác minh độc lập. Không đóng Mir4G; nếu không đóng an toàn được một tool hoặc tiến trình phụ, tiếp tục sao chép và báo hoàn tất một phần. Không kết thúc nhầm tiến trình không xác minh được.
- Nhận cây nguồn vào staging được bảo vệ, xác minh SHA-256 trước khi sửa đích. Tạo thư mục còn thiếu, ghi đè từng file trùng tên kể cả cấu hình, chép file mới. File khóa, xung đột file/thư mục, đường dẫn không an toàn, lỗi quyền hoặc ghi đè thất bại: bỏ qua và tiếp tục. Không sao lưu file gốc, không rollback, không xóa file chỉ có ở máy con. Một file có thể đã được ghi đè nhưng không xác minh lại được; được tính vào nhóm bỏ qua/chưa xác minh.
- Kết thúc: không tự bật AUTO, cả khi thành công, một phần, lỗi hay khởi động lại Agent. Chờ lệnh START từ Master; thao tác Bắt đầu thủ công trên Agent vẫn được phép như trước. Sau khi kiểm tra kết quả, có thể dùng Bắt đầu tự động cả hai trên Master. Nếu EXE khởi động đổi tên hoặc đường dẫn, chọn lại EXE/nhận diện nếu cần. Không làm mới hồ sơ một cách mù quáng trong chế độ sao chép một phần.
- Master phân biệt chép xong, hoàn tất một phần, lỗi nhận/xác minh. Agent hiển thị tổng số mục (file và thư mục) đã chép/xác minh và số mục bỏ qua/chưa xác minh. Mất kết nối trước khi nhận toàn bộ cây nguồn thì chưa ghi đè; nếu bị gián đoạn khi đang áp dụng, các file đã ghi đè vẫn giữ phiên bản mới. Không khôi phục tự động.
- Không bỏ kiểm tra xác thực Master, quyền đã cho phép, ACL thư mục gốc/cha, chặn traversal, junction/symlink/hardlink, tên EXE game/Agent bị cấm và giới hạn giao thức hiện có. Chỉ nhận thư mục nguồn tin cậy. Apps gốc do installer tạo, phải hợp lệ và được bảo vệ; thư mục con XT/TINKER không cần có trước.
- UPDATE XT / UPDATE TINKER riêng giữ nguyên giao dịch SHA-256, rollback và tự làm mới nhận diện V4.8. Chúng chỉ dừng/bật tool tương ứng.

## BUILD
Upload toàn bộ thư mục mã nguồn vào repo private, bao gồm `.github/workflows/build.yml`. Actions > Build Windows All In One x64 > Run workflow. Artifact `MANAGERMIR4v4.9-All-In-One-x64`. Cài đè cả Master và Agent trên một máy thử trước khi triển khai. Không nâng cấp giữa giao dịch TOOL MIR; giữ bộ cài V4.8 dự phòng.

## Kiểm thử
20/20 chương trình test portable đã chạy trên Linux (GCC/G++ và OpenSSL), 3/3 kiểm tra UBSan. Thêm ca actual copy worker với I/O Win32 mô phỏng và SHA-256 thật, file trùng tên/kích thước, file khóa, tạo thư mục, giữ file riêng, hủy và giữ AUTO tắt. CTest trên Windows có ca thực tế với file khóa độc quyền, ghi đè file cùng kích thước và tạo thư mục. Chưa BUILD MSVC hoặc chạy Windows thực tế tại đây. Xem TESTING.md.


---

## Tài liệu gốc: HUONG-DAN-V5.0.md

# MANAGERMIR4 V5.0.0 — VPN Auth Key trong Master + Agent

Nền chính xác: MANAGERMIR4v4.9.zip (người dùng xác nhận UPDATE Apps hoạt động hiệu quả). Không chỉnh logic UPDATE XT/TINKER/Apps, UPDATE GAME, VRAM, nhận diện ứng dụng, CPU/RAM, pairing, giao thức truyền file, DPAPI Config. Chưa sửa lỗi đóng VRAM vì chưa có dữ liệu popup thực tế.

## Build và nâng cấp
- Repo `MANAGERMIR4v5.0`, giải nén ZIP, upload toàn bộ thư mục gốc gồm `.github/workflows/build.yml`, CMakeLists.txt, src, assets, installer, tests, scripts.
- Actions → `Build Windows All In One x64` → Run workflow. Chỉ triển khai sau khi compile, CTest, đóng gói và smoke test đều thành công.
- Artifact `MANAGERMIR4v5.0-All-In-One-x64` gồm hai Setup EXE. Cài đè Master/Agent, cùng tài khoản Windows, giữ nguyên khóa liên kết, thư mục Apps và cấu hình. Không gỡ Tailscale hoặc xóa Registry. Giữ bộ cài V4.9 để dự phòng.

## Chỉ dùng LAN
- Không còn trang nhập Auth Key trong Setup. Setup vẫn cho chọn cài Tailscale nếu chưa có (mặc định được chọn) hoặc bỏ chọn nếu thực sự không cần cài VPN. `/LANONLY=1` như cũ để bỏ qua cài/cấu hình Tailscale.
- Trong ứng dụng, để trống `Auth Key VPN`. Agent chỉ cần IP LAN Master và khóa riêng máy con; để trống IP VPN Master nếu muốn cấu hình liên kết chỉ qua LAN.
- Một VPN đã đăng nhập từ trước không bị tắt/đăng xuất khi ô KEY để trống. Master vẫn nghe LAN/VPN theo cơ chế V4.9. Nếu cần ngắt VPN cũ trên máy, dùng client Tailscale chính thức (chỉ khi không làm mất đường điều khiển). Đây không phải công tắc tắt toàn bộ VPN Windows.

## Dùng VPN + LAN
1. Đảm bảo Tailscale đã được cài từ bộ cài đi kèm hoặc client chính thức. Nếu bỏ cài VPN ở Setup, cần cài Tailscale trước khi bấm áp dụng.
2. Trong cửa sổ Master hoặc Agent, nhập Auth Key Tailscale (`tskey-auth-...`) vào ô `Auth Key VPN`; ký tự hiển thị là `*`. Không nhập khóa liên kết riêng máy con tại đây.
3. Bấm `Áp dụng KEY`. Thao tác xác thực bắt đầu ngay trên luồng riêng, không cần CMD, cài lại hoặc restart ứng dụng. Ô KEY được xóa và nút tạm khóa khi đang xử lý. Nếu service đang dừng, thử StartService (không đổi service startup policy, không tự bật nếu Disabled). Dùng Tailscale CLI đã cài và `--unattended --accept-dns=false --timeout=45s`, không reset, không force-reauth, không tự logout, không tự restart service. Hành động phục hồi VPN cũ và lần áp dụng KEY dùng chung mutex.
4. Kết quả hiện ở dòng dưới KEY: có IPv4, chưa đăng nhập, chưa cài VPN, service lỗi, NoState, chờ phê duyệt hoặc chưa xác thực. Chỉ báo có VPN khi đọc được trạng thái Running và IPv4 CGNAT hợp lệ. Không khẳng định kết nối Master đã thành công nếu chỉ có IP. Có thể mất vài giây đến hơn một phút tùy khởi tạo/timeout; không đảm bảo KEY hợp lệ sẽ sửa được lỗi driver/mạng.
5. Master đọc lại IP và yêu cầu kiểm tra lại Firewall. Agent yêu cầu kiểm tra VPN; mạng worker V4.9 vẫn tự kết nối theo IP đã cấu hình. Điền đúng IP VPN của Master nếu chưa có hoặc đã đổi, rồi bấm Liên kết LAN / VPN với khóa riêng máy con cũ. Không tự sửa IP Master hoặc khóa riêng.
6. Nếu thiết bị đã ở trạng thái Running và có IP, V5.0 báo VPN đã kết nối và giữ nguyên profile; không dùng Auth Key mới để ép đổi tài khoản/mạng. Nếu muốn đổi mạng, thực hiện qua client chính thức có chủ đích. Tailscale tự giữ thông tin đăng nhập của nó, ô Auth Key ứng dụng không tự điền lại sau restart.

## Bảo mật
- Không ghi Auth Key vào Registry/Config/log PhamHung, không đưa key thật vào command line, chỉ truyền đường dẫn file tạm cho CLI (`--auth-key=file:...`).
- File plaintext tạm được tạo với tên ngẫu nhiên độc quyền trong thư mục cài đặt đã bảo vệ `C:\Program Files\PhamHung Link\vpn-enroll-*.tmp`, DACL chỉ Administrators/SYSTEM. File được xóa sau lệnh, kể cả khi lỗi/hủy thông thường. Bộ đệm key của worker được xóa khi hoàn tất. Không bảo đảm chống đọc bởi Administrator/malware, không bảo đảm xóa tuyệt đối nếu mất điện/kill tiến trình hoặc lỗi filesystem. Nếu còn file tạm sau sự cố, đóng cả Master/Agent, thu hồi KEY liên quan rồi xóa đúng file tạm; không xóa các file khác. Không gửi file tạm/ảnh chứa key thật. Ưu tiên key một lần và thời hạn ngắn.
- Nếu mất VPN khi đang điều khiển từ xa, dùng LAN/đường điều khiển dự phòng trước khi thao tác. Quyền admin đã cấp như V4.9.

## Kiểm thử
21/21 chương trình test portable tại Linux; test mới về 16 định dạng key và 19 trạng thái VPN. Kiểm tra UBSan test mới. Chưa có Windows SDK/MSVC hoặc Tailscale Windows thật trong môi trường kiểm thử cục bộ. Windows CI và thử thực tế theo TESTING.md trước khi triển khai hàng loạt. Không coi portable PASS là xác nhận xác thực thành công trên Windows.

## V5.0.1 – Hotfix BUILD MSVC

- GitHub Actions run 47482132921, job 145555288763: Master và Agent lỗi LNK2019 `_countof` trong `vk_apply`, tiếp theo LNK1120. Cảnh báo C4996/C4459 không phải nguyên nhân của lần build này.
- Thay `_countof` trong module giao diện KEY và VPN recovery bằng kích thước mảng tính bằng `sizeof`; không thay đổi luồng xác thực, điều kiện, tính năng hoặc giao thức. Phiên bản 5.0.1, artifact `MANAGERMIR4v5.0.1-All-In-One-x64`.
- Thêm `vpn-key-ui-mock-test` dùng header sản xuất, cố tình không cho dùng `_countof`. Kiểm tra che KEY, giới hạn độ dài, từ chối KEY sai, áp dụng KEY giả, chống gửi trùng, cập nhật kết quả, xóa KEY, lỗi tạo luồng.
- Kiểm thử Linux cục bộ: 22/22 executable PASS; UBSan UI mock PASS. Không có MSVC/Windows runtime tại môi trường này; cần chạy lại toàn bộ CI trước khi triển khai.
- Upload toàn bộ source ZIP lên repo đang dùng, chạy lại workflow trên commit mới (không rerun commit 5.0.0 cũ). Cài thử cả Master/Agent nếu CI xanh. V4.9 vẫn là nền đã xác nhận hoạt động thực tế.


---

## Tài liệu gốc: HUONG-DAN-V5.1.md

# MANAGERMIR4 V5.1.0 – VRAM English/Chinese + bộ đếm trên Master

Nền: ZIP MANAGERMIR4v5.0.1-Hotfix (bao gồm sửa LNK2019 `_countof`). Giữ nguyên logic VPN nhập Auth Key, UPDATE XT/TINKER riêng, UPDATE Apps kiểu chép/ghi đè/bỏ qua và giữ AUTO OFF, cập nhật game, quản lý ứng dụng và CPU/RAM.

## BUILD / nâng cấp
- Upload toàn bộ mã nguồn (kể cả `.github/workflows/build.yml`) vào repo, chạy **Build Windows All In One x64**. Artifact `MANAGERMIR4v5.1.0-All-In-One-x64` chứa hai Setup. Cài đè Master và Agent khi không có lệnh cập nhật đang chạy. Không đổi khóa liên kết, nguồn file, cấu hình cũ hoặc đăng nhập Tailscale. Không cần nhập lại Auth Key nếu VPN đã kết nối.
- V5.1 dùng marker T51 thay T49 để thương lượng gói báo cáo VRAM HMAC riêng, không thay đổi độ dài nonce hoặc frame truyền TOOL MIR. Master V5.1 vẫn nhận heartbeat của Agent cũ nhưng không cho UPDATE TOOL MIR trên Agent cũ (hiện `--` ở cột VRAM). Agent V5.1 kết nối Master T49 cũ theo giao thức trước, chưa hiển thị số đếm. Các lệnh quản lý và game có kiểm tra capability hiện có. Cần nâng cả hai lên V5.1 để có mọi tính năng. Nếu phải cập nhật theo đợt, thử một cặp máy trước, chưa dùng UPDATE TOOL MIR từ Master mới cho Agent cũ.

## Agent tự đóng popup VRAM
- Chỉ xử lý hộp thoại Win32 `#32770`, tiêu đề Error/错误/錯誤 và nội dung fatal bắt đầu `Out of video memory trying to allocate a texture` kết thúc `Exiting...`. Nhãn OK, &OK, 确定, 确认, 確定, 確認. Nội dung lỗi hoàn toàn tiếng Trung chưa có mẫu thực tế để hỗ trợ.
- Duy trì xác minh PID/thời điểm tạo tiến trình, đường dẫn EXE thật, tài khoản và session, không nhận diện chỉ dựa vào tên cửa sổ. Hỗ trợ Mir4G đánh số và MirMobile-Win64-Shipping.exe trong đường dẫn client chuẩn; đường dẫn Launcher đã chọn hoặc hồ sơ/scan xác minh cũng được chấp nhận theo logic cũ. Không xử lý popup của phần mềm khác. Nếu hộp thoại không thể xác minh thì bỏ qua.
- Hai lượt xác minh ổn định, sau đó gửi WM_COMMAND/IDOK vào chính popup (ưu tiên cho hộp thoại chuẩn kể cả ở nền). Nếu nút OK mang ID dương khác (không phải Cancel), thử BM_CLICK trước. Nếu sau tối thiểu 4 giây vẫn còn popup và kiểm tra lại hợp lệ, thử phương thức còn lại, rồi sau tối thiểu 4 giây thử WM_CLOSE vào đúng popup. Tối đa 3 lần gửi cho một danh tính popup, không chiếm chuột, không kill tiến trình, không mở lại game/tool. Giữ nguyên các điều kiện khóa thao tác trong update/hold/đóng chương trình/lệnh nguồn.
- Quét 2 giây như cũ, mỗi lượt tối đa 12 ứng viên, giới hạn thời gian đọc danh nghĩa 400 ms; tối đa 128 danh tính đang theo dõi. Không OCR, không chụp ảnh trong Agent.

## Bộ đếm trên Master
- Cột mới `Số lần đã đóng lỗi VRAM` ở cuối bảng, kéo đổi vị trí như các cột khác. Bố cục 13 cột cũ được chuyển sang 14 cột, giữ bản ghi Columns41 cũ.
- Agent V5.1 bắt đầu từ 0 và cộng dồn qua các lần chạy (lưu DPAPI `VramClosed51` tại HKLM\\Software\\PhamHungLink\\Agent). Không hồi tố số lỗi ở bản cũ. Khi cùng HWND đã biến mất trong 12 giây sau khi Windows chấp nhận lệnh gửi và Agent đang ở chế độ quản lý bình thường, tăng đúng một lần; không tăng vì chỉ gửi message, cửa sổ ẩn, gửi thất bại, quá hạn hoặc bị hold. Master nhận giá trị tổng đã ký HMAC, không tự cộng thêm theo mỗi heartbeat. `--` nếu offline, Agent cũ hoặc không đọc được bộ đếm. Lỗi ghi Registry giữ số đếm trong RAM và thử lưu lại; nếu tắt/mất điện trước khi lưu thành công có thể mất phần tăng gần nhất.
- Đây là số lần xác nhận popup biến mất sau khi Agent gửi thao tác, không phải chứng minh chính Agent là nguyên nhân duy nhất (ví dụ người dùng tự đóng ngay sau đó). Không đo số lần game hết VRAM thực sự, không khẳng định VRAM đã được giải phóng. Các popup biến mất trước khi phát hiện hoặc trước khi gửi lệnh không được đếm.
- Registry `LastVram45` vẫn ghi sự kiện cuối: REJECT_BUTTON, REJECT_OWNER, POST_COMMAND, POST_CLICK, POST_CLOSE, POST_FAILED, NOT_CONFIRMED, CONFIRMED_CLOSED. Có giới hạn log từ chối 30 giây. Đọc bằng `reg query HKLM\\SOFTWARE\\PhamHungLink\\Agent /v LastVram45 /reg:64` (nếu cần kiểm tra /reg:32). Không ghi khóa VPN.

## Kiểm thử thực tế
- Cài thử Master + Agent trên một máy con trước. Giữ V5.0.1/V4.9 làm phương án quay lại. Kiểm tra IP LAN/VPN, nhận diện app và cả ba UPDATE trước khi triển khai nhiều máy.
- Khi MIR4 có popup thật, giữ VRAM Diagnostic Tool nếu cần, kiểm tra popup tiếng Anh/Trung, nhiều popup, popup ở nền và popup không liên quan. Kiểm tra bộ đếm tăng đúng số đã biến mất và vẫn giữ sau restart Agent. Trong UPDATE GAME, UPDATE Apps và lệnh đóng, kiểm tra watcher không thao tác.
- Nếu popup vẫn còn, gửi ảnh và `LastVram45`, hoặc log Diagnostic Tool. Không cố làm đầy VRAM để gây lỗi. Không xóa dữ liệu Registry hoặc thay đổi quyền Windows để ép đóng hộp thoại.
- Đã chạy kiểm thử portable GCC/G++/OpenSSL và UBSan. Mock Win32 không phải thử nghiệm trên MIR4/Windows thật. BUILD MSVC, CNG, installer, TCP thật và xác nhận popup thực tế chưa được chạy trong môi trường này.


---
# MANAGERMIR4 V5.2.0 – VRAM Recovery

## Nền và phạm vi
Nền chính xác ZIP MANAGERMIR4v5.1.zip. Không đổi logic UPDATE XT/TINKER/Apps, UPDATE GAME, nhận diện tool, VPN, khóa liên kết, CPU/RAM hay giao thức báo cáo VRAM. Bộ đếm cũ `VramClosed51` giữ nguyên; Master V5.1 tương thích với Agent V5.2. Khuyến nghị dùng cả hai bản V5.2 để đồng nhất phiên bản.

## Sửa VRAM
- Quét các cửa sổ Error/错误/錯誤, không còn bắt buộc class #32770. Đọc WM_GETTEXT có thời hạn, thử GetWindowText nếu cần. Hỗ trợ Static, Edit, RichEdit, text ghép, control con lồng nhau.
- Chỉ xác nhận lỗi cấp phát texture fatal có `Exiting` theo mẫu đã quan sát. Bắt buộc đúng một nút xác nhận native; OK/&OK/确定/确认/確定/確認. Với dialog chuẩn, cho phép một nút IDOK pushbutton trực tiếp nếu không đọc được nhãn và nhãn rỗng. Không bỏ qua nhãn Cancel đọc được.
- Vẫn kiểm tra PID, thời điểm tạo, cùng user/session, EXE chuẩn Mir4G hoặc MirMobile-Win64-Shipping và đường dẫn thật. Mở rộng phạm vi xác minh trong thư mục cài game C:\Wemade\Mir4Global hoặc thư mục game suy ra từ Launcher đã chọn. Không cần cửa sổ chính còn tồn tại nếu đường dẫn game đã được xác minh. Không nhận diện chỉ theo tên EXE hoặc title. Nếu game ở đường dẫn khác, dùng nhận diện game/Launcher đã xác minh.
- Sau hai lượt xác minh và kiểm tra lại trước mỗi thao tác, tối đa năm lần thử, cách nhau ít nhất 4 giây: WM_COMMAND với ID nút phù hợp (hoặc BM_CLICK trước khi ID khác chuẩn), BM_CLICK/WM_COMMAND còn lại, WM_CLOSE, SendMessageTimeout BM_CLICK (tối đa 60ms), WM_SYSCOMMAND SC_CLOSE. Nếu không có ID hợp lệ/nút không trực tiếp, dùng BM_CLICK thay cho WM_COMMAND. Không di chuyển chuột, không nhấn phím toàn hệ thống, không kill game. Không xử lý khi đang giữ dừng UPDATE GAME, giao dịch TOOL MIR, đóng app, lệnh nguồn hoặc chọn EXE. Không hỗ trợ UIA/OCR custom-drawn chưa xác minh trong bản này.
- Bộ đếm chỉ tăng khi HWND biến mất sau thao tác được Windows tiếp nhận trong thời hạn, không tăng khi chỉ bị ẩn. Đây là tương quan thời gian, không chứng minh tuyệt đối ai đóng popup. Giữ bộ đếm cũ khi cài đè.

## BUILD
Giải nén ZIP vào gốc repo MANAGERMIR4v5.2, bao gồm .github/workflows/build.yml và HUONG-DAN-V5.2.md. Tài liệu cũ và log kiểm thử cũ đã được gộp để thuận tiện upload; không xóa bài kiểm thử hoặc mã nguồn tính năng. Workflow Build Windows All In One x64, artifact MANAGERMIR4v5.2.0-All-In-One-x64. Kiểm tra preflight, MSVC, CTest, đóng gói và smoke test trước khi cài. Có thể cài đè riêng Agent trên máy thử khi Master đang là V5.1. Giữ bộ cài V5.1 dự phòng. Không cài đè giữa UPDATE TOOL/GAME.

## Khi còn lỗi VRAM
Giữ cửa sổ lỗi và chạy CMD Administrator:

```cmd
reg query HKLM\SOFTWARE\PhamHungLink\Agent /v VramScan52 /reg:64
reg query HKLM\SOFTWARE\PhamHungLink\Agent /v LastVram45 /reg:64
```

`VramScan52` ghi theo lượt đầu, khi thay đổi trạng thái cho phép quét và khoảng 30 giây/lần, kể cả không có lỗi. active=0 là đang bị điều kiện chặn, candidates là số cửa sổ Error, verified là số nhận diện thành công trong lượt có giới hạn, rejected là số lần kiểm tra bị từ chối (có thể gồm lần kiểm tra lại). OWNER_PATH/OWNER_EXE_NAME/OWNER_USER/OWNER_IMAGE_READ/... là lý do xác minh tiến trình. REJECT_BUTTON/REJECT_TEXT_READ là vấn đề control. `LastVram45` ghi thao tác hoặc lý do từ chối gần nhất, có giới hạn tần suất. Nếu không có giá trị mới, kiểm tra Agent V5.2 có đang chạy, có quyền ghi và không kẹt UI. Không gửi khóa riêng hoặc Auth Key.

## Kiểm thử
23/23 executable portable chạy thành công (GCC/G++), 4/4 UBSan. Bài mock chạy trực tiếp header production, nhưng API Win32 là mô phỏng; chưa có MSVC hoặc MIR4 thực tế trong môi trường này. Bản sửa chưa xác định được nguyên nhân gốc từ popup thực tế vì chưa nhận được vram.log; không bảo đảm đóng được mọi custom dialog hoặc tiến trình khác user/session. Cần thử 1 máy có popup thật, kể cả nhiều popup, nút tiếng Anh và Trung, kiểm tra bộ đếm Master; nếu chưa thành công gửi hai giá trị chẩn đoán và vram.log.


---

# MANAGERMIR4 V5.3.0 – XT residual processes

Nền: chính xác `MANAGERMIR4v5.2.zip`. Các thay đổi chỉ nhằm dọn tiến trình XT còn chạy ngầm, sửa chặn Job Object của XT và hiển thị trạng thái XT. Không đổi cấu trúc Config, khóa, giao thức báo cáo hoặc mã lệnh; không sửa module VRAM V5.2, TINKER, VPN, game updater, cơ chế truyền/ghi đè/sao lưu dữ liệu.

## XT tự mở lại

- Đặt toàn bộ XT vào **một thư mục gói riêng** trực thuộc `C:\Program Files\PhamHung Link\Apps`, không chứa TINKER, MIR4 hoặc phần mềm không liên quan. Chọn đúng EXE khởi động và dùng Nhận diện cửa sổ XT như trước. Agent giữ hồ sơ đã lưu nếu hợp lệ, không dùng số phiên bản cửa sổ làm khóa.
- Khi AUTO XT bật, không có lệnh giữ dừng hoặc giao dịch đang chạy: nếu còn tiến trình trong gói XT nhưng mất cửa sổ liên tục tối thiểu 30 giây, và đã qua ít nhất 45 giây từ lần mở/khởi tạo Agent, Agent thử dọn. Chỉ khi đã có hồ sơ XT được xác minh trong cùng gói. Không dọn khi cửa sổ còn hiển thị (kể cả thu nhỏ); các cửa sổ hiển thị khác, kể cả không có tiêu đề, cũng có thể khiến từ chối dọn.
- Kiểm tra thư mục gói riêng, đường dẫn EXE chuẩn, ACL, cùng tài khoản/session, PID và thời điểm tạo tiến trình, không trùng danh tính TINKER/MIR4. Dọn bằng handle tiến trình đã xác minh, không gửi WM_CLOSE từ cơ chế tự dọn, không kết thúc cả Job Object. TINKER, game và EXE ngoài gói không là đối tượng dọn. Không dùng tên EXE hoặc tiêu đề đơn thuần. Thư mục gói phải thực sự chỉ chứa ứng dụng XT; đây là ranh giới tin cậy do quản trị viên chọn.
- Nếu tất cả tiến trình đã thoát, Agent mới được mở lại sau hai lần xác nhận vắng mặt, với khoảng nghỉ tối thiểu 15 giây kể từ yêu cầu dọn. Nếu Job của XT chỉ còn các tiến trình game đã xác minh thì không chặn XT mở lại, kể cả khi không cho phép UPDATE TOOL MIR từ Master.
- Chỉ một lần thử tự dọn cho mỗi giai đoạn chạy ngầm; nếu bị từ chối hoặc vẫn còn tiến trình chưa xác minh, không mở trùng. Có thể gửi lệnh Dừng/ Tiếp tục tự động XT để cho phép thử lại. Không tự khởi động ứng dụng ngoài EXE đã chọn. Không mở lại khi AUTO tắt.
- Giao diện Agent thêm trạng thái `XT CHẠY NGẦM` hoặc `XT CHƯA XÁC MINH`, kèm thông báo ở dòng trạng thái nếu thử dọn thành công/thất bại. Không phải nhật ký đầy đủ từng PID.

## UPDATE XT và UPDATE toàn bộ Apps

Quá trình quét trước UPDATE nhận diện thêm các EXE chạy ngầm trong gói XT đã xác minh. UPDATE XT vẫn đòi đóng an toàn, sao lưu/rollback, đối chiếu SHA-256 và làm mới nhận diện như trước. UPDATE TINKER không yêu cầu đóng XT. UPDATE toàn bộ Apps vẫn tắt AUTO cả XT/TINKER, thử đóng cả hai độc lập, chép/ghi đè được file nào thì chép, bỏ qua file bị khóa, không rollback, chờ lệnh Master; có thể báo hoàn tất một phần. Không gửi lệnh đóng MIR4 trong UPDATE TOOL. Các khóa file do game hoặc tiến trình ngoài gói giữ có thể vẫn tồn tại; không diệt tiến trình không xác minh được để giải phóng khóa. Kết thúc tiến trình XT đang chạy có thể làm mất dữ liệu chưa lưu của XT.

## VRAM, VPN

Giữ nguyên V5.2, kể cả bộ đếm `VramClosed51`, giao thức và Registry chẩn đoán `VramScan52`, `LastVram45`. Xem phần V5.2 trong LICH-SU-PHIEN-BAN.md. Không nhập KEY lúc cài; dùng ô che KEY và nút Áp dụng KEY trên Master/Agent nếu cần VPN. LAN vẫn dùng độc lập.

## BUILD và nâng cấp

Giải nén ZIP vào thư mục gốc repo `MANAGERMIR4v5.3`, cả `.github/workflows/build.yml`. Workflow `Build Windows All In One x64`; artifact `MANAGERMIR4v5.3.0-All-In-One-x64`. Giữ cả HUONG-DAN-V5.3.md trong gốc. ZIP có tối đa 100 file để thuận tiện upload. Cài đè Agent trước trên một máy đã có lỗi; Master V5.2 tương thích theo giao thức không đổi, có thể cài cả hai để đồng nhất phiên bản. Không gỡ cấu hình, không tạo lại khóa. Không nâng cấp trong khi đang UPDATE. Giữ lại bộ cài V5.2 dự phòng.

## Thử Windows thực tế trước triển khai hàng loạt

1. Mở XT/TINKER và các phiên MIR4 trên máy thử, AUTO XT bật, nhận diện XT. Đóng riêng cửa sổ XT; quan sát tiến trình còn sót trong Task Manager. Kiểm tra Agent hiện chạy ngầm, dọn đúng gói XT, xác nhận thoát rồi mở đúng một XT. So sánh PID TINKER và MIR4 trước/sau. Thử cả trường hợp chỉ còn job game và quyền UPDATE TOOL tắt.
2. Thu nhỏ XT, mở hộp thoại XT, khởi động XT chậm, tắt AUTO XT; không được dọn trong các tình huống chưa đủ điều kiện. Kiểm tra trường hợp khác session hoặc thư mục chung, EXE ngoài gói, quyền không đủ, tiến trình giữ file không xác minh được: không tự diệt và không mở trùng.
3. UPDATE XT với file trùng tên đang bị tiến trình XT còn sót khóa; xác nhận file đúng SHA-256, đúng EXE mới. UPDATE TINKER khi XT đang chạy và UPDATE toàn bộ Apps: AUTO cả hai OFF sau UPDATE toàn bộ, kiểm tra báo file bỏ qua nếu vẫn có khóa. Thử khởi động lại Agent, kiểm tra hồ sơ và các tính năng V5.2.
4. Kiểm thử VRAM tiếng Anh/Trung thực tế như V5.2, không coi kiểm thử mô phỏng là bằng chứng đã sửa VRAM.

Local: 24/24 chương trình kiểm thử C17/C++20 portable, 4/4 UBSan (XT recovery, launch, identity, profile). Bài mock mới chạy đúng header dọn XT với Win32 giả lập. Chưa chạy MSVC/Windows runtime, chưa đo CPU/RAM mới, chưa kiểm tra ứng dụng XT thật hoặc khóa NTFS thật. Không bảo đảm tất cả tiến trình XT nằm trong gói được nhận diện hay mọi file đều giải phóng. Chi tiết xem TESTING.md và tests/portable/HISTORY-TEST-RESULTS.txt.
