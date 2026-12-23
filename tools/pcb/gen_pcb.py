"""
gen_pcb.py -- writes the LineGuard schematic and board for Altium Designer.
gen_pcb.py —— 生成 LineGuard 的原理图和电路板文件，供 Altium Designer 使用。

Output (hardware/pcb/) / 输出（hardware/pcb/）:
  lineguard.sch, lineguard.brd   EAGLE 6.4 XML. Altium Designer 15:
                                 File > Import Wizard > "EAGLE Projects and Designs".
                                 EAGLE 6.4 XML。在 Altium Designer 15 中用
                                 File > Import Wizard > "EAGLE Projects and Designs" 导入。
  lineguard.net                  Protel netlist, to cross-check connectivity in Altium.
                                 Protel 网表，用于在 Altium 中核对连接。
  lineguard_board.svg            top view of the placed board / 已布局电路板的顶视图
  lineguard_product.svg          drawing of the finished device / 成品示意图
  check_report.txt               results of the checks below / 下列检查的结果

Checks / 检查: every pin has a pad, every net has >= 2 pads, MCU nets match
hardware/pin_map.csv, parts match hardware/bom.csv, no courtyard overlaps,
all parts on the board, and >= 3 mm between telephone-line copper and
low-voltage copper.
每个引脚都有焊盘，每个网络至少 2 个焊盘，单片机网络与 pin_map.csv 一致，器件与
bom.csv 一致，器件占位区不重叠，所有器件在板内，电话线侧铜与低压侧铜之间 ≥ 3 mm。

Run / 运行:  python tools/pcb/gen_pcb.py      (Python 3.8+, standard library only)
"""

import csv
import json
import math
import os
import re
import sys
from xml.sax.saxutils import escape

HERE = os.path.dirname(os.path.abspath(__file__))
ROOT = os.path.normpath(os.path.join(HERE, "..", ".."))
OUT = os.path.join(ROOT, "hardware", "pcb")
sys.path.insert(0, HERE)

import pcb_lib as L          # noqa: E402
import pcb_design as D       # noqa: E402

# ---------------------------------------------------------------------------
# 1. Datasheet data / 数据手册数据
# ---------------------------------------------------------------------------
with open(os.path.join(HERE, "datasheet_pins.json"), encoding="utf-8") as f:
    DS = json.load(f)
for name, spec in DS["packages"].items():
    pads = [L.tht(p[0], p[1], p[2], p[3], p[4], square=(len(p) > 5 and p[5])) for p in spec["pads"]]
    L.add(L.Package(name, pads, tuple(spec["body"]), spec["desc"]))
D.apply_datasheet_pins(DS["pins"])

BOARD_W, BOARD_H = 170.0, 120.0
ISO_X = 58.0          # line side is left of this x / 此 x 左边为电话线侧
CLEARANCE = 3.0       # docs/04 §4.1

LINE_NETS = {"J1_T", "J1_R", "LT", "LR", "RING_A", "RING_B", "RING_C", "RING_D", "SENSE_AC", "SENSE_P",
             "SENSE_N", "SENSE_Z", "SENSE_LED", "HOOK_T", "HOLD_P", "HOLD_N", "HOLD_B", "HOLD_E", "LOOP_LED",
             "AUD_P", "PH_T", "PH_R"}
# Parts allowed below the clearance (none now; K3's NO-to-NC pads are 3.2 mm apart).
# 允许低于间距要求的器件（目前没有；K3 常开与常闭焊盘相距 3.2 mm）。
CLEARANCE_EXEMPT_PARTS = set()
# Pins deliberately left open / 有意悬空的引脚
NO_CONNECT = {("K1", "NC1"), ("K1", "NC2"), ("K2", "NC1"), ("K2", "NC2"),
              ("T1", "K1"), ("T1", "K4"), ("T1", "K5"), ("T1", "K8"), ("J1", "1"), ("J1", "4"), ("J2", "1"), ("J2", "4"),
              ("J1", "PEG1"), ("J1", "PEG2"), ("J2", "PEG1"), ("J2", "PEG2"), ("S2", "3"), ("H1", "MH"),
              ("H2", "MH"), ("H3", "MH"), ("H4", "MH")}

