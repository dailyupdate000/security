"""
pcb_lib.py -- footprints (packages) and part types (devices) for the
LineGuard board. Units: millimetres. Pure Python, no other packages.
pcb_lib.py —— LineGuard 电路板的封装和器件类型。单位：毫米。纯 Python，不需要其他软件包。

Where a size comes from a datasheet in docs/datasheets, the page is named
next to it. Sizes marked "common" are the usual industry values for that
package; check them against the part you buy before ordering boards.
尺寸来自 docs/datasheets 中数据手册的，旁边注明页码。标“common”的是该封装的
常用行业数值；订板前请对照你实际购买的器件核对。
"""

from dataclasses import dataclass, field


@dataclass
class Pad:
    name: str
    x: float
    y: float
    smd: bool
    dx: float = 0.0       # SMD pad size / SMD 焊盘尺寸
    dy: float = 0.0
    drill: float = 0.0    # through-hole drill / 通孔孔径
    dia: float = 0.0      # through-hole copper diameter / 通孔焊盘外径
    square: bool = False

    def bbox(self):
        if self.smd:
            return (self.x - self.dx / 2, self.y - self.dy / 2, self.x + self.dx / 2, self.y + self.dy / 2)
        r = self.dia / 2
        return (self.x - r, self.y - r, self.x + r, self.y + r)


@dataclass
class Package:
    name: str
    pads: list
    body: tuple                      # (x1, y1, x2, y2) silkscreen outline / 丝印外框
    desc: str = ""
    marks: list = field(default_factory=list)   # extra silk lines (x1,y1,x2,y2) / 额外丝印线

    def courtyard(self, margin=0.25):
        xs = [self.body[0], self.body[2]]
        ys = [self.body[1], self.body[3]]
        for p in self.pads:
            b = p.bbox()
            xs += [b[0], b[2]]
            ys += [b[1], b[3]]
        return (min(xs) - margin, min(ys) - margin, max(xs) + margin, max(ys) + margin)


def smd(name, x, y, dx, dy):
    return Pad(str(name), x, y, True, dx=dx, dy=dy)


def tht(name, x, y, drill, dia, square=False):
    return Pad(str(name), x, y, False, drill=drill, dia=dia, square=square)


PKG = {}


def add(p):
    PKG[p.name] = p
    return p


# ---- passives / 无源器件 ----------------------------------------------------
# 0805 chip resistor / capacitor, IPC nominal land pattern (common).
add(Package("0805", [smd(1, -0.95, 0, 1.0, 1.3), smd(2, 0.95, 0, 1.0, 1.3)], (-1.0, -0.65, 1.0, 0.65),
            "0805 chip, common land pattern"))
# 1206 for 10 uF / 1206，用于 10 uF
add(Package("1206", [smd(1, -1.5, 0, 1.15, 1.8), smd(2, 1.5, 0, 1.15, 1.8)], (-1.6, -0.8, 1.6, 0.8),
            "1206 chip, common land pattern"))
# Axial resistor 0207 (1/2 W), pitch 10.16 mm (common).
add(Package("AXIAL_0207_P10", [tht(1, -5.08, 0, 0.8, 1.6), tht(2, 5.08, 0, 0.8, 1.6)], (-3.3, -1.25, 3.3, 1.25),
            "axial resistor 1/2 W, body 6.3 x 2.5 mm, pitch 10.16 mm (common)"))
# Axial resistor 0411 (1 W), pitch 15.24 mm (common).
add(Package("AXIAL_0411_P15", [tht(1, -7.62, 0, 1.0, 2.0), tht(2, 7.62, 0, 1.0, 2.0)], (-5.0, -2.0, 5.0, 2.0),
            "axial resistor 1 W, body 10 x 4 mm, pitch 15.24 mm (common)"))
# DO-35 axial diode (1N4148, BZX55), pitch 7.62 mm. Pad 1 = cathode (band).
add(Package("DO35_P7", [tht("K", -3.81, 0, 0.7, 1.5, square=True), tht("A", 3.81, 0, 0.7, 1.5)],
            (-2.0, -0.95, 2.0, 0.95), "DO-35, pitch 7.62 mm; square pad = cathode",
            marks=[(-1.4, -0.95, -1.4, 0.95)]))
