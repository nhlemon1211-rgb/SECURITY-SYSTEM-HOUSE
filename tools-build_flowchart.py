"""Sinh docs/flowchart-bluetooth.drawio (flowchart bản Bluetooth, theo hướng dẫn vẽ flowchart của giảng viên).
Khung + chữ tiếng Anh giữ theo bản SV vẽ; sửa: bỏ web/Telegram, nhánh nào cũng về END, có Input lệnh điều khiển,
nhãn board trong ô. Logic theo firmware/nodemcu/src/main.cpp + lib/core (EventManager, DirectionDetector).
Xuất ảnh: drawio -x -f png -s 2 -o docs/flowchart-bluetooth.png docs/flowchart-bluetooth.drawio"""
from pathlib import Path
from xml.sax.saxutils import escape

OUT = Path(__file__).resolve().parent.parent / "docs" / "flowchart-bluetooth.drawio"

BASE = "whiteSpace=wrap;html=1;fontFamily=Arial;fontSize=14;strokeWidth=2;"
STY = {
    "term": BASE + "rounded=1;arcSize=50;fillColor=#C8E6C9;strokeColor=#2E7D32;fontStyle=1;fontSize=18;",
    "proc": BASE + "rounded=0;fillColor=#BBDEFB;strokeColor=#1565C0;",
    "dec": BASE + "rhombus;fillColor=#FFE082;strokeColor=#F9A825;",
    "in": BASE + "shape=parallelogram;perimeter=parallelogramPerimeter;size=0.08;fillColor=#E1BEE7;strokeColor=#6A1B9A;",
    "out": BASE + "shape=parallelogram;perimeter=parallelogramPerimeter;size=0.08;fillColor=#F8BBD0;strokeColor=#C62828;",
    "conn": BASE + "ellipse;fillColor=#F5F5F5;strokeColor=#000000;",
    "title": "text;html=1;fontFamily=Arial;fontSize=22;fontStyle=1;align=center;verticalAlign=middle;",
    "note": "text;html=1;fontFamily=Arial;fontSize=13;fontStyle=2;align=left;verticalAlign=top;whiteSpace=wrap;fontColor=#1565C0;",
}
EDGE = "edgeStyle=orthogonalEdgeStyle;rounded=0;html=1;endArrow=block;endFill=1;strokeWidth=2;fontFamily=Arial;fontSize=14;fontStyle=1;"

MX = 560   # cột chính (tâm)
RX = 1030  # cột phải (tâm)
BUS = 1280  # đường gom bên phải
LOOP = 70   # đường lặp bên trái

# id: (kiểu, chữ, tâm x, tâm y, rộng, cao)
N = {
    "title": ("title", "SMART HOME SECURITY SYSTEM FLOWCHART (Bluetooth version)", MX + 200, 30, 900, 40),
    "start": ("term", "START", MX, 80, 170, 56),
    "init": ("proc", "Initialize the three boards:<br>UNO (PIR, SRF05, LCD, buzzer) · NodeMCU (BLE module, UART)<br>ESP32-CAM (camera, SD card)", MX, 185, 520, 84),
    "read": ("in", "Read sensor messages from Arduino UNO<br><i>(NodeMCU)</i>", MX, 300, 440, 66),
    "d1": ("dec", "PIR, DOOR or NEAR<br>received?", MX, 425, 290, 110),
    "dir": ("proc", "Check PIR and DOOR order within 4 seconds:<br>DOOR → PIR: log entry; PIR → DOOR: log exit<br>(history saved to SD, notice sent to the Bluetooth app)<br>Ignore new direction events for the next 4 seconds", MX, 570, 520, 104),
    "d2": ("dec", "PIR or NEAR<br>detected?", MX, 715, 270, 110),
    "d3": ("dec", "Is security mode on?", MX, 865, 270, 110),
    "odis": ("out", "Send an activity notification to the Bluetooth app<br>if enabled (max 1 per minute);<br>do not trigger the siren", RX, 865, 420, 90),
    "d4": ("dec", "First alert since arming<br>or 60 seconds after<br>the last alert?", MX, 1025, 320, 130),
    "ocool": ("out", "ESP32-CAM saves an event photo<br>and history record to SD;<br>do not trigger the siren again", RX, 1025, 420, 90),
    "oalert": ("out", "Send an INTRUSION alert to the Bluetooth app<br>and the ALERT command to ESP32-CAM <i>(NodeMCU)</i>", MX, 1180, 500, 76),
    "osiren": ("out", "Turn on the siren for 30 seconds<br>and update the LCD <i>(UNO)</i>", MX, 1290, 440, 70),
    "ocam": ("out", "Take a photo, record a 10-second clip, save both to SD<br>and send the file names to the Bluetooth app <i>(ESP32-CAM)</i>", MX, 1400, 520, 76),
    "merge": ("conn", "", MX, 1495, 34, 34),
    "incmd": ("in", "Read commands from the Bluetooth app<br>(arm, disarm, status, snap, clip, siren, history, time)", MX, 1585, 520, 70),
    "d5": ("dec", "New command<br>received?", MX, 1710, 270, 110),
    "pcmd": ("proc", "Execute the command<br>and reply via Bluetooth", RX, 1710, 330, 70),
    "pchk": ("proc", "Check timers (siren off after 30 s) and board links;<br>warn via Bluetooth if UNO or ESP32-CAM is silent for 5 s", MX, 1850, 540, 80),
    "end": ("term", "END", MX, 1965, 170, 56),
    "note": ("note", "END = end of one processing cycle.<br>The system then repeats from \"Read sensor messages\" and never stops.", MX + 420, 1950, 470, 50),
}


