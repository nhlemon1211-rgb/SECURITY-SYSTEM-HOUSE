// Sinh docs/HUONG-DAN-SINH-VIEN.docx — hướng dẫn sử dụng cho sinh viên (bản Bluetooth 2026-11-13).
// Nội dung theo docs/HUONG-DAN-SU-DUNG.md + firmware/nodemcu/src/main.cpp (lệnh, thông báo).
// Chạy: NODE_PATH=<thư mục có docx>/node_modules node tools/build_guide_docx.js
const fs = require("fs");
const path = require("path");
const {
  Document, Packer, Paragraph, TextRun, HeadingLevel, Table, TableRow, TableCell, WidthType,
  AlignmentType, BorderStyle, ShadingType, LevelFormat, Footer, PageNumber,
} = require("docx");

const OUT = path.join(__dirname, "..", "docs", "HUONG-DAN-SINH-VIEN.docx");
const FONT = "Calibri";
const MONO = "Courier New";
const ACCENT = "2F7FC1";
const GRID = "DDE2E8";

// "chữ thường **đậm** `lệnh`" → các TextRun
function runs(text, base = {}) {
  const out = [];
  const re = /(\*\*[^*]+\*\*|`[^`]+`)/g;
  let last = 0, m;
  while ((m = re.exec(text))) {
    if (m.index > last) out.push(new TextRun({ text: text.slice(last, m.index), ...base }));
    const t = m[0];
    if (t.startsWith("**")) out.push(new TextRun({ text: t.slice(2, -2), bold: true, ...base }));
    else out.push(new TextRun({ text: t.slice(1, -1), font: MONO, color: ACCENT, ...base }));
    last = m.index + t.length;
  }
  if (last < text.length) out.push(new TextRun({ text: text.slice(last), ...base }));
  return out;
}
const P = (t, o = {}) => new Paragraph({ children: runs(t), spacing: { after: 120 }, ...o });
const H1 = (t) => new Paragraph({ text: t, heading: HeadingLevel.HEADING_1, spacing: { before: 320, after: 160 } });
const H2 = (t) => new Paragraph({ text: t, heading: HeadingLevel.HEADING_2, spacing: { before: 200, after: 120 } });
const bullet = (t) => new Paragraph({ children: runs(t), numbering: { reference: "dot", level: 0 }, spacing: { after: 60 } });
let listId = 0;
const steps = (items) => { const ref = "step" + ++listId; numberingConfigs.push(stepConfig(ref)); return items.map((t) => new Paragraph({ children: runs(t), numbering: { reference: ref, level: 0 }, spacing: { after: 80 } })); };
const note = (t, fill = "FDF4E6") => new Table({
  width: { size: 100, type: WidthType.PERCENTAGE },
  rows: [new TableRow({ children: [new TableCell({ shading: { type: ShadingType.CLEAR, fill, color: "auto" }, margins: { top: 120, bottom: 120, left: 160, right: 160 }, borders: noBorders(), children: [P(t, { spacing: { after: 0 } })] })] })],
});
function noBorders() { const n = { style: BorderStyle.NONE, size: 0, color: "FFFFFF" }; return { top: n, bottom: n, left: n, right: n }; }
function table(head, rows, widths) {
  const b = { style: BorderStyle.SINGLE, size: 4, color: GRID };
  const borders = { top: b, bottom: b, left: b, right: b };
  const cell = (t, i, isHead) => new TableCell({
    width: { size: widths[i], type: WidthType.PERCENTAGE }, borders,
    shading: isHead ? { type: ShadingType.CLEAR, fill: "232B36", color: "auto" } : undefined,
    margins: { top: 80, bottom: 80, left: 120, right: 120 },
    children: [new Paragraph({ children: isHead ? [new TextRun({ text: t, bold: true, color: "FFFFFF" })] : runs(t) })],
  });
  return new Table({
    width: { size: 100, type: WidthType.PERCENTAGE },
    rows: [new TableRow({ tableHeader: true, children: head.map((t, i) => cell(t, i, true)) }), ...rows.map((r) => new TableRow({ children: r.map((t, i) => cell(t, i, false)) }))],
  });
}
const gap = () => new Paragraph({ text: "", spacing: { after: 120 } });
const stepConfig = (reference) => ({ reference, levels: [{ level: 0, format: LevelFormat.DECIMAL, text: "%1.", alignment: AlignmentType.LEFT, style: { paragraph: { indent: { left: 440, hanging: 300 } } } }] });
const numberingConfigs = [{ reference: "dot", levels: [{ level: 0, format: LevelFormat.BULLET, text: "•", alignment: AlignmentType.LEFT, style: { paragraph: { indent: { left: 440, hanging: 260 } } } }] }];

const body = [
  new Paragraph({ children: [new TextRun({ text: "Hướng dẫn sử dụng", size: 48, bold: true })], spacing: { after: 60 } }),
  new Paragraph({ children: [new TextRun({ text: "Hệ thống Camera An ninh ESP32 — bản Bluetooth", size: 30, color: ACCENT })], spacing: { after: 200 } }),
  note("Tài liệu dành cho sinh viên vận hành và demo đồ án. Bản này **không dùng WiFi/Internet**: mọi lệnh và thông báo đi qua Bluetooth giữa điện thoại Android và hệ thống. Ảnh, clip lưu trên **thẻ microSD**.", "EAF2FA"),

  H1("1. Hệ thống gồm những gì"),
  table(["Thiết bị", "Vai trò"], [
    ["**Arduino UNO**", "Đọc cảm biến chuyển động PIR và cảm biến siêu âm SRF05, điều khiển còi, hiện trạng thái lên màn hình LCD."],
    ["**NodeMCU-32**", "Bộ não: quyết định báo động, nhận biết đi vào hay đi ra, giữ giờ, nhận lệnh và gửi mọi thông báo qua Bluetooth."],
    ["**ESP32-CAM**", "Camera: chụp ảnh, quay clip, ghi lịch sử vào thẻ microSD."],
    ["**Module Bluetooth \"HC-05\"**", "Cắm vào NodeMCU, là cầu nối với điện thoại (loại Bluetooth LE)."],
    ["**Điện thoại Android**", "Cài app **Serial Bluetooth Terminal** để gõ lệnh và nhận thông báo."],
  ], [30, 70]),

  H1("2. Chuẩn bị trước khi dùng"),
  ...steps([
    "Kiểm tra dây theo sơ đồ đấu nối của nhóm. Quan trọng nhất: **ba board nối chung GND**.",
    "Cắm **thẻ microSD** (định dạng FAT32) vào ESP32-CAM. Không có thẻ thì không lưu được ảnh, clip, lịch sử.",
    "Cấp nguồn cho cả ba board. Chờ khoảng **30 giây**: trong thời gian này UNO chưa báo cảm biến, để tránh hú còi nhầm lúc mới bật.",
    "Trên điện thoại Android: cài app **Serial Bluetooth Terminal** (tác giả Kai Morich) từ Google Play, bật **Bluetooth** và **Vị trí** (Android cần quyền vị trí để tìm thiết bị Bluetooth LE).",
  ]),

  H1("3. Kết nối điện thoại với hệ thống"),
  ...steps([
    "Mở app, bấm menu ☰ → **Devices**.",
    "Chọn tab **Bluetooth LE** (không phải Bluetooth Classic) → bấm **Scan**.",
    "Chọn thiết bị tên **HC-05**.",
    "Bấm nút kết nối trên thanh trên cùng, chờ dòng **Connected**.",
    "Vào Settings của app: mục **Send** chọn Newline = `CR+LF`; mục **Receive** chọn Charset = `UTF-8` để hiện đúng tiếng Việt.",
    "Gõ `help` rồi gửi. Nếu app hiện danh sách lệnh là đã kết nối thành công.",
  ]),
  note("**Bước bắt buộc: đặt giờ.** Hệ thống không có Internet nên không tự biết giờ. Sau mỗi lần bật nguồn, gõ lệnh `time` kèm ngày giờ hiện tại, ví dụ `time 2026-11-20 08:00`. Chưa đặt giờ thì lịch sử chỉ ghi kiểu `uptime+120s` (số giây kể từ lúc bật)."),
  gap(),
  P("**Mẹo:** app có các nút **Macro (M1, M2…)** ở dưới màn hình. Giữ lâu một nút để gán lệnh hay dùng, ví dụ M1 = `arm`, M2 = `disarm`, M3 = `status`, M4 = `snap`. Khi demo chỉ cần bấm nút."),

  H1("4. Các lệnh"),
  P("Gõ mỗi lệnh trên một dòng rồi bấm gửi. Không phân biệt chữ hoa, chữ thường."),
  table(["Lệnh", "Tác dụng"], [
    ["`arm`", "**Bật** báo động (khi đi vắng)."],
    ["`disarm`", "**Tắt** báo động, đồng thời tắt còi nếu đang hú."],
    ["`status`", "Xem trạng thái: báo động bật/tắt, còi, liên lạc giữa các board, giờ, camera, thẻ SD, cảm biến."],
    ["`snap`", "Chụp 1 ảnh, lưu thẻ SD, app báo tên file."],
    ["`clip`", "Quay clip khoảng 10 giây, lưu thẻ SD, app báo tên file khi xong."],
    ["`siren on` / `siren off`", "Bật / tắt còi bằng tay."],
    ["`history` hoặc `history 20`", "Xem các sự kiện gần nhất trên thẻ SD (mặc định 10, tối đa 30)."],
    ["`notify on` / `notify off`", "Bật / tắt thông báo thường. Cảnh báo xâm nhập và lỗi liên lạc **luôn** được gửi."],
    ["`time 2026-11-20 08:00`", "Đặt giờ (giờ Việt Nam)."],
    ["`help`", "Hiện danh sách lệnh."],
  ], [35, 65]),

  H1("5. Hệ thống tự báo gì lên điện thoại"),
  table(["Khi nào", "App nhận được"], [
    ["Đang **bật báo động**, có người cử động trước PIR hoặc lại gần cảm biến siêu âm", "Tin **XÂM NHẬP**, còi hú khoảng 30 giây, sau đó tên file ảnh và clip. Tối đa 1 cảnh báo mỗi phút."],
    ["Đang **tắt báo động**, có chuyển động hoặc người lại gần; có người đi vào/đi ra", "Tin chữ báo có hoạt động, tối đa 1 tin mỗi phút cho mỗi loại. Tắt bằng `notify off`."],
    ["Bật/tắt báo động, còi hú/tắt", "Tin xác nhận."],
    ["Mất hoặc có lại liên lạc với UNO hay ESP32-CAM", "Tin cảnh báo mất liên lạc / đã kết nối lại."],
  ], [45, 55]),
  gap(),
  bullet("Điện thoại **phải đang kết nối** mới nhận được tin. Tin lúc mất kết nối không gửi lại; dùng `history` để xem lại."),
  bullet("Xem ảnh và clip: tắt nguồn, tháo thẻ SD, cắm vào máy tính. Clip là file `.avi`, mở bằng phần mềm **VLC**."),
  bullet("Trạng thái bật/tắt báo động được giữ khi mất điện; **giờ thì không**, phải đặt lại bằng `time`."),

  H1("6. Kịch bản demo gợi ý (khoảng 2 phút)"),
  ...steps([
    "Trước giờ demo: bật nguồn, chờ 30 giây, kết nối app, gõ `time …` để đặt giờ.",
    "Gõ `status`: cho mọi người thấy trạng thái hệ thống.",
    "Gõ `arm`: app báo đã bật báo động.",
    "Vẫy tay trước cảm biến PIR: còi hú, app nhận tin XÂM NHẬP, sau đó là tên file ảnh.",
    "Gõ `disarm`: còi tắt, app báo đã tắt báo động.",
    "(Tuỳ chọn) gõ `history 5` để xem sự kiện vừa ghi.",
  ]),

  H1("7. Gặp sự cố"),
  table(["Hiện tượng", "Cách xử lý"], [
    ["App không tìm thấy HC-05", "Tìm ở tab **Bluetooth LE**, không phải Classic. Bật Vị trí trên Android. Kiểm tra module Bluetooth có đèn sáng/nháy."],
    ["Kết nối được nhưng gõ lệnh không thấy trả lời", "Kiểm tra Settings → Send có thêm newline (`CR+LF`). Kiểm tra dây module Bluetooth với NodeMCU."],
    ["Chữ tiếng Việt hoặc ký hiệu bị lỗi", "Settings → Receive → Charset chọn `UTF-8`."],
    ["Báo mất liên lạc ESP32-CAM", "Kiểm tra dây giữa NodeMCU và ESP32-CAM, dây GND chung, nguồn của ESP32-CAM."],
    ["`snap`/`clip` báo lỗi", "Thẻ SD đã cắm, đúng định dạng FAT32 chưa? Camera có cắm chắc vào đế không?"],
    ["Lịch sử ghi `uptime+…s`", "Chưa đặt giờ: gõ `time YYYY-MM-DD HH:MM`."],
    ["Báo chuyển động liên tục dù không có ai", "Hai biến trở trên cảm biến PIR (Time, Sensitivity) đang để quá lớn: vặn về mức nhỏ nhất."],
  ], [35, 65]),

  H1("8. Lưu ý an toàn"),
  bullet("Hiện **chưa có mật khẩu lệnh**: ai ở gần và kết nối được HC-05 đều ra lệnh được. Khi demo, để ý không cho người khác kết nối cùng lúc."),
  bullet("Không cắm/rút dây khi đang cấp nguồn. Tín hiệu từ UNO (5V) sang NodeMCU (3,3V) phải đi qua mạch chia áp, đừng nối thẳng."),
  bullet("Còi có thể to: báo trước cho mọi người trước khi demo."),
  gap(),
  note("Tình trạng (13/11/2026): firmware bản Bluetooth đã viết xong và qua kiểm thử tự động trên máy tính, **chưa test đầy đủ trên board thật**. Một số tên mục trong app có thể khác chút tuỳ phiên bản app.", "FBECEC"),
];

const doc = new Document({
  creator: "esp32-security-cam",
  title: "Hướng dẫn sử dụng — Camera An ninh ESP32 (Bluetooth)",
  styles: {
    default: { document: { run: { font: FONT, size: 22 } } },
    paragraphStyles: [
      { id: "Heading1", name: "Heading 1", basedOn: "Normal", next: "Normal", quickFormat: true, run: { size: 30, bold: true, color: "1C2128", font: FONT } },
      { id: "Heading2", name: "Heading 2", basedOn: "Normal", next: "Normal", quickFormat: true, run: { size: 26, bold: true, color: "1C2128", font: FONT } },
    ],
  },
  numbering: { config: numberingConfigs },
  sections: [{
    properties: { page: { margin: { top: 1134, bottom: 1134, left: 1134, right: 1134 } } },
    footers: { default: new Footer({ children: [new Paragraph({ alignment: AlignmentType.RIGHT, children: [new TextRun({ text: "Camera An ninh ESP32 · trang ", color: "6B7480", size: 18 }), new TextRun({ children: [PageNumber.CURRENT], color: "6B7480", size: 18 })] })] }) },
    children: body,
  }],
});
Packer.toBuffer(doc).then((b) => { fs.writeFileSync(OUT, b); console.log("OK", OUT); });
