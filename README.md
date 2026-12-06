# MANAGERMIR4v5.5.1 — PhamHung Link

Windows x64 C17 Master / Agent. Based on V4.2 (which includes V4.1 Hotfix 1). Full source tree TOOL MIR sync to Apps with opt-in, relative paths, protected staging and rollback. Source folder selector directly on Master UI. Below Normal CPU optimization and CPU/RAM telemetry retained; three RAM/restore commands retired. No application Auto Update or ReleaseManager.

Read [HUONG-DAN-V5.4.md](HUONG-DAN-V5.4.md) first. Historical guides: [LICH-SU-PHIEN-BAN.md](LICH-SU-PHIEN-BAN.md). Windows build and real deployment tests remain pending; keep the previous installers and backup Apps. See TESTING.md.

Rebuild 4.3.1: separate Setup filenames, native helper deadlines, Windows filesystem and installer smoke tests in CI. See HUONG-DAN-V4.3.md.

4.3.2: sync preparation, commit and recovery no longer require configured or recognized XT/TINKER paths. The new lifecycle test uses the actual Agent functions with mocked I/O. Existing authenticated opt-in and conflict protection remain.

V4.4: fixes the stale ToolSync43 gate, preserving retired staging folders without deleting backups. Detailed authenticated transfer states and a real Windows loopback tree-transfer regression. No change to pairing keys, installer helper logic or application-recognition modules.

V4.5: independent official MIR4 Launcher/game update helper based on Hotfix 3, persistent wait-for-Master hold, launcher path selector, authenticated command and status. No automatic login. English tested in standalone predecessor; integrated Windows build and Chinese game remain unverified.

Official package: adds independent Agent-only VRAM fatal-dialog acknowledgement; no mouse, termination, automatic restart or modification of game update hold. V4.5.0 version retained; distinct Official artifact name. See guide and TESTING.md.

### Official Hotfix 2
Build `MANAGERMIR4v4.5-Official-Hotfix2-All-In-One-x64`. Fixes game updater startup on missing game client, checks existing approved administrator token and logs specific failures. Install new Agent Setup to replace both Agent and its game-update helper; existing V4.5 Master remains compatible. No UAC bypass or global security setting changes. See HUONG-DAN-V4.5.md and TESTING.md.

### Official Hotfix 3
`MANAGERMIR4v4.5-Official-Hotfix3-All-In-One-x64`: signed game-stage status, disappearance detection, helper heartbeat watchdog and remote stop with verified cleanup. Upgrade both Master and Agent. Existing pairing/config retained. Windows integration tests are still required; see TESTING.md.

### V4.6
Exact supplied Official Hotfix 3 base. Full transfer retained, mandatory authenticated SHA-256 per file, verifies staged and final Apps bytes before DONE, requires configured/learned XT/TINKER EXE paths in the source, stays paused on failed/interrupted transaction. New T46 capability isolates old sync protocol. Upgrade both Master and Agent. See V4.6 guide and TESTING.md.

### V4.7
Exact V4.6 ZIP baseline. Separate UPDATE TINKER, UPDATE XT and UPDATE all Apps, three persistent sources, authenticated T47 scope, destination resolved from Agent configuration, selected-tool-only pause/quiet/restart and SHA-256 verification. Scoped transactions use ToolJournal47 and ToolSync47. Upgrade both roles; see the V4.7 guide.

### V4.8
Exact V4.7 source baseline. Refresh selected XT/TINKER profiles only after verified DONE, before re-enabling AUTO; allow old learned runtime names to disappear within the same protected package. Launcher path must remain configured and present in source. One persisted trial, existing unique process/job evidence and stable observation required. T47 wire and ToolJournal47 unchanged. See guide and TESTING.md.

### V4.9
- Full Apps: stop both verified tools, persist both AUTO OFF, copy individual verified source files, skip locked/conflicting targets, no backup/rollback, no automatic restart. Scoped XT/TINKER unchanged. T49 TOOL MIR negotiation requires both upgraded.

### V5.0
Exact V4.9 source base. Optional masked VPN Auth Key input in both windows, local asynchronous Apply, existing Tailscale service start (if permitted) and IPv4 verification. No installer key page. No app-config secret persistence; restricted temporary CLI key file is removed on normal completion. Existing authenticated VPN is retained, no forced logout/reset, pairing and LAN unchanged. No VRAM changes. See V5.0 guide and TESTING.md.

### V5.0.1 – BUILD hotfix

Khắc phục lỗi liên kết MSVC LNK2019/LNK1120 do `_countof` ở module nhập KEY. Tính năng không đổi. Artifact mới `MANAGERMIR4v5.0.1-All-In-One-x64`. Xem mục hotfix trong HUONG-DAN-V5.0.md.

### V5.1.0 – VRAM

Sửa thứ tự gửi xác nhận popup VRAM, hỗ trợ ID nút OK khác chuẩn, thử đóng đúng hộp thoại có kiểm soát và cộng dồn số popup đã xác nhận biến mất trên Agent. Cột mới trên Master nhận bộ đếm đã ký. Xem tài liệu V5.1 trong LICH-SU-PHIEN-BAN.md. Artifact `MANAGERMIR4v5.1.0-All-In-One-x64`; nâng cả Master/Agent để sử dụng đủ tính năng. Không đổi logic VPN và UPDATE của V5.0.1.

### V5.2.0 – VRAM recovery

Expanded trusted game-path recognition, Win32 dialog class and button handling, five bounded close attempts and periodic gate/scan diagnostics. Same V5.1 wire and persistent counter. Historical documentation is consolidated; no tests removed. See HUONG-DAN-V5.3.md.

### V5.3.0 – XT residual processes
XT-only verified package cleanup and headless recovery. TINKER lifecycle and VRAM wire unchanged.


### V5.4.0 — RenderScaleDX11 1.1
Original DLL embedded in Agent with byte-for-byte verification. New authenticated Master FPS menus and Agent FPS/graphics/path/log menus; remote FPS only updates existing config, no game restart. Cold graphics/installation/removal requires all Auto off and games closed. Historical V5.3 guide and portable result logs consolidated to keep the 100-file upload limit. See HUONG-DAN-V5.4.md and TESTING.md for test boundaries.

### V5.4.1 — VRAM diagnostic hotfix
Accept verified native OK button ID 2, fatal rendering-resource signature, exact RenderScale executable path and 60-second retry cooldown. No protocol or RenderScale binary changes. See HUONG-DAN-V5.4.md for deployment and test limitations.

### V5.5.1 — Giao diện menu Agent

- Tô nền hai mục menu gốc TOOL MIR (xanh dương) và FPS / ĐỒ HỌA MIR4 (xanh lá), chữ đậm; không thêm nhãn rời.
- Giữ menu con, ID lệnh, RenderScale và toàn bộ logic tự động V5.5. Khôi phục chiều rộng banner. Đồng bộ phiên bản bộ cài 5.5.1.
- Kiểm tra trên Windows: mở cả hai menu bằng chuột và bàn phím, chọn lệnh, thu nhỏ/phóng to cửa sổ và thử chế độ tương phản cao.