# ---------------------------------------------------------------------------
# 2. Board placement / 电路板布局
# ---------------------------------------------------------------------------
# Fixed positions (x, y, rotation in degrees) / 固定位置（x, y, 旋转角度）
FIXED = {
    "H1": (5, 5, 0), "H2": (165, 5, 0), "H3": (5, 115, 0), "H4": (165, 115, 0),
    # line side / 电话线侧
    "J1": (10, 100, 270), "J2": (10, 20, 270),
    "F1": (26, 113, 0), "F2": (26, 105, 0), "D1": (38, 109, 90),
    # parts across the isolation line: line pins left, low-voltage pins right
    # 跨越隔离线的器件：线路侧引脚在左，低压侧引脚在右
    "T1": (ISO_X, 23, 0), "K3": (ISO_X - 4, 51, 0), "U7": (ISO_X, 62, 0), "K1": (ISO_X - 4, 72, 0),
    "U6": (ISO_X, 83, 0), "U8": (ISO_X, 92, 0), "K2": (ISO_X - 4, 104, 0),
    # low-voltage side / 低压侧
    "J3": (120, 107, 0), "U4": (96, 85, 0), "U3": (145, 85, 0), "U11": (145, 57, 0),
    "U1": (101, 50, 0), "J6": (155, 30, 180), "J4": (146, 13, 90),
    "J5": (100, 4, 90), "S1": (119, 6, 0), "D30": (127, 6, 0), "U9": (137, 6, 0),
}
# Regions for the remaining parts, by (block, line side?) / 其余器件按（分块，是否线路侧）放入的区域
REGIONS = {
    ("RING", True): (17, 84, 42, 100),
    ("SENSE", True): (14, 70, 42, 83),
    ("HOOK", True): (22, 30, 40, 69),
    ("RING", False): (66, 89, 82, 96),
    ("SENSE", False): (66, 80, 82, 87),
    ("HOOK", False): (66, 57, 76, 62),
    ("DRIVERS", False): (66, 63, 90, 76),
    ("SETUP", False): (77, 27, 95, 48),
    ("AUDIO", False): (77, 2, 97, 27),
    ("POWER", False): (111, 66, 126, 95),
    ("BOOST24", False): (128, 67, 162, 75),
    ("CAMERA", False): (126, 20, 152, 46),
    ("WAKE", False): (100, 14, 125, 32),
    ("MCU", False): (111, 34, 126, 65),
    ("VIDEO_RC", False): (93, 32, 110, 40),
}
# Board group different from the schematic block / 板上分组与原理图分块不同的器件:
# the video low-pass sits at PA6 (LQFP pin 31, bottom edge of U1): C43 must be at the pin (docs/06 §6.5).
# 视频低通滤波放在 PA6 旁（LQFP 第 31 脚，U1 下边）：C43 必须紧靠引脚（docs/06 §6.5）。
BOARD_GROUP = {"R74": "VIDEO_RC", "C42": "VIDEO_RC", "R75": "VIDEO_RC", "C43": "VIDEO_RC"}


def rot_pt(x, y, r):
    a = math.radians(r)
    return (x * math.cos(a) - y * math.sin(a), x * math.sin(a) + y * math.cos(a))


def rect_rot(b, r):
    pts = [rot_pt(b[0], b[1], r), rot_pt(b[2], b[1], r), rot_pt(b[2], b[3], r), rot_pt(b[0], b[3], r)]
    return (min(p[0] for p in pts), min(p[1] for p in pts), max(p[0] for p in pts), max(p[1] for p in pts))


def place():
    pos = {}
    errors = []
    for p in D.PARTS:
        if p.ref in FIXED:
            pos[p.ref] = FIXED[p.ref]
    # simple shelf packing inside each region / 区域内简单的逐行排布
    by_region = {}
    for p in D.PARTS:
        if p.ref in pos:
            continue
        by_region.setdefault((BOARD_GROUP.get(p.ref, p.block), p.line_side), []).append(p)
    for key, parts in by_region.items():
        if key not in REGIONS:
            errors.append("no region for %s (%s)" % (key, ", ".join(q.ref for q in parts)))
            continue
        x1, y1, x2, y2 = REGIONS[key]
        x, y_top, row_h = x1, y2, 0.0
        # big parts first / 大器件优先
        parts = sorted(parts, key=lambda q: -(L.PKG[q.pkg].courtyard()[2] - L.PKG[q.pkg].courtyard()[0]))
        for q in parts:
            c = L.PKG[q.pkg].courtyard(0.4)
            w, h = c[2] - c[0], c[3] - c[1]
            r = 0
            if w > (x2 - x1) and h <= (x2 - x1):
                r, w, h = 90, h, w
                c = rect_rot(c, 90)
            if x + w > x2:
                x, y_top, row_h = x1, y_top - row_h, 0.0
            if y_top - h < y1:
                errors.append("region %s full at %s" % (key, q.ref))
                break
            pos[q.ref] = (round(x - c[0], 3), round(y_top - c[3], 3), r)
            x += w
            row_h = max(row_h, h)
    return pos, errors


# ---------------------------------------------------------------------------
# 3. Connectivity / 连接关系
# ---------------------------------------------------------------------------
def nets_and_checks():
    nets, problems = {}, []
    for p in D.PARTS:
        dv = D.DEV[p.dev]
        pk = L.PKG[p.pkg]
        padnames = {pad.name for pad in pk.pads}
        pinnames = [n for n, _ in dv["pins"]]
        for pin in pinnames:
            pad = dv["pads"].get(pin)
            if pad is None:
                problems.append("%s: pin %s has no pad mapping" % (p.ref, pin))
                continue
            if pad not in padnames:
                problems.append("%s: pad %s (pin %s) not in package %s" % (p.ref, pad, pin, p.pkg))
            net = p.conn.get(pin)
            if net is None:
                if (p.ref, pin) not in D_NC():
                    problems.append("%s: pin %s is not connected" % (p.ref, pin))
                continue
            nets.setdefault(net, []).append((p.ref, pin, pad))
        for pin in p.conn:
            if pin not in pinnames:
                problems.append("%s: net on unknown pin %s" % (p.ref, pin))
        used = {dv["pads"].get(n) for n in pinnames}
        for pad in padnames - used:
            problems.append("%s: package pad %s has no pin" % (p.ref, pad))
    for n, members in nets.items():
        if len(members) < 2:
            problems.append("net %s has only one pad (%s)" % (n, members))
    return nets, problems