def geo(n):
    _, _, cx, cy, w, h = N[n]
    return cx - w / 2, cy - h / 2, w, h


cells = []
for nid, (kind, text, *_r) in N.items():
    x, y, w, h = geo(nid)
    cells.append(f'<mxCell id="{nid}" value="{escape(text, {chr(34): "&quot;"})}" style="{STY[kind]}" vertex="1" parent="1">'
                 f'<mxGeometry x="{x:.0f}" y="{y:.0f}" width="{w:.0f}" height="{h:.0f}" as="geometry"/></mxCell>')

eid = 0


def edge(src, dst, label="", ex=None, en=None, pts=(), near=False):
    global eid
    eid += 1
    st = EDGE
    if ex: st += f"exitX={ex[0]};exitY={ex[1]};exitDx=0;exitDy=0;"
    if en: st += f"entryX={en[0]};entryY={en[1]};entryDx=0;entryDy=0;"
    p = "".join(f'<mxPoint x="{a}" y="{b}"/>' for a, b in pts)
    arr = f'<Array as="points">{p}</Array>' if pts else ""
    # near: nhãn sát đầu ra của hình thoi (đường gom bên phải dài, nhãn mặc định trôi xuống giữa)
    g = '<mxGeometry x="-0.88" relative="1" as="geometry"><mxPoint as="offset" y="-12"/>' if near else '<mxGeometry relative="1" as="geometry">'
    cells.append(f'<mxCell id="e{eid}" value="{escape(label)}" style="{st}" edge="1" parent="1" source="{src}" target="{dst}">'
                 f'{g}{arr}</mxGeometry></mxCell>')


DOWN, UP, RIGHT, LEFT = (0.5, 1), (0.5, 0), (1, 0.5), (0, 0.5)
my = N["merge"][3]
edge("start", "init", ex=DOWN, en=UP)
edge("init", "read", ex=DOWN, en=UP)
edge("read", "d1", ex=DOWN, en=UP)
edge("d1", "dir", "Yes", DOWN, UP)
edge("d1", "merge", "No", RIGHT, RIGHT, [(BUS, N["d1"][3]), (BUS, my)], near=True)
edge("dir", "d2", ex=DOWN, en=UP)
edge("d2", "d3", "Yes", DOWN, UP)
edge("d2", "merge", "No (DOOR)", RIGHT, RIGHT, [(BUS, N["d2"][3]), (BUS, my)], near=True)
edge("d3", "d4", "Yes", DOWN, UP)
edge("d3", "odis", "No", RIGHT, LEFT)
edge("odis", "merge", "", RIGHT, RIGHT, [(BUS, N["odis"][3]), (BUS, my)])
edge("d4", "oalert", "Yes", DOWN, UP)
edge("d4", "ocool", "No", RIGHT, LEFT)
edge("ocool", "merge", "", RIGHT, RIGHT, [(BUS, N["ocool"][3]), (BUS, my)])
edge("oalert", "osiren", ex=DOWN, en=UP)
edge("osiren", "ocam", ex=DOWN, en=UP)
edge("ocam", "merge", ex=DOWN, en=UP)
edge("merge", "incmd", ex=DOWN, en=UP)
edge("incmd", "d5", ex=DOWN, en=UP)
edge("d5", "pcmd", "Yes", RIGHT, LEFT)
edge("d5", "pchk", "No", DOWN, UP)
edge("pcmd", "pchk", "", DOWN, RIGHT, [(RX, N["pchk"][3])])
edge("pchk", "end", ex=DOWN, en=UP)
edge("end", "read", "Repeat", LEFT, LEFT, [(LOOP, N["end"][3]), (LOOP, N["read"][3])])

xml = ('<mxfile host="drawio"><diagram name="Flowchart Bluetooth"><mxGraphModel dx="1400" dy="2100" grid="0" '
       'page="1" pageWidth="1400" pageHeight="2100" background="#FFFFFF"><root><mxCell id="0"/><mxCell id="1" parent="0"/>'
       + "".join(cells) + "</root></mxGraphModel></diagram></mxfile>")
OUT.write_text(xml, encoding="utf-8")
print("OK", OUT)
