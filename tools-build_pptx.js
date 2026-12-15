// Sinh docs/THUYET-TRINH.pptx (bài thuyết trình cách hệ thống hoạt động).
// Nội dung + ghi chú người nói lấy theo docs/LOI-THUYET-TRINH.md; thông số theo firmware (bản Bluetooth 2026-11-13).
// Chạy: NODE_PATH=<thư mục có pptxgenjs, react-icons, react, react-dom, sharp>/node_modules \
//       node tools/build_pptx.js <đường dẫn apply_theme.js của skill pptx>
const path = require("path");
const pptxgen = require("pptxgenjs");
const React = require("react");
const { renderToStaticMarkup } = require("react-dom/server");
const sharp = require("sharp");
const fa = require("react-icons/fa");

const ROOT = path.join(__dirname, "..");
const OUT = path.join(ROOT, "docs", "THUYET-TRINH.pptx");
const { applyTheme } = require(process.argv[2]);

const THEME = {
  name: "ESP32 Security Cam",
  headFontFace: "Arial",
  bodyFontFace: "Calibri",
  colors: {
    dk1: "1C2128", lt1: "FFFFFF", dk2: "232B36", lt2: "F2F4F7",
    accent1: "D93F3F", // đỏ báo động
    accent2: "E8A33D", // hổ phách: cảnh báo
    accent3: "2E9E6E", // xanh: an toàn / đã chạy
    accent4: "2F7FC1", // xanh Bluetooth
    accent5: "6B7480", // xám chữ phụ
    accent6: "DDE2E8", // viền / nền nhạt
    hlink: "2F7FC1", folHlink: "6B7480",
  },
};
const HEX = THEME.colors;

async function icon(Comp, color = "FFFFFF") {
  const svg = renderToStaticMarkup(React.createElement(Comp, { color: "#" + color, size: 256 }));
  const png = await sharp(Buffer.from(svg)).resize(256, 256).png().toBuffer();
  return "image/png;base64," + png.toString("base64");
}