def D_NC():
    """Pins left open on purpose, plus the NC pin of every BAT54. / 有意悬空的引脚，以及每个 BAT54 的空脚。"""
    nc = {(p.ref, "NC_PIN") for p in D.PARTS if p.dev == "SCHOTTKY"}
    nc |= {("U1", n) for n, _ in D.DEV["MCU"]["pins"] if n.startswith("IO_")}
    return NO_CONNECT | nc


def check_pin_map(nets):
    out = []
    alias = {"ARMED": "PIR_RAIL"}
    u1 = next(p for p in D.PARTS if p.ref == "U1")
    with open(os.path.join(ROOT, "hardware", "pin_map.csv"), encoding="utf-8") as f:
        for row in csv.DictReader(f):
            pin = row["pin"]
            want = row["net"].replace("#", "_N")
            want = alias.get(want, want)
            got = u1.conn.get(pin)
            if got != want:
                out.append("pin_map: %s should be %s, design has %s" % (pin, want, got))
    return out


def expand_refs(s):
    m = re.match(r"^([A-Z]+)(\d+)-([A-Z]+)?(\d+)$", s)
    if m:
        return ["%s%d" % (m.group(1), i) for i in range(int(m.group(2)), int(m.group(4)) + 1)]
    return [s]


def check_bom():
    out = []
    refs = set()
    with open(os.path.join(ROOT, "hardware", "bom.csv"), encoding="utf-8") as f:
        for row in csv.DictReader(f):
            if row["ref"] and row["ref"] != "-":
                refs.update(expand_refs(row["ref"]))
    design = {p.ref for p in D.PARTS}
    off_board = {"CAM1", "BT1"}          # camera and cell are not on the board / 摄像头和电池不在板上
    for r in sorted(refs - design - off_board):
        out.append("bom.csv has %s, the board does not" % r)
    for r in sorted(design - refs):
        if not r.startswith("H"):
            out.append("board has %s, bom.csv does not" % r)
    return out


# ---------------------------------------------------------------------------
# 4. Geometry checks / 几何检查
# ---------------------------------------------------------------------------
def pad_world(p, pos):
    x0, y0, r = pos[p.ref]
    res = []
    for pad in L.PKG[p.pkg].pads:
        b = rect_rot(pad.bbox(), r)
        res.append((pad.name, (b[0] + x0, b[1] + y0, b[2] + x0, b[3] + y0)))
    return res


def gap(a, b):
    dx = max(0.0, max(a[0], b[0]) - min(a[2], b[2]))
    dy = max(0.0, max(a[1], b[1]) - min(a[3], b[3]))
    return math.hypot(dx, dy)


def geometry_checks(pos, nets):
    out = []
    court = {}
    for p in D.PARTS:
        x0, y0, r = pos[p.ref]
        c = rect_rot(L.PKG[p.pkg].courtyard(), r)
        court[p.ref] = (c[0] + x0, c[1] + y0, c[2] + x0, c[3] + y0)
        cc = court[p.ref]
        if cc[0] < 0 or cc[1] < 0 or cc[2] > BOARD_W or cc[3] > BOARD_H:
            # connectors may hang over the edge on purpose / 接插件可以有意伸出板边
            if not p.ref.startswith("J"):
                out.append("%s is outside the board %s" % (p.ref, tuple(round(v, 1) for v in cc)))
    refs = list(court)
    for i in range(len(refs)):
        for j in range(i + 1, len(refs)):
            a, b = court[refs[i]], court[refs[j]]
            if a[0] < b[2] and b[0] < a[2] and a[1] < b[3] and b[1] < a[3]:
                out.append("courtyards overlap: %s and %s" % (refs[i], refs[j]))
    # pad net lookup / 焊盘网络查询
    padnet = {}
    for n, members in nets.items():
        for ref, pin, pad in members:
            padnet[(ref, pad)] = n
    line_pads, low_pads = [], []
    for p in D.PARTS:
        for name, bb in pad_world(p, pos):
            n = padnet.get((p.ref, name))
            if n is None:
                continue
            (line_pads if n in LINE_NETS else low_pads).append((p.ref, name, n, bb))
    worst = (99.0, None)
    for a in line_pads:
        if a[3][2] > ISO_X + 0.5 and a[0] not in CLEARANCE_EXEMPT_PARTS:
            out.append("line-side pad %s.%s (%s) is right of the isolation line" % a[:3])
        for b in low_pads:
            if a[0] == b[0] and a[0] in CLEARANCE_EXEMPT_PARTS:
                continue
            g = gap(a[3], b[3])
            if g < worst[0]:
                worst = (g, (a[:3], b[:3]))
            if g < CLEARANCE:
                out.append("clearance %.2f mm < %.1f mm: %s.%s (%s) to %s.%s (%s)" % ((g, CLEARANCE) + a[:3] + b[:3]))
    return out, worst, court