# Film capacitor, 15 mm pitch, box 18 x 8.5 mm (0.47 uF 400 V / 1 uF 250 V MKP, common).
add(Package("CFILM_P15", [tht(1, -7.5, 0, 1.0, 2.0), tht(2, 7.5, 0, 1.0, 2.0)], (-9.0, -4.25, 9.0, 4.25),
            "film capacitor, pitch 15 mm, box 18 x 8.5 mm (common)"))
# Radial electrolytic 5 mm, pitch 2.0 mm. Pad 1 = + (common).
add(Package("CP_D5_P2", [tht("+", -1.0, 0, 0.8, 1.5, square=True), tht("-", 1.0, 0, 0.8, 1.5)], (-2.6, -2.6, 2.6, 2.6),
            "radial electrolytic D 5 mm, pitch 2.0 mm; square pad = +"))
# LEDs, 2.54 mm pitch. Square pad = cathode.
add(Package("LED3", [tht("K", -1.27, 0, 0.8, 1.5, square=True), tht("A", 1.27, 0, 0.8, 1.5)], (-1.6, -1.6, 1.6, 1.6),
            "3 mm LED; square pad = cathode"))
add(Package("LED5", [tht("K", -1.27, 0, 0.8, 1.5, square=True), tht("A", 1.27, 0, 0.8, 1.5)], (-2.6, -2.6, 2.6, 2.6),
            "5 mm IR LED; square pad = cathode"))

# ---- semiconductors / 半导体 ----------------------------------------------
# SOT-23 (AO3400A / AO3401A / BAT54): pins 1, 2 on one side, 3 opposite (common land pattern).
add(Package("SOT23", [smd(1, -0.95, -1.0, 0.8, 0.9), smd(2, 0.95, -1.0, 0.8, 0.9), smd(3, 0, 1.0, 0.8, 0.9)],
            (-1.45, -0.65, 1.45, 0.65), "SOT-23, common land pattern"))
# SOT-89 (HT7333): 3 leads + tab. The tab is pad "TAB" (same net as pin 2).
add(Package("SOT89", [smd(1, -1.5, -2.0, 0.8, 1.3), smd(2, 0, -2.0, 0.8, 1.3), smd(3, 1.5, -2.0, 0.8, 1.3),
                      smd("TAB", 0, 0.6, 1.8, 2.2)],
            (-2.25, -1.25, 2.25, 1.25), "SOT-89, common land pattern; TAB = pin 2"))
# SOIC-8 (MCP6002), pitch 1.27 mm.
add(Package("SOIC8", [smd(i + 1, -2.7, 1.905 - 1.27 * i, 1.55, 0.6) for i in range(4)] +
            [smd(8 - i, 2.7, 1.905 - 1.27 * i, 1.55, 0.6) for i in range(4)],
            (-1.95, -2.45, 1.95, 2.45), "SOIC-8, pitch 1.27 mm, common land pattern",
            marks=[(-1.95, 1.6, -1.2, 2.45)]))
# DIP-4 optocoupler (PC817 / PC814): 2.54 x 7.62 mm. 1 top-left, 2 bottom-left, 3 bottom-right, 4 top-right.
add(Package("DIP4", [tht(1, -3.81, 1.27, 0.8, 1.6, square=True), tht(2, -3.81, -1.27, 0.8, 1.6),
                     tht(3, 3.81, -1.27, 0.8, 1.6), tht(4, 3.81, 1.27, 0.8, 1.6)],
            (-2.4, -2.5, 2.4, 2.5), "DIP-4, 2.54 x 7.62 mm"))
# TO-126 (MJE340), 3 leads in line, pitch 2.29 mm (common).
add(Package("TO126", [tht(1, -2.29, 0, 1.0, 1.8, square=True), tht(2, 0, 0, 1.0, 1.8), tht(3, 2.29, 0, 1.0, 1.8)],
            (-4.0, -1.5, 4.0, 1.5), "TO-126 standing, pitch 2.29 mm (common)"))
