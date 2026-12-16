# AI Auto Deco (Geode mod, GD 2.2091, Geode v6)

Mod cho editor Geometry Dash: bấm nút **AI Deco**, gõ yêu cầu, AI tự thêm object trang trí.

## Build bằng GitHub Actions (không cần cài gì)

1. Tạo tài khoản GitHub, tạo repo mới (Private cũng được).
2. Upload toàn bộ thư mục này lên repo (giữ nguyên thư mục `.github`, `src`).
3. Mở `mod.json`, đổi `yourname` trong `id` và `developer` thành tên của bạn (chữ thường, không dấu).
4. Vào tab **Actions** → **Build Binaries** → **Run workflow**.
5. Đợi build xong (vài phút), mở lần chạy đó, kéo xuống **Artifacts** → tải **Build Output**.
6. Giải nén, lấy file `.geode` (bản Android thường là file gộp, dùng cho cả 32/64-bit).

## Cài vào game

- **Android**: chép file `.geode` vào thư mục mods của Geode (thường là
  `Android/media/com.geode.launcher/game/geode/mods`), rồi mở lại game.
- **Windows**: chép vào thư mục `geode/mods` trong thư mục game.

## Dùng

1. Vào Settings của mod, dán **Anthropic API key** (tạo ở console.anthropic.com, tính tiền theo lượt dùng).
2. Mở editor, bấm **AI Deco** ở góc trên bên phải.
3. Gõ yêu cầu **bằng tiếng Anh** (font GD không có dấu tiếng Việt), bấm **Decorate**.
4. Chọn sẵn một số object trước thì AI chỉ deco quanh chúng (rẻ hơn, đẹp hơn).
5. Không ưng thì bấm **Undo last**.

## Lưu ý

- Chỉ giữ lại object mà game xếp loại là trang trí (không có gai, portal, trigger).
- Nếu AI dùng ID không tồn tại thì object đó bị bỏ qua. Bạn có thể ghi sẵn danh sách ID cho phép trong settings (`Allowed object IDs`).
- Vị trí và các object trong level được gửi lên API khi bấm Decorate.
- API key lưu trong dữ liệu Geode của máy bạn, đừng gửi dữ liệu đó cho ai.
- Code viết cho Geode v6.1 nhưng chưa được build thử. Nếu Actions báo lỗi, gửi log lỗi cho Claude để sửa.