# ---------------------------------------------------------------------------
# 5. EAGLE XML writers / EAGLE XML 输出
# ---------------------------------------------------------------------------
G = 2.54


def f(v):
    return ("%.4f" % v).rstrip("0").rstrip(".") if abs(v) > 1e-9 else "0"


LAYERS = [(1, "Top", 4), (16, "Bottom", 1), (17, "Pads", 2), (18, "Vias", 2), (19, "Unrouted", 6),
          (20, "Dimension", 15), (21, "tPlace", 7), (22, "bPlace", 7), (25, "tNames", 7), (26, "bNames", 7),
          (27, "tValues", 7), (28, "bValues", 7), (29, "tStop", 7), (30, "bStop", 7), (31, "tCream", 7),
          (32, "bCream", 7), (35, "tGlue", 7), (36, "bGlue", 7), (39, "tKeepout", 4), (40, "bKeepout", 1),
          (41, "tRestrict", 4), (42, "bRestrict", 1), (43, "vRestrict", 2), (44, "Drills", 7), (45, "Holes", 7),
          (46, "Milling", 3), (47, "Measures", 7), (48, "Document", 7), (49, "Reference", 7), (51, "tDocu", 7),
          (52, "bDocu", 7), (91, "Nets", 2), (92, "Busses", 1), (93, "Pins", 2), (94, "Symbols", 4),
          (95, "Names", 7), (96, "Values", 7), (97, "Info", 7), (98, "Guide", 6)]


def xml_head():
    s = ['<?xml version="1.0" encoding="utf-8"?>', '<!DOCTYPE eagle SYSTEM "eagle.dtd">',
         '<!-- Generated by tools/pcb/gen_pcb.py (LineGuard). Do not edit by hand: edit the generator. -->',
         '<!-- 由 tools/pcb/gen_pcb.py 生成（LineGuard）。请勿手工修改：请修改生成器。 -->',
         '<eagle version="6.4">', "<drawing>", "<settings>", '<setting alwaysvectorfont="no"/>',
         '<setting verticaltext="up"/>', "</settings>",
         '<grid distance="0.1" unitdist="inch" unit="inch" style="lines" multiple="1" display="no" '
         'altdistance="0.01" altunitdist="inch" altunit="inch"/>', "<layers>"]
    for n, name, col in LAYERS:
        s.append('<layer number="%d" name="%s" color="%d" fill="1" visible="yes" active="yes"/>' % (n, name, col))
    s.append("</layers>")
    return s


def package_xml(pk):
    s = ['<package name="%s">' % pk.name, "<description>%s</description>" % escape(pk.desc)]
    for p in pk.pads:
        if p.smd:
            s.append('<smd name="%s" x="%s" y="%s" dx="%s" dy="%s" layer="1"/>' % (escape(p.name), f(p.x), f(p.y), f(p.dx), f(p.dy)))
        else:
            s.append('<pad name="%s" x="%s" y="%s" drill="%s" diameter="%s" shape="%s"/>'
                     % (escape(p.name), f(p.x), f(p.y), f(p.drill), f(p.dia), "square" if p.square else "round"))
    b = pk.body
    for x1, y1, x2, y2 in ((b[0], b[1], b[2], b[1]), (b[2], b[1], b[2], b[3]), (b[2], b[3], b[0], b[3]),
                           (b[0], b[3], b[0], b[1])) + tuple(pk.marks):
        s.append('<wire x1="%s" y1="%s" x2="%s" y2="%s" width="0.2" layer="21"/>' % (f(x1), f(y1), f(x2), f(y2)))
    s.append('<text x="%s" y="%s" size="1" layer="25">&gt;NAME</text>' % (f(b[0]), f(b[3] + 0.5)))
    s.append('<text x="%s" y="%s" size="0.8" layer="27">&gt;VALUE</text>' % (f(b[0]), f(b[1] - 1.3)))
    s.append("</package>")
    return s


def sym_geom(dv):
    left = [n for n, side in dv["pins"] if side == "L"]
    right = [n for n, side in dv["pins"] if side == "R"]
    rows = max(len(left), len(right), 1)
    wide = 8 if max([len(n) for n, _ in dv["pins"]] + [0]) > 4 else 4     # grid units / 网格单位
    hw = wide / 2
    pins = {}
    for i, n in enumerate(left):
        pins[n] = (-(hw + 1), -i, "R0")
    for i, n in enumerate(right):
        pins[n] = ((hw + 1), -i, "R180")
    return hw, rows, pins