(async () => {
  const pres = new pptxgen();
  pres.layout = "LAYOUT_WIDE"; // 13.33 × 7.5 in
  pres.title = "Hệ thống Camera An ninh ESP32";
  pres.theme = { headFontFace: THEME.headFontFace, bodyFontFace: THEME.bodyFontFace };
  const C = pres.SchemeColor;
  const W = 13.333, M = 0.6;

  // ---------- layouts ----------
  pres.defineSlideMaster({
    title: "Bia toi",
    background: { color: C.text2 },
    objects: [
      { placeholder: { options: { name: "title", type: "title", x: M, y: 2.2, w: 7.4, h: 1.9, fontSize: 44, bold: true, color: C.background1, valign: "bottom", align: "left", margin: 0 }, text: "" } },
      { placeholder: { options: { name: "body", type: "body", x: M, y: 4.3, w: 7.4, h: 1.4, fontSize: 18, color: C.accent6, valign: "top", align: "left", margin: 0 }, text: "" } },
    ],
  });
  pres.defineSlideMaster({
    title: "Noi dung",
    background: { color: C.background1 },
    margin: [0.5, 0.6, 0.6, 0.6],
    objects: [
      { placeholder: { options: { name: "title", type: "title", x: M, y: 0.4, w: W - 2 * M, h: 0.85, fontSize: 36, bold: true, color: C.text1, valign: "middle", align: "left", margin: 0 }, text: "" } },
      { text: { text: "Camera An ninh ESP32", options: { x: M, y: 7.0, w: 5, h: 0.3, fontSize: 10, color: C.accent5, margin: 0 } } },
    ],
    slideNumber: { x: W - M - 0.6, y: 7.0, w: 0.6, h: 0.3, fontSize: 10, color: C.accent5, align: "right" },
  });

  const I = {
    video: await icon(fa.FaVideo), run: await icon(fa.FaRunning), cam: await icon(fa.FaCamera),
    bell: await icon(fa.FaBell), phone: await icon(fa.FaMobileAlt), hist: await icon(fa.FaHistory),
    chip: await icon(fa.FaMicrochip), brain: await icon(fa.FaBrain), wifi: await icon(fa.FaWifi),
    bt: await icon(fa.FaBluetoothB), lock: await icon(fa.FaLock),
    bolt: await icon(fa.FaBolt), sd: await icon(fa.FaSdCard), door: await icon(fa.FaDoorOpen),
    check: await icon(fa.FaCheck), tools: await icon(fa.FaTools), flask: await icon(fa.FaFlask),
    key: await icon(fa.FaKey), temp: await icon(fa.FaThermometerHalf), wave: await icon(fa.FaBroadcastTower),
    shield: await icon(fa.FaShieldAlt), play: await icon(fa.FaPlay),
  };
  const shadow = () => ({ type: "outer", color: "000000", opacity: 0.12, blur: 8, offset: 2, angle: 90 });

  // icon trong vòng tròn màu: motif chung cả bài
  function badge(s, img, x, y, d, color, name) {
    s.addShape(pres.shapes.OVAL, { x, y, w: d, h: d, fill: { color }, line: { type: "none" }, objectName: name + " nen" });
    const p = d * 0.26;
    s.addImage({ data: img, x: x + p, y: y + p, w: d - 2 * p, h: d - 2 * p, objectName: name + " icon", altText: name });
  }
  function card(s, x, y, w, h, fill, name) {
    s.addShape(pres.shapes.ROUNDED_RECTANGLE, { x, y, w, h, rectRadius: 0.12, fill: { color: fill }, line: { color: C.accent6, width: 0.75 }, shadow: shadow(), objectName: name });
  }
  const T = (s, text, o) => s.addText(text, Object.assign({ isTextBox: true, margin: 0, fontSize: 15, color: C.text1, valign: "top" }, o));
  const content = (title, sec) => { const s = pres.addSlide({ masterName: "Noi dung", sectionTitle: sec }); s.addText(title, { placeholder: "title" }); return s; };

  // ---------- 1. bìa ----------
  pres.addSection({ title: "Mở đầu" });
  let s = pres.addSlide({ masterName: "Bia toi", sectionTitle: "Mở đầu" });
  s.addText("Hệ thống Camera\nAn ninh ESP32", { placeholder: "title" });
  s.addText("Phát hiện · hú còi · ghi hình · báo về điện thoại qua Bluetooth\n3 vi điều khiển, 2 cảm biến, không cần Internet", { placeholder: "body" });
  s.addImage({ path: path.join(ROOT, "demo", "frame-person.jpg"), x: 8.55, y: 1.75, w: 4.2, h: 3.15, shadow: shadow(), objectName: "Anh camera", altText: "Ảnh chụp thật từ camera OV3660 khi có người" });
  T(s, "Ảnh chụp thật từ camera OV3660 của hệ thống", { x: 8.55, y: 5.05, w: 4.2, h: 0.35, fontSize: 12, color: C.accent6, italic: true });
  s.addNotes("Kính chào thầy cô và các bạn. Nhóm em xin trình bày đồ án Hệ thống Camera An ninh dùng ESP32.\n\nÝ tưởng: khi nhà không có ai, nếu có người lạ đi vào thì hệ thống phải phát hiện, hú còi tại chỗ, chụp ảnh và quay clip, rồi báo ngay lên điện thoại của chủ nhà.\n\nHệ thống không cần WiFi hay Internet: điện thoại nói chuyện với hệ thống qua Bluetooth, bằng một app terminal miễn phí trên Android. Chủ nhà gõ lệnh và nhận cảnh báo ngay trong app đó. (≈30 giây)");

  // ---------- 2. sáu chức năng ----------
  pres.addSection({ title: "Hệ thống" });
  s = content("Sáu chức năng của hệ thống", "Hệ thống");
  const feats = [
    [I.run, "Phát hiện chuyển động", "Cảm biến PIR bắt người, siêu âm bắt vật lại gần", HEX.accent2],
    [I.bell, "Còi báo động", "Hú tại chỗ, tự tắt sau 30 giây", HEX.accent1],
    [I.cam, "Ghi ảnh và clip", "Chụp ảnh + clip 10 giây khi có xâm nhập, lưu thẻ SD", HEX.accent1],
    [I.bt, "Điều khiển bằng Bluetooth", "Gõ lệnh từ app Android, không cần Internet", HEX.accent4],
    [I.phone, "Cảnh báo lên điện thoại", "Tin báo xâm nhập tới app ngay khi phát hiện", HEX.accent4],
    [I.hist, "Lịch sử ra vào", "Ghi từng sự kiện kèm giờ lên thẻ SD", HEX.accent3],
  ];
  const cw = (W - 2 * M - 2 * 0.4) / 3, ch = 2.45;
  feats.forEach(([img, h, d, col], i) => {
    const x = M + (i % 3) * (cw + 0.4), y = 1.55 + Math.floor(i / 3) * (ch + 0.35);
    card(s, x, y, cw, ch, HEX.lt1, "The " + h);
    badge(s, img, x + 0.35, y + 0.35, 0.8, col, h);
    T(s, `${i + 1}. ${h}`, { x: x + 0.35, y: y + 1.3, w: cw - 0.7, h: 0.4, fontSize: 18, bold: true });
    T(s, d, { x: x + 0.35, y: y + 1.75, w: cw - 0.7, h: 0.6, fontSize: 14, color: C.accent5 });
  });
  s.addNotes("Hệ thống có sáu chức năng: phát hiện chuyển động của người hoặc vật; còi báo động tại chỗ; chụp ảnh và quay clip khi có xâm nhập, lưu vào thẻ nhớ; điều khiển bằng Bluetooth từ điện thoại; gửi cảnh báo lên điện thoại; ghi lịch sử ra vào nhà.\n\nNếu được hỏi: bản trước dùng WiFi và Telegram, có xem video trực tiếp và điều khiển từ xa qua Internet. Bản này bỏ WiFi để hệ thống chạy độc lập, không phụ thuộc mạng, nên không còn xem video trực tiếp và chỉ điều khiển trong tầm Bluetooth. (≈30 giây)");

  // ---------- 3. kiến trúc ----------
  s = content("Ba board, mỗi board một vai", "Hệ thống");
  const boards = [
    [I.chip, "Arduino UNO", "Tay chân · 5V", ["Đọc PIR + siêu âm SRF05", "Điều khiển còi qua transistor", "Hiện trạng thái lên LCD"], HEX.accent2],
    [I.brain, "NodeMCU-32", "Bộ não", ["Quyết định có báo động không", "Nhận biết đi vào hay đi ra", "Gửi mọi thông báo lên điện thoại"], HEX.accent1],
    [I.cam, "ESP32-CAM", "Mắt và trí nhớ", ["Camera OV3660 + PSRAM", "Chụp, quay clip, lưu thẻ SD", "Ghi lịch sử, trả lời truy vấn"], HEX.accent4],
  ];
  const bw = 3.5, bg = (W - 2 * M - 3 * bw) / 2, by = 1.55, bh = 3.55;
  boards.forEach(([img, name, role, items, col], i) => {
    const x = M + i * (bw + bg);
    card(s, x, by, bw, bh, HEX.lt1, "Board " + name);
    badge(s, img, x + 0.35, by + 0.35, 0.8, col, name);
    T(s, name, { x: x + 1.35, y: by + 0.38, w: bw - 1.6, h: 0.42, fontSize: 20, bold: true });
    T(s, role, { x: x + 1.35, y: by + 0.8, w: bw - 1.6, h: 0.35, fontSize: 14, color: C.accent5 });
    T(s, items.map((t, k) => ({ text: t, options: { bullet: true, breakLine: k < items.length - 1 } })), { x: x + 0.35, y: by + 1.5, w: bw - 0.6, h: 1.9, fontSize: 15, paraSpaceAfter: 8 });
    if (i < 2) {
      const ax = x + bw + 0.08, aw = bg - 0.16;
      s.addShape(pres.shapes.LINE, { x: ax, y: by + 1.7, w: aw, h: 0, line: { color: C.accent5, width: 2, beginArrowType: "triangle", endArrowType: "triangle" }, objectName: "Day UART " + i });
      T(s, i === 0 ? "UART\n9600" : "UART\n115200", { x: x + bw, y: by + 1.85, w: bg, h: 0.6, fontSize: 12, color: C.accent5, align: "center" });
    }
  });
  // kênh điều khiển dưới NodeMCU và CAM
  const chip = (x, img, col, text, name) => {
    card(s, x, 5.45, bw, 0.95, HEX.lt2, name);
    badge(s, img, x + 0.25, 5.6, 0.65, col, name);
    T(s, text, { x: x + 1.05, y: 5.55, w: bw - 1.2, h: 0.75, fontSize: 14, valign: "middle" });
  };
  chip(M + (bw + bg), I.bt, HEX.accent4, "Điện thoại Android\nqua Bluetooth LE", "Kenh Bluetooth");
  chip(M + 2 * (bw + bg), I.sd, HEX.accent5, "Thẻ microSD\n(ảnh, clip, lịch sử)", "The nho SD");
  T(s, "Mỗi giây các board gửi \"nhịp tim\" cho nhau: đứt dây là hệ thống biết và báo lên điện thoại.", { x: M, y: 5.55, w: bw, h: 0.85, fontSize: 13, color: C.accent5, italic: true, valign: "middle" });
  s.addNotes("Hệ thống gồm ba vi điều khiển nối với nhau bằng dây UART, mỗi board chỉ làm đúng một việc.\n\nArduino UNO là tay chân: chạy 5V, đọc cảm biến hồng ngoại PIR để bắt chuyển động của người, và cảm biến siêu âm SRF05 đặt ở khung cửa để đo khoảng cách. UNO điều khiển còi qua transistor và hiện trạng thái lên màn hình LCD.\n\nNodeMCU-32 là bộ não: nhận sự kiện từ UNO và quyết định có báo động hay không, có hú còi không, người đó đang đi vào hay đi ra. NodeMCU giữ module Bluetooth: nhận lệnh từ điện thoại và gửi mọi thông báo lên điện thoại.\n\nESP32-CAM là mắt và trí nhớ: camera OV3660, PSRAM 4 MB và thẻ SD. Nó chụp ảnh, quay clip, ghi lịch sử, và trả lời khi chủ nhà hỏi trạng thái hay lịch sử.\n\nVì sao tách ba board: UNO chạy 5V hợp với cảm biến và còi; ESP32-CAM gần như hết chân GPIO vì camera và thẻ SD đã chiếm. Tách vai thì mỗi board làm phần mình giỏi nhất, lỗi thì dễ khoanh vùng.\n\nBa board nói chuyện bằng từng dòng chữ ngắn: UNO gửi PIR khi thấy chuyển động, Node gửi BUZ:1 để bật còi, gửi ALERT:MOTION để camera chụp. (≈1 phút)");

  // ---------- 4. luồng báo động ----------
  pres.addSection({ title: "Cách hoạt động" });
  s = content("Khi có người đột nhập: 6 bước", "Cách hoạt động");
  const steps = [
    ["Phát hiện", "PIR bắt thân nhiệt, siêu âm thấy vật cách 20–30 cm", HEX.accent2],
    ["Quyết định", "Đang bật báo động? Đã qua 60 giây từ lần báo trước?", HEX.accent2],
    ["Còi hú", "Tự tắt sau 30 giây; mất liên lạc thì UNO tự tắt sau 60 giây", HEX.accent1],
    ["Ghi hình", "Chụp ảnh, quay clip 10 giây, lưu thẻ SD", HEX.accent1],
    ["Báo điện thoại", "Tin cảnh báo qua Bluetooth ngay, sau đó tên file ảnh và clip", HEX.accent4],
    ["Ghi lịch sử", "Thêm một dòng vào events.csv, giờ do chủ nhà đặt", HEX.accent3],
  ];
  const sw = (W - 2 * M - 5 * 0.25) / 6, cy = 1.9, d = 0.9;
  s.addShape(pres.shapes.LINE, { x: M + sw / 2, y: cy + d / 2, w: W - 2 * M - sw, h: 0, line: { color: C.accent6, width: 3 }, objectName: "Duong noi buoc" });
  steps.forEach(([h, t, col], i) => {
    const x = M + i * (sw + 0.25);
    s.addShape(pres.shapes.OVAL, { x: x + (sw - d) / 2, y: cy, w: d, h: d, fill: { color: col }, line: { color: C.background1, width: 4 }, objectName: "Buoc " + (i + 1) });
    T(s, String(i + 1), { x: x + (sw - d) / 2, y: cy, w: d, h: d, fontSize: 28, bold: true, color: C.background1, align: "center", valign: "middle" });
    T(s, h, { x, y: cy + 1.15, w: sw, h: 0.4, fontSize: 18, bold: true, align: "center" });
    T(s, t, { x: x + 0.05, y: cy + 1.6, w: sw - 0.1, h: 1.6, fontSize: 14, color: C.accent5, align: "center" });
  });
  card(s, M, 5.35, W - 2 * M, 1.15, HEX.lt2, "Ghi chu loc nhieu");
  badge(s, I.shield, M + 0.3, 5.5, 0.85, HEX.accent3, "Loc nhieu");
  T(s, [
    { text: "Chống báo giả, chống spam: ", options: { bold: true } },
    { text: "tín hiệu PIR phải giữ ổn định 0,3 giây mới tính; hai lần báo PIR cách nhau ít nhất 5 giây; cả hệ thống chỉ gửi 1 cảnh báo mỗi phút." },
  ], { x: M + 1.4, y: 5.45, w: W - 2 * M - 1.7, h: 0.95, fontSize: 15, valign: "middle" });
  s.addNotes("Đây là phần quan trọng nhất, nói chậm.\n\nGiả sử chủ nhà đã bật báo động và có người bước vào:\n1. Cảm biến phát hiện: PIR bắt thân nhiệt người di chuyển, hoặc siêu âm thấy vật trong khoảng 20 đến 30 cm trước cửa. UNO lọc nhiễu rồi gửi sự kiện cho NodeMCU.\n2. Bộ não quyết định: đang bật báo động không? Có đang trong thời gian chờ không? Hệ thống chỉ báo một lần mỗi phút để điện thoại không nhận hàng chục tin.\n3. Còi hú: tự tắt sau 30 giây. Mất kết nối giữa hai board thì UNO vẫn tự tắt sau 60 giây, còi không bao giờ hú mãi.\n4. Camera ghi bằng chứng: chụp ảnh, quay clip 10 giây vào PSRAM, lưu lên thẻ SD.\n5. Báo lên điện thoại: NodeMCU gửi tin xâm nhập qua Bluetooth ngay lập tức, không chờ camera. Khi lưu xong, camera báo thêm tên file ảnh và clip. Camera có treo thì tin cảnh báo vẫn tới.\n6. Ghi lịch sử: mỗi sự kiện vào file events.csv trên thẻ SD. Vì không có Internet, giờ do chủ nhà đặt một lần bằng lệnh time. (≈1 phút 30)");

  // ---------- 5. hai chế độ ----------
  s = content("Hai chế độ: bật và tắt báo động", "Cách hoạt động");
  const modes = [
    ["BẬT báo động", "lệnh arm · khi đi vắng", I.bell, HEX.accent1, "FBECEC", ["Còi hú tại chỗ", "Chụp ảnh + quay clip 10 giây", "Gửi cảnh báo lên app Bluetooth", "Ghi sự kiện lên thẻ SD"]],
    ["TẮT báo động", "lệnh disarm · khi có người ở nhà", I.shield, HEX.accent3, "EAF6F0", ["Không hú còi, không chụp", "Chỉ báo \"có hoạt động\" bằng tin chữ", "Lệnh status vẫn xem được cảm biến", "Lượt ra/vào vẫn được ghi lịch sử"]],
  ];
  const mw = (W - 2 * M - 0.5) / 2;
  modes.forEach(([h, sub, img, col, tint, items], i) => {
    const x = M + i * (mw + 0.5), y = 1.55, mh = 4.95;
    card(s, x, y, mw, mh, tint, "Che do " + h);
    badge(s, img, x + 0.45, y + 0.45, 1.0, col, h);
    T(s, h, { x: x + 1.7, y: y + 0.45, w: mw - 2, h: 0.55, fontSize: 26, bold: true });
    T(s, sub, { x: x + 1.7, y: y + 1.0, w: mw - 2, h: 0.4, fontSize: 15, color: C.accent5 });
    T(s, items.map((t, k) => ({ text: t, options: { bullet: true, breakLine: k < items.length - 1 } })), { x: x + 0.5, y: y + 1.9, w: mw - 1, h: 2.8, fontSize: 18, paraSpaceAfter: 12 });
  });
  s.addNotes("Hệ thống có hai chế độ: BẬT báo động (ARMED) khi đi vắng và TẮT báo động (DISARMED) khi có người ở nhà. Chủ nhà chuyển chế độ bằng lệnh arm hoặc disarm gõ trong app Bluetooth.\n\nKhi đã tắt báo động, cảm biến vẫn chạy nhưng hệ thống không hú còi, không chụp, chỉ ghi nhận \"có hoạt động\" để chủ nhà biết. Lịch sử ra vào thì luôn được ghi.");

  // ---------- 6. ra / vào ----------
  s = content("Biết người đi vào hay đi ra", "Cách hoạt động");
  // sơ đồ: cửa (siêu âm) ── trong phòng (PIR)
  const dx = M, dy = 1.7, dw = 6.6;
  card(s, dx, dy, dw, 4.75, HEX.lt2, "So do cua");
  badge(s, I.wave, dx + 0.5, dy + 0.5, 1.0, HEX.accent2, "Sieu am SRF05");
  T(s, "Khung cửa\nSiêu âm SRF05", { x: dx + 0.2, y: dy + 1.6, w: 1.6, h: 0.75, fontSize: 14, align: "center", bold: true });
  badge(s, I.temp, dx + dw - 1.5, dy + 0.5, 1.0, HEX.accent1, "PIR");
  T(s, "Trong phòng\nCảm biến PIR", { x: dx + dw - 1.8, y: dy + 1.6, w: 1.6, h: 0.75, fontSize: 14, align: "center", bold: true });
  s.addShape(pres.shapes.LINE, { x: dx + 1.8, y: dy + 2.9, w: dw - 3.6, h: 0, line: { color: C.accent3, width: 3, endArrowType: "triangle" }, objectName: "Mui ten vao" });
  T(s, "ĐI VÀO: siêu âm trước, PIR sau", { x: dx + 0.6, y: dy + 3.0, w: dw - 1.2, h: 0.4, fontSize: 15, bold: true, color: C.accent3, align: "center" });
  s.addShape(pres.shapes.LINE, { x: dx + 1.8, y: dy + 3.75, w: dw - 3.6, h: 0, line: { color: C.accent4, width: 3, beginArrowType: "triangle" }, objectName: "Mui ten ra" });
  T(s, "ĐI RA: PIR trước, siêu âm sau", { x: dx + 0.6, y: dy + 3.85, w: dw - 1.2, h: 0.4, fontSize: 15, bold: true, color: C.accent4, align: "center" });
  // bên phải: số + giải thích
  const rx = dx + dw + 0.6, rw = W - M - rx;
  T(s, "4 giây", { x: rx, y: 1.7, w: rw, h: 1.1, fontSize: 64, bold: true, color: C.accent1 });
  T(s, "Hai cảm biến phải báo trong vòng 4 giây mới ghép thành một lượt ra hoặc vào.", { x: rx, y: 2.85, w: rw, h: 0.8, fontSize: 16 });
  T(s, [
    { text: "Logic này viết riêng và có kiểm thử tự động trên máy tính, không cần cắm board.", options: { breakLine: true } },
    { text: " ", options: { breakLine: true, fontSize: 8 } },
    { text: "Test thật: đã ghi được \"đi ra\". \"Đi vào\" có lần PIR báo sau 4,3 giây, trễ hơn cửa sổ, nên còn đang chỉnh vị trí cảm biến.", options: { color: C.accent5, italic: true } },
  ], { x: rx, y: 3.85, w: rw, h: 2.5, fontSize: 15 });
  s.addNotes("Một điểm nhóm em thấy thú vị là phân biệt đi vào với đi ra chỉ bằng hai cảm biến rẻ tiền.\n\nCảm biến siêu âm đặt ở khung cửa, cảm biến PIR đặt bên trong phòng. Siêu âm thấy trước rồi PIR thấy sau: người đi từ cửa vào trong, là ĐI VÀO. PIR thấy trước rồi siêu âm thấy sau: ĐI RA.\n\nHai sự kiện phải xảy ra trong vòng 4 giây thì mới ghép thành một lượt. Phần logic này có kiểm thử tự động trên máy tính.\n\nNếu được hỏi: lúc test thật, chiều đi ra đã ghi được; chiều đi vào có lần PIR báo sau 4,3 giây, trễ hơn cửa sổ 4 giây, nên còn đang chỉnh vị trí cảm biến. (≈45 giây)");

  // ---------- 7. Bluetooth ----------
  pres.addSection({ title: "Điều khiển" });
  s = content("Điều khiển bằng Bluetooth", "Điều khiển");
  const cmds = [
    ["arm · disarm", "Bật / tắt báo động"],
    ["status", "Trạng thái: báo động, còi, cảm biến, thẻ SD"],
    ["snap · clip", "Chụp ảnh / quay clip vào thẻ SD"],
    ["siren on · off", "Bật / tắt còi bằng tay"],
    ["history 10", "10 sự kiện gần nhất trên thẻ SD"],
    ["notify on · off", "Bật / tắt thông báo thường"],
    ["time …", "Đặt giờ, vd time 2026-11-20 08:00"],
  ];
  const hdr = (t) => ({ text: t, options: { bold: true, color: C.background1, fill: { color: C.text2 } } });
  s.addTable([[hdr("Lệnh"), hdr("Tác dụng")], ...cmds.map(([a, b]) => [{ text: a, options: { bold: true, fontFace: "Courier New", color: C.accent4 } }, { text: b }])], {
    x: M, y: 1.55, w: 7.3, colW: [2.3, 5.0], rowH: 0.58, fontSize: 15, color: C.text1, valign: "middle",
    border: { type: "solid", color: HEX.accent6, pt: 0.75 }, fill: { color: C.background1 }, margin: [0, 0.12, 0, 0.12], objectName: "Bang lenh",
  });
  const px = M + 7.3 + 0.5, pw = W - M - px;
  card(s, px, 1.55, pw, 2.45, "EAF2FA", "The ket noi");
  badge(s, I.phone, px + 0.35, 1.85, 0.85, HEX.accent4, "Ket noi");
  T(s, "Kết nối", { x: px + 1.4, y: 1.95, w: pw - 1.6, h: 0.5, fontSize: 20, bold: true });
  T(s, "App Serial Bluetooth Terminal (Android), tab Bluetooth LE, chọn thiết bị \"HC-05\".", { x: px + 0.35, y: 2.85, w: pw - 0.7, h: 1.0, fontSize: 15 });
  card(s, px, 4.25, pw, 2.35, HEX.lt2, "The gioi han");
  badge(s, I.lock, px + 0.35, 4.55, 0.85, HEX.accent5, "Gioi han");
  T(s, "Giới hạn", { x: px + 1.4, y: 4.65, w: pw - 1.6, h: 0.5, fontSize: 20, bold: true });
  T(s, "Chỉ trong tầm Bluetooth. Chưa có mật khẩu: ai kết nối được đều ra lệnh được.", { x: px + 0.35, y: 5.5, w: pw - 0.7, h: 1.0, fontSize: 15 });
  s.addNotes("Nếu có điện thoại, mở app Serial Bluetooth Terminal cho mọi người xem.\n\nChủ nhà gõ lệnh trong app: arm và disarm để bật tắt báo động, status xem trạng thái, snap chụp ảnh, clip quay clip, siren bật tắt còi, history xem lịch sử, notify bật tắt thông báo thường, time để đặt giờ. Cảnh báo xâm nhập và lỗi liên lạc thì luôn được gửi.\n\nKết nối: trong app chọn tab Bluetooth LE, chọn thiết bị tên HC-05. Đây là module BLE, nên phải tìm ở tab Bluetooth LE chứ không phải Bluetooth Classic.\n\nGiới hạn, nói thật: chỉ dùng được trong tầm Bluetooth, và hiện chưa có mật khẩu lệnh, ai ở gần kết nối được cũng ra lệnh được. Hướng cải tiến là thêm mã PIN cho lệnh. (≈1 phút)");

  // ---------- 8. con số ----------
  s = content("Các con số chính", "Điều khiển");
  const stats = [
    ["60 s", "tối đa 1 cảnh báo mỗi phút", HEX.accent1],
    ["30 s", "còi tự tắt", HEX.accent1],
    ["10 s", "độ dài clip cảnh báo", HEX.accent4],
    ["20–30 cm", "vùng siêu âm bắt vật", HEX.accent2],
    ["4 s", "cửa sổ ghép lượt ra/vào", HEX.accent3],
  ];
  const stw = (W - 2 * M - 4 * 0.3) / 5;
  stats.forEach(([n, l, col], i) => {
    const x = M + i * (stw + 0.3);
    card(s, x, 2.0, stw, 3.2, HEX.lt1, "So " + l);
    T(s, n, { x: x + 0.1, y: 2.45, w: stw - 0.2, h: 1.2, fontSize: n.length > 5 ? 34 : 54, bold: true, color: col, align: "center", valign: "middle" });
    T(s, l, { x: x + 0.25, y: 3.9, w: stw - 0.5, h: 0.9, fontSize: 15, color: C.accent5, align: "center" });
  });
  T(s, "Tất cả lấy từ firmware đang chạy trên board.", { x: M, y: 5.6, w: W - 2 * M, h: 0.4, fontSize: 14, color: C.accent5, italic: true });
  s.addNotes("Tóm lại các thông số chính, đều lấy từ firmware đang chạy: tối đa một cảnh báo mỗi phút; còi tự tắt sau 30 giây; clip cảnh báo dài 10 giây; siêu âm bắt vật trong khoảng 20 đến 30 cm; hai cảm biến phải báo trong 4 giây mới ghép thành một lượt ra vào.");

  // ---------- 9. kỹ thuật & an toàn ----------
  pres.addSection({ title: "Kỹ thuật" });
  s = content("Kỹ thuật và an toàn", "Kỹ thuật");
  const tech = [
    [I.flask, "Kiểm thử tự động", "Firmware viết bằng PlatformIO. Logic báo động, hẹn giờ còi, ra/vào, nhật ký tách riêng và test trên máy tính trước khi nạp.", HEX.accent3],
    [I.bolt, "5V và 3,3V", "UNO chạy 5V, hai board ESP32 chạy 3,3V: tín hiệu từ UNO đi qua cầu chia áp điện trở. Ba board nối chung GND.", HEX.accent2],
    [I.tools, "Lỗi chân IO12", "IO12 của ESP32-CAM là chân cấu hình lúc khởi động. Bị kéo lên cao thì camera mất PSRAM, không quay được clip.", HEX.accent1],
    [I.bt, "Gửi Bluetooth theo gói nhỏ", "Module BLE gửi từng gói 20 byte: tin được xếp hàng, nhả từng gói, không cắt đôi chữ tiếng Việt.", HEX.accent4],
  ];
  const tw = (W - 2 * M - 0.5) / 2, th = 2.3;
  tech.forEach(([img, h, t, col], i) => {
    const x = M + (i % 2) * (tw + 0.5), y = 1.55 + Math.floor(i / 2) * (th + 0.35);
    card(s, x, y, tw, th, HEX.lt1, "Ky thuat " + h);
    badge(s, img, x + 0.35, y + 0.35, 0.85, col, h);
    T(s, h, { x: x + 1.45, y: y + 0.45, w: tw - 1.7, h: 0.5, fontSize: 20, bold: true });
    T(s, t, { x: x + 1.45, y: y + 1.0, w: tw - 1.75, h: 1.15, fontSize: 15, color: C.accent5 });
  });
  s.addNotes("Firmware viết bằng PlatformIO. Phần logic quan trọng như báo động, hẹn giờ còi, nhận biết ra vào, ghi nhật ký được tách riêng và kiểm thử tự động trên máy tính trước khi nạp.\n\nUNO chạy 5V, hai board ESP32 chạy 3,3V, nên đường tín hiệu từ UNO được chia áp bằng điện trở để không hỏng chân ESP32. Ba board phải nối chung GND.\n\nMột lỗi phần cứng đã gặp và xử lý: chân IO12 của ESP32-CAM là chân cấu hình lúc khởi động. Nếu bị kéo lên mức cao, camera mất bộ nhớ PSRAM và không quay được clip.\n\nBluetooth LE gửi mỗi lần tối đa 20 byte. Một chữ tiếng Việt có dấu chiếm 2 đến 3 byte, emoji chiếm 4 byte, nên nếu cắt bừa sẽ ra chữ lỗi. Firmware xếp tin vào hàng đợi và cắt đúng ranh giới chữ; phần này cũng có kiểm thử tự động. (≈45 giây)");

  // ---------- 10. kết quả ----------
  pres.addSection({ title: "Kết quả" });
  s = content("Kết quả đến hiện tại", "Kết quả");
  const done = ["Ba board liên lạc hai chiều qua UART", "Còi, PIR, siêu âm chạy trên board", "Chụp ảnh, quay clip, lịch sử lên thẻ SD", "Module Bluetooth gửi nhận hai chiều", "Bản Bluetooth: kiểm thử tự động 37/37"];
  const todo = ["Nạp bản Bluetooth lên board và test bằng app Android", "Chiều \"đi vào\" của chức năng ra/vào", "LCD hiện ký tự lạ khi còi hú: cần tụ lọc"];
  const lw = 4.95, mx = M + lw + 0.35, mw2 = 3.4;
  card(s, M, 1.55, lw, 4.95, "EAF6F0", "Da chay");
  badge(s, I.check, M + 0.3, 1.8, 0.7, HEX.accent3, "Da chay");
  T(s, "Đã chạy thật", { x: M + 1.15, y: 1.88, w: lw - 1.4, h: 0.5, fontSize: 20, bold: true });
  T(s, done.map((t, k) => ({ text: t, options: { bullet: true, breakLine: k < done.length - 1 } })), { x: M + 0.35, y: 2.75, w: lw - 0.65, h: 3.6, fontSize: 15, paraSpaceAfter: 10 });
  card(s, mx, 1.55, mw2, 4.95, "FDF4E6", "Dang hoan thien");
  badge(s, I.tools, mx + 0.3, 1.8, 0.7, HEX.accent2, "Dang hoan thien");
  T(s, "Còn phải làm", { x: mx + 1.15, y: 1.88, w: mw2 - 1.3, h: 0.5, fontSize: 20, bold: true });
  T(s, todo.map((t, k) => ({ text: t, options: { bullet: true, breakLine: k < todo.length - 1 } })), { x: mx + 0.35, y: 2.75, w: mw2 - 0.6, h: 3.6, fontSize: 15, paraSpaceAfter: 10 });
  const ix = mx + mw2 + 0.35, iw = W - M - ix;
  s.addImage({ path: path.join(ROOT, "demo", "frame-person.jpg"), x: ix, y: 1.55, w: iw, h: iw * 0.75, shadow: shadow(), objectName: "Anh canh bao", altText: "Ảnh cảnh báo chụp thật" });
  T(s, "Ảnh cảnh báo chụp thật từ camera của hệ thống, lưu trên thẻ SD", { x: ix, y: 1.65 + iw * 0.75, w: iw, h: 0.7, fontSize: 12, color: C.accent5, italic: true });
  s.addNotes("Đã chạy thật trên board: ba board liên lạc hai chiều; còi, cảm biến PIR, siêu âm; chụp ảnh, quay clip, lưu lịch sử lên thẻ SD; module Bluetooth gửi và nhận hai chiều. Bản firmware Bluetooth mới đã qua 37 kiểm thử tự động trên máy tính.\n\nCòn phải làm: nạp bản Bluetooth lên board và test đầy đủ bằng app Android; chiều đi vào của chức năng ra vào; màn hình LCD đôi khi hiện ký tự lạ lúc còi hú, cần thêm tụ lọc nguồn.\n\nGhi chú cho người nói: cập nhật slide này sau khi test bản Bluetooth trên board. (≈45 giây)");

  // ---------- 11. demo ----------
  s = content("Demo trực tiếp", "Kết quả");
  const demo = [["status", "Xem trạng thái hệ thống"], ["arm", "Bật báo động"], ["Vẫy tay", "Trước cảm biến PIR"], ["Còi + cảnh báo", "Còi hú, app nhận tin cảnh báo và tên file ảnh"], ["disarm", "Tắt báo động"]];
  const dw2 = (W - 2 * M - 4 * 0.3) / 5;
  demo.forEach(([h, t], i) => {
    const x = M + i * (dw2 + 0.3);
    card(s, x, 1.8, dw2, 2.9, i === 3 ? "FBECEC" : HEX.lt1, "Demo " + h);
    T(s, String(i + 1), { x: x + 0.3, y: 2.0, w: 1, h: 0.8, fontSize: 40, bold: true, color: i === 3 ? C.accent1 : C.accent4 });
    T(s, h, { x: x + 0.3, y: 2.9, w: dw2 - 0.5, h: 0.5, fontSize: 18, bold: true, fontFace: /^[a-z]+$/.test(h) ? "Courier New" : undefined });
    T(s, t, { x: x + 0.3, y: 3.45, w: dw2 - 0.5, h: 1.1, fontSize: 15, color: C.accent5 });
  });
  card(s, M, 5.1, W - 2 * M, 1.3, HEX.lt2, "Luu y demo");
  badge(s, I.play, M + 0.3, 5.3, 0.9, HEX.accent2, "Luu y");
  T(s, [{ text: "Trước khi demo: ", options: { bold: true } }, { text: "kết nối app Bluetooth và gõ lệnh time để đặt giờ. Ảnh, clip xem lại từ thẻ SD sau demo." }], { x: M + 1.45, y: 5.2, w: W - 2 * M - 1.75, h: 1.1, fontSize: 16, valign: "middle" });
  s.addNotes("Demo khoảng 2 phút: gõ status, rồi arm, vẫy tay trước PIR, còi hú, app nhận tin xâm nhập rồi tên file ảnh, cuối cùng gõ disarm.\n\nChuẩn bị trước: điện thoại đã kết nối HC-05, đã đặt giờ bằng lệnh time, thẻ SD đã cắm. Lưu ý UNO chờ 30 giây sau khi cấp nguồn mới báo cảm biến.");

  // ---------- 12. kết ----------
  s = pres.addSlide({ masterName: "Bia toi", sectionTitle: "Kết quả" });
  s.addText("Cảm ơn đã lắng nghe", { placeholder: "title" });
  s.addText("Cảm ơn thầy cô và các bạn\nMời mọi người đặt câu hỏi", { placeholder: "body" });
  badge(s, I.cam, 9.7, 2.4, 2.2, HEX.accent1, "Camera");
  s.addNotes("Tóm lại, với ba board giá rẻ, hai cảm biến và một module Bluetooth, nhóm em đã làm được một hệ thống phát hiện, cảnh báo, ghi bằng chứng và điều khiển bằng điện thoại, chạy độc lập không cần Internet. Cảm ơn thầy cô và các bạn đã lắng nghe.\n\nCâu hỏi hay gặp:\n- Sao không dùng một board? ESP32-CAM gần như hết chân trống; UNO hợp với cảm biến và còi 5V. Tách ra thì lỗi ở một phần dễ khoanh vùng.\n- Sao bỏ WiFi? Hệ thống chạy độc lập, không phụ thuộc mạng nhà hay Internet. Đổi lại, không còn xem video trực tiếp và chỉ điều khiển trong tầm Bluetooth.\n- Có báo giả không? PIR có thể báo giả do nhiệt. Firmware lọc nhiễu (ổn định 0,3 giây, hai lần báo cách ít nhất 5 giây) và giới hạn 1 cảnh báo mỗi phút. Hướng cải tiến: so hai khung hình camera.\n- Người lạ điều khiển được không? Hiện ai ở gần kết nối được module đều ra lệnh được; hướng cải tiến là thêm mã PIN cho lệnh.\n- Xem ảnh, clip ở đâu? Tháo thẻ SD cắm máy tính; clip dạng AVI mở bằng VLC.\n- Mất điện thì sao? Trạng thái bật/tắt báo động được giữ, nhưng phải đặt lại giờ bằng lệnh time.");

  await pres.writeFile({ fileName: OUT });
  await applyTheme(OUT, THEME);
  console.log("OK", OUT);
})().catch((e) => { console.error(e); process.exit(1); });