# SMB / DO-214AA (P3100SB): pads 2.0 x 2.8 mm, 2.0 mm apart (P3100SB_SIDACtor_datasheet.pdf p5).
add(Package("SMB", [smd(1, -2.0, 0, 2.0, 2.8), smd(2, 2.0, 0, 2.0, 2.8)], (-2.3, -1.9, 2.3, 1.9),
            "SMB / DO-214AA, pads from P3100SB datasheet p5"))
# MBS (MB6S), top view, notch left: top-left -, top-right +, bottom leads ~ (MB6S_datasheet.pdf p4:
# lead pitch 2.41-2.67, lead span 6.40-6.90, pad layout 6.91 max overall).
add(Package("MBS", [smd("-", -1.27, 2.85, 0.9, 1.2), smd("+", 1.27, 2.85, 0.9, 1.2),
                    smd("AC1", -1.27, -2.85, 0.9, 1.2), smd("AC2", 1.27, -2.85, 0.9, 1.2)],
            (-2.4, -1.95, 2.4, 1.95), "MBS (MB6S), from MB6S datasheet p4", marks=[(-2.4, -0.5, -1.9, 0.5)]))
# 32.768 kHz crystal 3.2 x 1.5 mm (e.g. Epson FC-135).
add(Package("XTAL3215", [smd(1, -1.25, 0, 1.0, 1.8), smd(2, 1.25, 0, 1.0, 1.8)], (-1.6, -0.75, 1.6, 0.75),
            "crystal 3.2 x 1.5 mm"))


def lqfp100():
    """LQFP-100, 14 x 14 mm body, 0.5 mm pitch. Pin 1 top of the left side,
    numbered counter-clockwise (DS9405 Figure 79: pads 0.3 x 1.2 mm, rows 15.5 mm apart).
    LQFP-100，14 x 14 mm，间距 0.5 mm。1 脚在左侧最上方，逆时针编号。"""
    pads = []
    c, L, W = 7.75, 1.2, 0.3          # DS9405 Figure 79 p201: pads 0.3 x 1.2, outer edges 16.7 mm
    for i in range(25):
        o = 6.0 - 0.5 * i
        pads.append(smd(1 + i, -c, o, L, W))          # left, top -> bottom / 左侧，自上而下
        pads.append(smd(26 + i, -o, -c, W, L))        # bottom, left -> right / 下侧，自左向右
        pads.append(smd(51 + i, c, -o, L, W))         # right, bottom -> top / 右侧，自下而上
        pads.append(smd(76 + i, o, c, W, L))          # top, right -> left / 上侧，自右向左
    pads.sort(key=lambda p: int(p.name))
    return Package("LQFP100", pads, (-7.0, -7.0, 7.0, 7.0), "LQFP-100 14 x 14 mm, pitch 0.5 mm (DS9405 p200-201)",
                   marks=[(-7.0, 6.0, -6.0, 7.0)])


add(lqfp100())

# ---- electromechanical / 机电件 --------------------------------------------
# Relays: pad positions are filled in from the specs (RELAY_* below).
# Header 1 x N, 2.54 mm.


def header(n):
    pads = [tht(i + 1, 0, -2.54 * i, 1.0, 1.7, square=(i == 0)) for i in range(n)]
    return Package("HDR1X%d" % n, pads, (-1.27, -2.54 * (n - 1) - 1.27, 1.27, 1.27), "pin header 1 x %d, 2.54 mm" % n)


for n in (2, 3, 6):
    add(header(n))

# 6 x 6 mm tactile switch: pads 1-2 are one contact, 3-4 the other (common).
add(Package("TACT6", [tht(1, -3.25, 2.25, 1.0, 1.8), tht(2, 3.25, 2.25, 1.0, 1.8),
                      tht(3, -3.25, -2.25, 1.0, 1.8), tht(4, 3.25, -2.25, 1.0, 1.8)],
            (-3.0, -3.0, 3.0, 3.0), "6 x 6 mm tactile switch; 1-2 and 3-4 are joined inside (common)"))