def symbol_xml(name, dv):
    hw, rows, pins = sym_geom(dv)
    top, bot = 1, -rows
    s = ['<symbol name="%s">' % name]
    for x1, y1, x2, y2 in ((-hw, top, hw, top), (hw, top, hw, bot), (hw, bot, -hw, bot), (-hw, bot, -hw, top)):
        s.append('<wire x1="%s" y1="%s" x2="%s" y2="%s" width="0.254" layer="94"/>' % (f(x1 * G), f(y1 * G), f(x2 * G), f(y2 * G)))
    for n, (x, y, r) in pins.items():
        s.append('<pin name="%s" x="%s" y="%s" length="short" direction="pas" rot="%s"/>' % (escape(n), f(x * G), f(y * G), r))
    s.append('<text x="%s" y="%s" size="1.778" layer="95">&gt;NAME</text>' % (f(-hw * G), f((top + 0.5) * G)))
    s.append('<text x="%s" y="%s" size="1.778" layer="96">&gt;VALUE</text>' % (f(-hw * G), f((bot - 1.2) * G)))
    s.append("</symbol>")
    return s


def devsets():
    """One EAGLE device set per (device type, package). / 每个（器件类型，封装）一个 EAGLE 器件集。"""
    ds = {}
    for p in D.PARTS:
        ds.setdefault("%s_%s" % (p.dev, p.pkg), (p.dev, p.pkg))
    return ds


def library_xml(with_symbols):
    s = ['<library name="lineguard">',
         "<description>LineGuard parts, generated by tools/pcb/gen_pcb.py / LineGuard 器件，由 gen_pcb.py 生成</description>",
         "<packages>"]
    for name in sorted({p.pkg for p in D.PARTS}):
        s += package_xml(L.PKG[name])
    s.append("</packages>")
    if with_symbols:
        s.append("<symbols>")
        for dvn in sorted({p.dev for p in D.PARTS}):
            s += symbol_xml(dvn, D.DEV[dvn])
        s.append("</symbols><devicesets>")
        for dsn, (dvn, pkg) in sorted(devsets().items()):
            dv = D.DEV[dvn]
            s.append('<deviceset name="%s" prefix="%s">' % (dsn, dv["prefix"]))
            s.append('<gates><gate name="G$1" symbol="%s" x="0" y="0"/></gates>' % dvn)
            s.append('<devices><device name="" package="%s"><connects>' % pkg)
            for pin, _ in dv["pins"]:
                s.append('<connect gate="G$1" pin="%s" pad="%s"/>' % (escape(pin), escape(dv["pads"][pin])))
            s.append('</connects><technologies><technology name=""/></technologies></device></devices></deviceset>')
        s.append("</devicesets>")
    s.append("</library>")
    return s


BLOCK_TITLES = {
    "LINE": "Line entry and protection / 线路入口与防护", "RING": "(A) Ring detector / 振铃检测",
    "SENSE": "(B) Line-idle sense / 线路空闲检测", "HOOK": "(C) Hook, holding circuit, transformer / 摘机、保持电路、线路变压器",
    "SETUP": "Setup loop (K3, 24 V) / 设置环路", "AUDIO": "Audio op-amp / 音频运放", "DRIVERS": "Relay drivers / 继电器驱动",
    "POWER": "Power / 电源", "BOOST24": "24 V boost (setup) / 24 V 升压（设置）",
    "CAMERA": "Camera: 12 V, video in, IR LEDs / 摄像头：12 V、视频输入、红外灯",
    "WAKE": "Wake-up, PIR, keys, LED, SWD / 唤醒、PIR、按键、指示灯、调试", "MCU": "STM32F429VIT6", "MECH": "Mounting holes / 安装孔",
}
BLOCK_ORDER = ["LINE", "RING", "SENSE", "HOOK", "SETUP", "AUDIO", "DRIVERS", "MCU", "POWER", "BOOST24", "CAMERA", "WAKE", "MECH"]


def schematic_layout():
    """Place symbols in columns, block after block. Returns {ref: (x, y)} in grid units and titles.
    按分块逐列放置符号。返回网格单位的 {位号: (x, y)} 和标题。"""
    col_w, col_h = 28, 100            # grid units: 71 mm wide, 254 mm tall / 网格单位
    place, titles = {}, []
    col = 0
    for blk in BLOCK_ORDER:
        parts = [p for p in D.PARTS if p.block == blk]
        if not parts:
            continue
        y = -4
        en, _, zh = BLOCK_TITLES[blk].partition(" / ")
        titles.append((col * col_w, 0, en))
        if zh:
            titles.append((col * col_w, -1.2, zh))
        for p in parts:
            _, rows, _ = sym_geom(D.DEV[p.dev])
            h = rows + 5
            if -y + h > col_h:
                col += 1
                y = -4
            place[p.ref] = (col * col_w + 11, y)
            y -= h
        col += 1
    return place, titles


def write_sch(nets):
    place, titles = schematic_layout()
    s = xml_head()
    s.append("<schematic>")
    s.append("<description>LineGuard - landline alert camera. See docs/11_pcb_altium.md. / LineGuard 电话线报警摄像机，见 docs/11_pcb_altium.zh-CN.md</description>")
    s.append("<libraries>")
    s += library_xml(True)
    s.append("</libraries>")
    s.append('<attributes/><variantdefs/><classes><class number="0" name="default" width="0" drill="0"/></classes>')
    s.append("<parts>")
    for p in D.PARTS:
        s.append('<part name="%s" library="lineguard" deviceset="%s_%s" device="" value="%s"/>' % (p.ref, p.dev, p.pkg, escape(p.value)))
    s.append("</parts>")
    s.append("<sheets><sheet><plain>")
    for x, y, t in titles:
        s.append('<text x="%s" y="%s" size="1.778" layer="97">%s</text>' % (f(x * G), f(y * G), escape(t)))
    s.append("</plain><instances>")
    for p in D.PARTS:
        x, y = place[p.ref]
        s.append('<instance part="%s" gate="G$1" x="%s" y="%s"/>' % (p.ref, f(x * G), f(y * G)))
    s.append("</instances><busses/><nets>")
    for n in sorted(nets):
        s.append('<net name="%s" class="0">' % escape(n))
        for ref, pin, _pad in nets[n]:
            p = next(q for q in D.PARTS if q.ref == ref)
            _, _, pins = sym_geom(D.DEV[p.dev])
            px, py, r = pins[pin]
            ix, iy = place[ref]
            x, y = (ix + px) * G, (iy + py) * G
            dx = -G if r == "R0" else G
            s.append("<segment>")
            s.append('<pinref part="%s" gate="G$1" pin="%s"/>' % (ref, escape(pin)))
            s.append('<wire x1="%s" y1="%s" x2="%s" y2="%s" width="0.1524" layer="91"/>' % (f(x), f(y), f(x + dx), f(y)))
            s.append('<label x="%s" y="%s" size="1.27" layer="95"%s/>' % (f(x + dx), f(y), ' rot="R180"' if r == "R0" else ""))
            s.append("</segment>")
        s.append("</net>")
    s.append("</nets></sheet></sheets></schematic></drawing></eagle>")
    with open(os.path.join(OUT, "lineguard.sch"), "w", encoding="utf-8", newline="\n") as fh:
        fh.write("\n".join(s) + "\n")


def write_brd(nets, pos):
    s = xml_head()
    s.append("<board><plain>")
    for x1, y1, x2, y2 in ((0, 0, BOARD_W, 0), (BOARD_W, 0, BOARD_W, BOARD_H), (BOARD_W, BOARD_H, 0, BOARD_H), (0, BOARD_H, 0, 0)):
        s.append('<wire x1="%s" y1="%s" x2="%s" y2="%s" width="0" layer="20"/>' % (f(x1), f(y1), f(x2), f(y2)))
    # isolation line (documentation + silkscreen) / 隔离线（文档层 + 丝印）
    y = 0.0
    while y < BOARD_H:
        s.append('<wire x1="%s" y1="%s" x2="%s" y2="%s" width="0.3" layer="21"/>' % (f(ISO_X), f(y), f(ISO_X), f(min(y + 2.0, BOARD_H))))
        y += 4.0
    s.append('<text x="14" y="0.6" size="1.4" layer="21">TELEPHONE LINE SIDE: keep 3 mm</text>')
    s.append('<text x="%s" y="0.6" size="1.4" layer="21">LOW VOLTAGE SIDE</text>' % f(ISO_X + 2))
    s.append('<text x="88" y="104" size="1.4" layer="51">LineGuard v1 - generated, unrouted</text>')
    s.append("</plain><libraries>")
    s += library_xml(False)
    s.append("</libraries>")
    s.append('<attributes/><variantdefs/><classes><class number="0" name="default" width="0" drill="0"/>'
             '<class number="1" name="LINE" width="0.6" drill="0"><clearance class="0" value="3"/></class>'
             '<class number="2" name="POWER" width="0.8" drill="0"/></classes>')
    s.append("<elements>")
    for p in D.PARTS:
        x, y, r = pos[p.ref]
        s.append('<element name="%s" library="lineguard" package="%s" value="%s" x="%s" y="%s"%s/>'
                 % (p.ref, p.pkg, escape(p.value), f(x), f(y), (' rot="R%d"' % r) if r else ""))
    s.append("</elements><signals>")
    power = {"VBAT", "3V3", "GND", "V24", "V12", "BAT_P", "BAT_N", "BOOST_IN", "CAM_IN", "IR_K", "IR_A1", "IR_A2"}
    for n in sorted(nets):
        cls = 1 if n in LINE_NETS else (2 if n in power else 0)
        s.append('<signal name="%s" class="%d">' % (escape(n), cls))
        for ref, _pin, pad in nets[n]:
            s.append('<contactref element="%s" pad="%s"/>' % (ref, escape(pad)))
        s.append("</signal>")
    s.append("</signals></board></drawing></eagle>")
    s = [x for x in s if x]
    with open(os.path.join(OUT, "lineguard.brd"), "w", encoding="utf-8", newline="\n") as fh:
        fh.write("\n".join(s) + "\n")