# RJ11 6P4C PCB socket, side entry (common 95001 type): 4 pins in a zigzag, pitch 1.02 mm,
# rows 2.54 mm apart, two 3.2 mm plastic pegs. Pin 2 and 3 are the middle pair (tip / ring).
add(Package("RJ11_6P4C", [tht(1, -1.53, 2.54, 0.9, 1.4), tht(2, -0.51, 0, 0.9, 1.4),
                          tht(3, 0.51, 2.54, 0.9, 1.4), tht(4, 1.53, 0, 0.9, 1.4),
                          tht("PEG1", -5.08, -2.54, 3.2, 3.2), tht("PEG2", 5.08, -2.54, 3.2, 3.2)],
            (-6.7, -9.0, 6.7, 4.0), "RJ11 6P4C side-entry PCB socket (common); check your part"))
# RCA (phono) PCB socket, right angle (common RCA-104 type).
add(Package("RCA_PCB", [tht("SIG", 0, 0, 1.5, 2.6), tht("GND", 0, -5.0, 1.5, 2.6), tht("GND2", 4.0, -2.5, 1.5, 2.6)],
            (-5.0, -12.0, 5.0, 3.0), "RCA PCB socket, right angle (common); check your part"))
# DC socket 5.5 x 2.1 mm (DC-005 type): pin, sleeve, switch (common).
add(Package("DC005", [tht("PIN", 0, 0, 1.6, 3.0), tht("SLV", -6.0, 0, 1.6, 3.0), tht("SW", -3.0, 4.7, 1.6, 3.0)],
            (-13.5, -4.5, 1.0, 4.5), "DC socket 5.5 x 2.1 mm, DC-005 type (common); check your part"))
# 18650 holder, through-hole, single cell (common: contacts 77 mm apart).
add(Package("BH18650", [tht("+", 38.5, 0, 1.6, 3.0, square=True), tht("-", -38.5, 0, 1.6, 3.0)],
            (-40.0, -10.5, 40.0, 10.5), "18650 holder, through-hole (common); check your part"))
# AM312 PIR (AM312_PIR_datasheet.pdf p2): pins 1 and 3 are 5.08 mm apart, pin 2 centred and
# 2.54 mm off that line; leads 0.45 mm; flange 9.1 mm.
add(Package("AM312", [tht(1, -2.54, 0, 0.7, 1.4, square=True), tht(2, 0, 2.54, 0.7, 1.4), tht(3, 2.54, 0, 0.7, 1.4)],
            (-4.6, -4.6, 4.6, 4.6), "AM312 PIR sensor, from AM312 datasheet p2"))
# Modules on pin headers / 模块（通过排针安装）
# TP4056 + protection module (common 26 x 17 mm): B+ B- at one end, OUT+ OUT- at the other.
add(Package("MOD_TP4056", [tht("B+", -11.5, 1.5, 1.0, 1.8, square=True), tht("B-", -11.5, -1.5, 1.0, 1.8),
                           tht("OUT+", 11.5, 1.5, 1.0, 1.8), tht("OUT-", 11.5, -1.5, 1.0, 1.8)],
            (-13.0, -8.5, 13.0, 8.5), "TP4056 module 26 x 17 mm (common); check your module"))
# MT3608 boost module (common 36 x 17 mm): IN+ IN- at one end, OUT+ OUT- at the other.
add(Package("MOD_MT3608", [tht("IN+", -16.5, 6.0, 1.0, 1.8, square=True), tht("IN-", -16.5, -6.0, 1.0, 1.8),
                           tht("OUT+", 16.5, 6.0, 1.0, 1.8), tht("OUT-", 16.5, -6.0, 1.0, 1.8)],
            (-18.0, -8.5, 18.0, 8.5), "MT3608 module 36 x 17 mm (common); check your module"))
# Mounting hole M3 / M3 安装孔
add(Package("MH_M3", [tht("MH", 0, 0, 3.2, 6.0)], (-3.0, -3.0, 3.0, 3.0), "M3 mounting hole"))