def write_netlist(nets):
    s = []
    for p in D.PARTS:
        s += ["[", p.ref, p.pkg, p.value, "", "", "]"]
    for n in sorted(nets):
        s += ["(", n] + ["%s-%s" % (ref, pad) for ref, _pin, pad in nets[n]] + [")"]
    with open(os.path.join(OUT, "lineguard.net"), "w", encoding="ascii", errors="replace", newline="\r\n") as fh:
        fh.write("\n".join(s) + "\n")


# ---------------------------------------------------------------------------
# 6. Pictures / 图片
# ---------------------------------------------------------------------------
def write_board_svg(pos, court):
    k = 5.0                      # px per mm / 每毫米像素
    W, H = BOARD_W * k + 40, BOARD_H * k + 70

    def X(x):
        return 20 + x * k

    def Y(y):
        return 20 + (BOARD_H - y) * k

    s = ['<svg xmlns="http://www.w3.org/2000/svg" width="%d" height="%d" viewBox="0 0 %d %d" font-family="Arial, sans-serif">' % (W, H, W, H),
         '<rect width="100%" height="100%" fill="#ffffff"/>',
         '<rect x="%s" y="%s" width="%s" height="%s" fill="#1f5f3a" stroke="#000" rx="4"/>' % (X(0), Y(BOARD_H), BOARD_W * k, BOARD_H * k),
         '<rect x="%s" y="%s" width="%s" height="%s" fill="#5f2f1f" opacity="0.35"/>' % (X(0), Y(BOARD_H), ISO_X * k, BOARD_H * k),
         '<line x1="%s" y1="%s" x2="%s" y2="%s" stroke="#ffd84a" stroke-width="2" stroke-dasharray="8,6"/>' % (X(ISO_X), Y(0), X(ISO_X), Y(BOARD_H))]
    for p in D.PARTS:
        c = court[p.ref]
        s.append('<rect x="%.1f" y="%.1f" width="%.1f" height="%.1f" fill="none" stroke="#e8e8e8" stroke-width="0.8"/>'
                 % (X(c[0]), Y(c[3]), (c[2] - c[0]) * k, (c[3] - c[1]) * k))
        for name, b in pad_world(p, pos):
            pad = next(q for q in L.PKG[p.pkg].pads if q.name == name)
            if pad.smd:
                s.append('<rect x="%.1f" y="%.1f" width="%.1f" height="%.1f" fill="#d9a441"/>' % (X(b[0]), Y(b[3]), (b[2] - b[0]) * k, (b[3] - b[1]) * k))
            else:
                cx, cy = (b[0] + b[2]) / 2, (b[1] + b[3]) / 2
                s.append('<circle cx="%.1f" cy="%.1f" r="%.1f" fill="#d9a441"/><circle cx="%.1f" cy="%.1f" r="%.1f" fill="#1f5f3a"/>'
                         % (X(cx), Y(cy), pad.dia / 2 * k, X(cx), Y(cy), pad.drill / 2 * k))
        cx, cy = (c[0] + c[2]) / 2, (c[1] + c[3]) / 2
        fs = 9 if (c[2] - c[0]) > 6 else 6
        s.append('<text x="%.1f" y="%.1f" fill="#ffffff" font-size="%d" text-anchor="middle">%s</text>' % (X(cx), Y(cy) + 3, fs, p.ref))
    s.append('<text x="%s" y="%s" font-size="14" fill="#000">LineGuard PCB %d x %d mm, top view (generated placement, not routed)</text>'
             % (X(0), Y(0) + 25, BOARD_W, BOARD_H))
    s.append('<text x="%s" y="%s" font-size="12" fill="#5f2f1f">left of the dashed line: telephone line side (keep 3 mm) / 虚线左侧：电话线侧（保持 3 mm）</text>'
             % (X(0), Y(0) + 43))
    s.append("</svg>")
    with open(os.path.join(OUT, "lineguard_board.svg"), "w", encoding="utf-8", newline="\n") as fh:
        fh.write("\n".join(s) + "\n")


def write_product_svg():
    """An illustration of the finished device (not a photo). / 成品示意图（不是照片）。"""
    s = ['<svg xmlns="http://www.w3.org/2000/svg" width="900" height="560" viewBox="0 0 900 560" font-family="Arial, sans-serif">',
         '<rect width="100%" height="100%" fill="#f4f6f8"/>',
         '<text x="450" y="34" font-size="22" text-anchor="middle" fill="#222">LineGuard - drawing of the finished device (illustration, not a photo)</text>',
         '<text x="450" y="58" font-size="15" text-anchor="middle" fill="#555">LineGuard 成品示意图（插图，不是照片）</text>',
         # box / 外壳
         '<path d="M150 130 L650 130 L730 90 L230 90 Z" fill="#dfe3e8" stroke="#555"/>',
         '<path d="M650 130 L730 90 L730 330 L650 370 Z" fill="#c9ced5" stroke="#555"/>',
         '<rect x="150" y="130" width="500" height="240" fill="#e9ecef" stroke="#555"/>',
         # PIR dome + window / PIR 透镜
         '<circle cx="250" cy="215" r="34" fill="#fbfbfb" stroke="#888"/><circle cx="250" cy="215" r="24" fill="none" stroke="#bbb"/>',
         # LED and SETUP key / 指示灯与设置键
         '<circle cx="345" cy="200" r="7" fill="#d33"/><rect x="380" y="188" width="26" height="26" rx="4" fill="#333"/>',
         # sockets on the front / 正面接口
         '<rect x="175" y="300" width="40" height="34" fill="#222"/><rect x="240" y="300" width="40" height="34" fill="#222"/>',
         '<circle cx="330" cy="317" r="15" fill="#e8c500" stroke="#444"/><circle cx="330" cy="317" r="5" fill="#444"/>',
         '<circle cx="405" cy="317" r="13" fill="#333"/><circle cx="405" cy="317" r="4" fill="#bbb"/>',
         '<rect x="470" y="308" width="30" height="16" rx="3" fill="#444"/>',
         '<rect x="560" y="305" width="36" height="22" rx="3" fill="#666"/><rect x="566" y="309" width="12" height="14" fill="#ddd"/>',
         # camera on a cable / 线缆连接的摄像头
         '<rect x="760" y="380" width="90" height="56" rx="8" fill="#2c3238"/><circle cx="850" cy="408" r="20" fill="#111" stroke="#666"/>',
         '<circle cx="850" cy="408" r="9" fill="#3a5f8a"/>',
         '<path d="M330 332 C 330 420, 600 430, 760 400" fill="none" stroke="#e8c500" stroke-width="4"/>',
         '<path d="M405 330 C 410 440, 620 450, 762 425" fill="none" stroke="#222" stroke-width="3"/>',
         # phone and USB cables / 电话线和 USB 线
         '<path d="M195 334 C 190 400, 120 430, 70 455" fill="none" stroke="#bbb" stroke-width="4"/>',
         '<path d="M260 334 C 260 420, 220 470, 170 505" fill="none" stroke="#bbb" stroke-width="4"/>',
         '<path d="M485 324 C 500 380, 520 420, 545 455" fill="none" stroke="#333" stroke-width="3"/>']
    labels = [(250, 165, "PIR sensor / PIR 传感器"), (345, 180, "LED"), (393, 180, "SETUP"),
              (195, 352, "LINE"), (260, 352, "PHONE"), (330, 352, "VIDEO IN"), (405, 352, "12 V OUT"),
              (485, 352, "USB (charge)"), (578, 352, "ARM switch"),
              (150, 475, "to the wall socket / 接墙上电话插座"), (190, 525, "to the house phone / 接家里电话机"),
              (805, 460, "analog camera (CVBS)"), (805, 478, "模拟摄像头"), (560, 475, "USB charger / USB 充电器")]
    for x, y, t in labels:
        s.append('<text x="%d" y="%d" font-size="13" text-anchor="middle" fill="#222">%s</text>' % (x, y, escape(t)))
    s.append('<text x="700" y="515" font-size="12" text-anchor="middle" fill="#555">Inside: the PCB (lineguard_board.svg) and one 18650 cell.</text>')
    s.append('<text x="700" y="532" font-size="12" text-anchor="middle" fill="#555">Hide the ARM switch, or use a key switch.</text>')
    s.append('<text x="700" y="549" font-size="12" text-anchor="middle" fill="#555">内部：电路板和一节 18650 电池。布防开关要藏好，或改用钥匙开关。</text>')
    s.append("</svg>")
    with open(os.path.join(OUT, "lineguard_product.svg"), "w", encoding="utf-8", newline="\n") as fh:
        fh.write("\n".join(s) + "\n")


# ---------------------------------------------------------------------------
def main():
    if hasattr(sys.stdout, "reconfigure"):
        sys.stdout.reconfigure(encoding="utf-8", errors="replace")
    os.makedirs(OUT, exist_ok=True)
    nets, problems = nets_and_checks()
    problems += check_pin_map(nets)
    problems += check_bom()
    pos, perr = place()
    problems += perr
    if not perr:
        g, worst, court = geometry_checks(pos, nets)
        problems += g
    else:
        worst, court = (None, None), {}
    rep = ["LineGuard PCB generator report / 生成报告",
           "parts: %d, nets: %d, pads in nets: %d" % (len(D.PARTS), len(nets), sum(len(v) for v in nets.values())),
           "board: %d x %d mm, isolation line at x = %d mm, clearance required %.1f mm" % (BOARD_W, BOARD_H, ISO_X, CLEARANCE)]
    if worst[1]:
        rep.append("smallest line-to-low-voltage pad gap: %.2f mm (%s / %s)" % (worst[0], worst[1][0], worst[1][1]))
    rep.append("problems: %d" % len(problems))
    rep += ["  " + p for p in problems]
    if not perr:
        write_sch(nets)
        write_brd(nets, pos)
        write_netlist(nets)
        write_board_svg(pos, court)
        write_product_svg()
    with open(os.path.join(OUT, "check_report.txt"), "w", encoding="utf-8", newline="\n") as fh:
        fh.write("\n".join(rep) + "\n")
    print("\n".join(rep))
    return 1 if problems else 0


if __name__ == "__main__":
    sys.exit(main())
