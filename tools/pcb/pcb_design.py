"""
pcb_design.py -- the LineGuard circuit as data: every part, every pin, every
net. It follows docs/04_telephone_interface.md, docs/06_hardware.md and
hardware/pin_map.csv. gen_pcb.py turns it into files for Altium Designer.
pcb_design.py —— 以数据形式描述的 LineGuard 电路：每个器件、每个引脚、每个网络。
依据 docs/04_telephone_interface.md、docs/06_hardware.md 和 hardware/pin_map.csv。
gen_pcb.py 把它转换成 Altium Designer 可导入的文件。

Net names ending in "#" in pin_map.csv are written with "_N" here (EAGLE
and Altium do not like "#" in names).
pin_map.csv 中以 "#" 结尾的网络名在这里写成 "_N"（EAGLE 和 Altium 不喜欢名称里有 "#"）。
"""

from dataclasses import dataclass, field

# ---------------------------------------------------------------------------
# Device types: symbol pins (name, side) and pin -> pad of the package.
# 器件类型：符号引脚（名称，左/右侧）以及引脚 → 封装焊盘。
# ---------------------------------------------------------------------------
DEV = {}


def dev(name, prefix, pins, pads):
    """pins: list of (pin, side 'L'|'R'); pads: dict pin -> pad name."""
    DEV[name] = dict(prefix=prefix, pins=pins, pads=pads)


dev("R", "R", [("1", "L"), ("2", "R")], {"1": "1", "2": "2"})
dev("C", "C", [("1", "L"), ("2", "R")], {"1": "1", "2": "2"})
dev("CP", "C", [("+", "L"), ("-", "R")], {"+": "+", "-": "-"})
dev("D", "D", [("A", "L"), ("K", "R")], {"A": "A", "K": "K"})
dev("LED", "D", [("A", "L"), ("K", "R")], {"A": "A", "K": "K"})
dev("TVS", "D", [("1", "L"), ("2", "R")], {"1": "1", "2": "2"})
dev("PTC", "F", [("1", "L"), ("2", "R")], {"1": "1", "2": "2"})
dev("XTAL", "Y", [("1", "L"), ("2", "R")], {"1": "1", "2": "2"})
# Filled in by apply_datasheet_pins() / 由 apply_datasheet_pins() 填写：
dev("SCHOTTKY", "D", [("A", "L"), ("K", "R"), ("NC_PIN", "R")], {})
dev("NMOS", "Q", [("G", "L"), ("S", "R"), ("D", "R")], {})
dev("PMOS", "Q", [("G", "L"), ("S", "R"), ("D", "R")], {})
dev("NPN", "Q", [("B", "L"), ("C", "R"), ("E", "R")], {})
dev("PC817", "U", [("A", "L"), ("K", "L"), ("C", "R"), ("E", "R")], {})
dev("PC814", "U", [("AC1", "L"), ("AC2", "L"), ("C", "R"), ("E", "R")], {})
dev("BRIDGE", "BR", [("AC1", "L"), ("AC2", "L"), ("+", "R"), ("-", "R")], {})
dev("RELAY_DPDT", "K", [("COIL1", "L"), ("COIL2", "L"), ("COM1", "R"), ("NC1", "R"), ("NO1", "R"),
                        ("COM2", "R"), ("NC2", "R"), ("NO2", "R")], {})
dev("XFMR", "T", [("P1", "L"), ("P2", "L"), ("K8", "L"), ("K5", "L"), ("S1", "R"), ("S2", "R"), ("K1", "R"), ("K4", "R")], {})
dev("LDO", "U", [("VIN", "L"), ("GND", "L"), ("TAB", "L"), ("VOUT", "R")], {})
dev("OPAMP2", "U", [("+INA", "L"), ("-INA", "L"), ("+INB", "L"), ("-INB", "L"), ("VSS", "L"),
                    ("OUTA", "R"), ("OUTB", "R"), ("VDD", "R")], {})
dev("PIR", "U", [("VDD", "L"), ("GND", "L"), ("OUT", "R")], {})
dev("TACT", "S", [("1", "L"), ("2", "L"), ("3", "R"), ("4", "R")], {"1": "1", "2": "2", "3": "3", "4": "4"})
dev("HDR2", "J", [("1", "L"), ("2", "L")], {"1": "1", "2": "2"})
dev("HDR3", "J", [("1", "L"), ("2", "L"), ("3", "L")], {"1": "1", "2": "2", "3": "3"})
dev("HDR6", "J", [(str(i), "L") for i in range(1, 7)], {str(i): str(i) for i in range(1, 7)})
dev("RJ11", "J", [("1", "L"), ("2", "L"), ("3", "L"), ("4", "L"), ("PEG1", "R"), ("PEG2", "R")],
    {"1": "1", "2": "2", "3": "3", "4": "4", "PEG1": "PEG1", "PEG2": "PEG2"})
dev("RCA", "J", [("SIG", "L"), ("GND", "L"), ("GND2", "L")], {"SIG": "SIG", "GND": "GND", "GND2": "GND2"})
dev("DCJACK", "J", [("PIN", "L"), ("SLV", "L"), ("SW", "L")], {"PIN": "PIN", "SLV": "SLV", "SW": "SW"})
dev("BATT", "J", [("+", "L"), ("-", "L")], {"+": "+", "-": "-"})
dev("MOD_TP4056", "U", [("B+", "L"), ("B-", "L"), ("OUT+", "R"), ("OUT-", "R")],
    {"B+": "B+", "B-": "B-", "OUT+": "OUT+", "OUT-": "OUT-"})
dev("MOD_MT3608", "U", [("IN+", "L"), ("IN-", "L"), ("OUT+", "R"), ("OUT-", "R")],
    {"IN+": "IN+", "IN-": "IN-", "OUT+": "OUT+", "OUT-": "OUT-"})
dev("MH", "H", [("MH", "L")], {"MH": "MH"})

# STM32F429VIT6 (LQFP-100): only the pins this design uses, plus power.
# Pad numbers come from DS9405 (see MCU_PINS, filled from the datasheet).
# STM32F429VIT6（LQFP-100）：只列出本设计用到的引脚和电源脚。焊盘号来自 DS9405。
MCU_SIGNALS = [
    # (pin name, net, side)
    ("PA0", "WKUP", "L"), ("PA1", "AUDIO_RX", "L"), ("PA3", "LOOP_I", "L"), ("PA5", "AUDIO_TX", "L"),
    ("PA6", "VIDEO_IN", "L"), ("PA9", "DBG_TX", "L"), ("PA13", "SWDIO", "L"), ("PA14", "SWCLK", "L"),
    ("PB12", "PERIPH_EN_N", "L"), ("PB13", "IR_EN", "L"), ("PB14", "CAM_PWR_EN", "L"),
    ("PC0", "LINE_IDLE_N", "L"), ("PC1", "LOCAL_LOOP", "L"), ("PC2", "PIR_OUT", "L"), ("PC3", "RING", "L"),
    ("PC4", "SETUP_KEY", "L"), ("PC5", "VBAT_SENSE", "L"), ("PC13", "LED", "L"),
    ("PC14", "LSE_IN", "L"), ("PC15", "LSE_OUT", "L"),
    ("PD10", "K1_HOOK", "L"), ("PD11", "K2_SENSE", "L"), ("PD12", "K3_SETUP", "L"), ("PD13", "BOOST_EN", "L"),
    ("PE2", "PIR_RAIL", "L"),
    ("NRST", "NRST", "R"), ("BOOT0", "BOOT0", "R"), ("VBAT", "3V3", "R"),
    ("VCAP_1", "VCAP1", "R"), ("VCAP_2", "VCAP2", "R"),
    ("VDDA", "3V3", "R"), ("VREF+", "3V3", "R"), ("VSSA", "GND", "R"),
]


# ---------------------------------------------------------------------------
# Parts / 器件
# ---------------------------------------------------------------------------
@dataclass
class Part:
    ref: str
    dev: str
    value: str
    pkg: str
    conn: dict                   # pin -> net / 引脚 → 网络
    block: str                   # schematic block and board group / 原理图分块和板上分组
    pos: tuple = None            # (x, y, rot) on the board, mm, or None = placed by group
    line_side: bool = False      # touches the telephone line / 接触电话线
    pins: list = field(default_factory=list)   # set for the MCU / 单片机使用


PARTS = []


def P(ref, devname, value, pkg, block, line=False, pos=None, **conn):
    c = {}
    for k, v in conn.items():
        k = k.replace("_PLUS", "+").replace("_MINUS", "-").replace("p_", "+").replace("m_", "-")
        c[k] = v
    PARTS.append(Part(ref, devname, value, pkg, c, block, pos, line))


def two(ref, devname, value, pkg, block, a, b, line=False, pos=None):
    """Two-pin part between nets a and b. / 两脚器件，接在网络 a 和 b 之间。"""
    names = [p for p, _ in DEV[devname]["pins"]]
    PARTS.append(Part(ref, devname, value, pkg, {names[0]: a, names[1]: b}, block, pos, line))


# ---- (D) protection and line entry / 防护与线路入口 ----------------------------
B = "LINE"
P("J1", "RJ11", "LINE (wall)", "RJ11_6P4C", B, True, **{"2": "J1_T", "3": "J1_R"})
two("F1", "PTC", "TRF250-120", "PTC_TRF250", B, "J1_T", "LT", True)
two("F2", "PTC", "TRF250-120", "PTC_TRF250", B, "J1_R", "LR", True)
two("D1", "TVS", "P3100SB", "SMB", B, "LT", "LR", True)
P("J2", "RJ11", "PHONE (house phone)", "RJ11_6P4C", B, True, **{"2": "PH_T", "3": "PH_R"})

# ---- (A) ring detector / 振铃检测 -------------------------------------------------
B = "RING"
two("C20", "C", "0.47u 400V film", "CFILM_P15", B, "LT", "RING_A", True)
two("R20", "R", "22k 1/2W", "AXIAL_0207_P10", B, "RING_A", "RING_B", True)
P("D23", "D", "BZX55C12", "DO35_P7", B, True, K="RING_B", A="RING_C")
P("D24", "D", "BZX55C12", "DO35_P7", B, True, A="RING_C", K="RING_D")
P("U8", "PC814", "PC814", "DIP4", B, True, AC1="RING_D", AC2="LR", C="3V3", E="RING")
two("R41", "R", "100k", "0805", B, "RING", "GND")

# ---- (B) line-idle sense / 线路空闲检测 ---------------------------------------------
B = "SENSE"
# K1, K2: HK19F DPDT with both poles in parallel. The smaller HK4100F has its
# coil pins only 2.54 mm from a contact pin, below the 3 mm line clearance.
# K1、K2：HK19F 双刀，两组触点并联。较小的 HK4100F 线圈脚与触点脚只相距 2.54 mm，达不到 3 mm 线路间距。
P("K2", "RELAY_DPDT", "HK19F-DC3V", "HK19F", B, True, COIL1="3V3", COIL2="K2_D",
  COM1="LT", NO1="SENSE_AC", COM2="LT", NO2="SENSE_AC")
P("BR2", "BRIDGE", "MB6S", "MBS", B, True, AC1="SENSE_AC", AC2="LR", **{"+": "SENSE_P", "-": "SENSE_N"})
P("D25", "D", "BZX55C27", "DO35_P7", B, True, K="SENSE_P", A="SENSE_Z")
two("R21", "R", "100k", "0805", B, "SENSE_Z", "SENSE_LED", True)
P("U6", "PC817", "PC817", "DIP4", B, True, A="SENSE_LED", K="SENSE_N", C="LINE_IDLE_N", E="GND")
two("R42", "R", "220k", "0805", B, "3V3", "LINE_IDLE_N")

# ---- (C) hook, holding circuit, audio / 摘机、保持电路、音频 ---------------------------
B = "HOOK"
P("K1", "RELAY_DPDT", "HK19F-DC3V", "HK19F", B, True, COIL1="3V3", COIL2="K1_D",
  COM1="LT", NO1="HOOK_T", COM2="LT", NO2="HOOK_T")
P("BR1", "BRIDGE", "MB6S", "MBS", B, True, AC1="HOOK_T", AC2="LR", **{"+": "HOLD_P", "-": "HOLD_N"})
P("Q7", "NPN", "MJE340", "TO126", B, True, C="HOLD_P", B="HOLD_B", E="HOLD_E")
two("R47", "R", "100k", "0805", B, "HOLD_P", "HOLD_B", True)
two("R48", "R", "100k", "0805", B, "HOLD_B", "HOLD_N", True)
P("C21", "CP", "4.7u 50V", "CP_D5_P2", B, True, **{"+": "HOLD_B", "-": "HOLD_N"})
two("R52", "R", "100 1/2W", "AXIAL_0207_P10", B, "HOLD_E", "HOLD_N", True)
two("R43", "R", "680", "0805", B, "HOLD_E", "LOOP_LED", True)
P("U7", "PC817", "PC817", "DIP4", B, True, A="LOOP_LED", K="HOLD_N", C="3V3", E="LOOP_I")
two("R44", "R", "100", "0805", B, "LOOP_I", "GND")
two("C22", "C", "1u 250V film", "CFILM_P15", B, "HOOK_T", "AUD_P", True)
P("T1", "XFMR", "TY-305P 600:600", "TY305P", B, True, P1="AUD_P", P2="LR", S1="BIAS", S2="AUD")

# ---- setup loop (K3) / 设置环路（K3） --------------------------------------------
B = "SETUP"
P("K3", "RELAY_DPDT", "HK19F-DC3V", "HK19F", B, True, COIL1="3V3", COIL2="K3_D",
  COM1="PH_T", NC1="LT", NO1="SETUP_T", COM2="PH_R", NC2="LR", NO2="GND")
two("R62", "R", "390 1W", "AXIAL_0411_P15", B, "V24", "SETUP_T")
two("R63", "R", "100k", "0805", B, "SETUP_T", "LOCAL_LOOP")
two("R64", "R", "10k", "0805", B, "LOCAL_LOOP", "GND")
two("C25", "C", "1u 50V", "1206", B, "TX_BUF", "BEEP_C")
two("R58", "R", "1k", "0805", B, "BEEP_C", "SETUP_T")
two("C26", "C", "1u 50V", "1206", B, "SETUP_T", "SETRX_C")
two("R59", "R", "22k", "0805", B, "SETRX_C", "RX_INV")

# ---- audio op-amp / 音频运放 -------------------------------------------------------
B = "AUDIO"
P("U5", "OPAMP2", "MCP6002", "SOIC8", B, **{"+INA": "AUDIO_TX", "-INA": "TX_BUF", "OUTA": "TX_BUF",
                                           "+INB": "BIAS", "-INB": "RX_INV", "OUTB": "AUDIO_RX",
                                           "VDD": "PERIPH_3V3", "VSS": "GND"})
two("C24", "C", "1u 50V", "1206", B, "TX_BUF", "TX_C")
two("R55", "R", "300", "0805", B, "TX_C", "AUD")
two("R56", "R", "10k", "0805", B, "AUD", "RX_INV")
two("R57", "R", "39k", "0805", B, "RX_INV", "AUDIO_RX")
two("R53", "R", "10k", "0805", B, "PERIPH_3V3", "BIAS")
two("R54", "R", "10k", "0805", B, "BIAS", "GND")
two("C23", "C", "1u 50V", "1206", B, "BIAS", "GND")
two("C32", "C", "100n", "0805", B, "PERIPH_3V3", "GND")

# ---- relay drivers / 继电器驱动 ----------------------------------------------------
B = "DRIVERS"
for q, k, gate, r, d in (("Q2", "K1_D", "K1_HOOK", "R37", "D10"), ("Q3", "K2_D", "K2_SENSE", "R38", "D11"),
                         ("Q4", "K3_D", "K3_SETUP", "R39", "D12")):
    P(q, "NMOS", "AO3400A", "SOT23", B, G=gate, S="GND", D=k)
    two(r, "R", "100k", "0805", B, gate, "GND")
    P(d, "D", "1N4148", "DO35_P7", B, A=k, K="3V3")

# ---- power / 电源 --------------------------------------------------------------------
B = "POWER"
P("J3", "BATT", "18650 holder", "BH18650", B, **{"+": "BAT_P", "-": "BAT_N"})
P("U4", "MOD_TP4056", "TP4056 module", "MOD_TP4056", B, **{"B+": "BAT_P", "B-": "BAT_N", "OUT+": "VBAT", "OUT-": "GND"})
P("U2", "LDO", "HT7333-A", "SOT89", B, VIN="VBAT", GND="GND", TAB="VBAT", VOUT="3V3")
two("C1", "C", "10u 10V", "1206", B, "VBAT", "GND")
two("C2", "C", "10u 10V", "1206", B, "3V3", "GND")
P("Q1", "PMOS", "AO3401A", "SOT23", B, G="PERIPH_EN_N", S="3V3", D="PERIPH_3V3")
two("R31", "R", "100k", "0805", B, "3V3", "PERIPH_EN_N")
two("R33", "R", "2.2M", "0805", B, "VBAT", "VBAT_SENSE")
two("R34", "R", "2.2M", "0805", B, "VBAT_SENSE", "GND")
two("C30", "C", "100n", "0805", B, "VBAT_SENSE", "GND")

B = "BOOST24"
P("Q5", "PMOS", "AO3401A", "SOT23", B, G="BOOST_G", S="VBAT", D="BOOST_IN")
two("R40", "R", "100k", "0805", B, "VBAT", "BOOST_G")
P("Q8", "NMOS", "AO3400A", "SOT23", B, G="BOOST_EN", S="GND", D="BOOST_G")
two("R35", "R", "100k", "0805", B, "BOOST_EN", "GND")
P("U3", "MOD_MT3608", "MT3608 module 24V", "MOD_MT3608", B, **{"IN+": "BOOST_IN", "IN-": "GND", "OUT+": "V24", "OUT-": "GND"})

B = "CAMERA"
P("Q9", "PMOS", "AO3401A", "SOT23", B, G="CAM_G", S="VBAT", D="CAM_IN")
two("R76", "R", "100k", "0805", B, "VBAT", "CAM_G")
P("Q10", "NMOS", "AO3400A", "SOT23", B, G="CAM_PWR_EN", S="GND", D="CAM_G")
two("R77", "R", "100k", "0805", B, "CAM_PWR_EN", "GND")
P("U11", "MOD_MT3608", "MT3608 module 12V", "MOD_MT3608", B, **{"IN+": "CAM_IN", "IN-": "GND", "OUT+": "V12", "OUT-": "GND"})
P("J6", "DCJACK", "DC 5.5x2.1 (12 V to camera)", "DC005", B, PIN="V12", SLV="GND", SW="GND")
P("J4", "RCA", "VIDEO IN (yellow RCA)", "RCA_PCB", B, SIG="VID_IN", GND="GND", GND2="GND")
two("R70", "R", "75 1%", "0805", B, "VID_IN", "GND")
two("C40", "C", "470n X7R", "0805", B, "VID_IN", "VID_CL")
P("D31", "SCHOTTKY", "BAT54", "SOT23", B, A="VB", K="VID_CL")
two("R73", "R", "220k", "0805", B, "VID_CL", "GND")
two("R71", "R", "10k", "0805", B, "PERIPH_3V3", "VB")
two("R72", "R", "2.2k", "0805", B, "VB", "GND")
two("C41", "C", "1u", "0805", B, "VB", "GND")
two("R74", "R", "330", "0805", B, "VID_CL", "VID_F1")
two("C42", "C", "560p C0G", "0805", B, "VID_F1", "GND")
two("R75", "R", "330", "0805", B, "VID_F1", "VIDEO_IN")
two("C43", "C", "560p C0G", "0805", B, "VIDEO_IN", "GND")
P("Q6", "NMOS", "AO3400A", "SOT23", B, G="IR_EN", S="GND", D="IR_K")
two("R36", "R", "100k", "0805", B, "IR_EN", "GND")
two("R67", "R", "33", "0805", B, "VBAT", "IR_A1")
two("R68", "R", "33", "0805", B, "VBAT", "IR_A2")
P("D26", "LED", "TSHG6200 IR", "LED5", B, A="IR_A1", K="IR_K")
P("D27", "LED", "TSHG6200 IR", "LED5", B, A="IR_A2", K="IR_K")

# ---- wake-up, PIR, keys, LED / 唤醒、PIR、按键、指示灯 ----------------------------------
B = "WAKE"
P("S1", "TACT", "SETUP key", "TACT6", B, **{"1": "3V3", "2": "3V3", "3": "SETUP_KEY", "4": "SETUP_KEY"})
two("R32", "R", "100k", "0805", B, "SETUP_KEY", "GND")
P("D21", "SCHOTTKY", "BAT54", "SOT23", B, A="SETUP_KEY", K="WKUP")
P("U9", "PIR", "AM312", "AM312", B, VDD="PIR_RAIL", OUT="PIR_OUT", GND="GND")
P("D20", "SCHOTTKY", "BAT54", "SOT23", B, A="PIR_OUT", K="WKUP")
P("S2", "HDR3", "ARM switch (to panel SPDT)", "HDR1X3", B, **{"1": "3V3", "2": "PIR_RAIL"})
two("R65", "R", "1M", "0805", B, "PIR_RAIL", "GND")
two("C31", "C", "100n", "0805", B, "PIR_RAIL", "ARM_P")
two("R66", "R", "100k", "0805", B, "ARM_P", "GND")
P("D22", "SCHOTTKY", "BAT54", "SOT23", B, A="ARM_P", K="WKUP")
two("R30", "R", "100k", "0805", B, "WKUP", "GND")
two("R49", "R", "1k", "0805", B, "LED", "LED_A")
P("D30", "LED", "red 3 mm", "LED3", B, A="LED_A", K="GND")
P("J5", "HDR6", "SWD + debug", "HDR1X6", B, **{"1": "3V3", "2": "SWDIO", "3": "SWCLK", "4": "NRST", "5": "DBG_TX", "6": "GND"})

# ---- MCU and its support parts / 单片机及其外围 ----------------------------------------
B = "MCU"
P("U1", "MCU", "STM32F429VIT6", "LQFP100", B)
two("R80", "R", "10k", "0805", B, "BOOT0", "GND")
two("C50", "C", "100n", "0805", B, "NRST", "GND")
two("C51", "C", "2.2u", "0805", B, "VCAP1", "GND")
two("C52", "C", "2.2u", "0805", B, "VCAP2", "GND")
two("C53", "C", "1u", "0805", B, "3V3", "GND")         # VDDA / VREF+
two("C54", "C", "100n", "0805", B, "3V3", "GND")       # VDDA / VREF+
two("C55", "C", "4.7u", "0805", B, "3V3", "GND")       # bulk / 大容量
P("Y1", "XTAL", "32.768 kHz CL 6pF (ABS07)", "XTAL3215", B, **{"1": "LSE_IN", "2": "LSE_OUT"})
two("C62", "C", "6.8p C0G", "0805", B, "LSE_IN", "GND")
two("C63", "C", "6.8p C0G", "0805", B, "LSE_OUT", "GND")
# One 100 nF per VDD pin: added by apply_datasheet_pins() (C70...).
# 每个 VDD 脚一个 100 nF：由 apply_datasheet_pins() 添加（C70……）。

# Mounting holes / 安装孔
for i in range(4):
    P("H%d" % (i + 1), "MH", "M3", "MH_M3", "MECH")


# ---------------------------------------------------------------------------
# Datasheet pin numbers / 数据手册引脚号
# ---------------------------------------------------------------------------
def apply_datasheet_pins(ds):
    """ds: dict with the pin numbers read from the datasheets (see gen_pcb.py).
    ds：从数据手册读出的引脚号（见 gen_pcb.py）。"""
    DEV["SCHOTTKY"]["pads"] = ds["BAT54"]
    DEV["NMOS"]["pads"] = ds["AO3400A"]
    DEV["PMOS"]["pads"] = ds["AO3401A"]
    DEV["NPN"]["pads"] = ds["MJE340"]
    DEV["PC817"]["pads"] = ds["PC817"]
    DEV["PC814"]["pads"] = ds["PC814"]
    DEV["BRIDGE"]["pads"] = ds["MB6S"]
    DEV["RELAY_DPDT"]["pads"] = ds["HK19F"]
    DEV["XFMR"]["pads"] = ds["TY305P"]
    DEV["LDO"]["pads"] = ds["HT7333"]
    DEV["OPAMP2"]["pads"] = ds["MCP6002"]
    DEV["PIR"]["pads"] = ds["AM312"]

    # MCU: the used signal pins + every VDD / VSS pin.
    mcu = ds["STM32_LQFP100"]
    pins, pads, conn = [], {}, {}
    for name, net, side in MCU_SIGNALS:
        pins.append((name, side))
        pads[name] = str(mcu[name])
        conn[name] = net
    for i, n in enumerate(mcu["VDD"]):
        pn = "VDD_%d" % n
        pins.append((pn, "R"))
        pads[pn] = str(n)
        conn[pn] = "3V3"
    for i, n in enumerate(mcu["VSS"]):
        pn = "VSS_%d" % n
        pins.append((pn, "R"))
        pads[pn] = str(n)
        conn[pn] = "GND"
    # every other LQFP-100 pin: unused, left open (named by pin number)
    # 其余 LQFP-100 引脚：未使用，悬空（以引脚号命名）
    used = set(pads.values())
    for n in range(1, 101):
        if str(n) not in used:
            pn = "IO_%d" % n
            nl = sum(1 for _, sd in pins if sd == "L")
            pins.append((pn, "L" if nl < len(pins) - nl else "R"))     # keep both sides even / 两侧均衡
            pads[pn] = str(n)
    dev("MCU", "U", pins, pads)
    u1 = next(p for p in PARTS if p.ref == "U1")
    u1.conn = conn
    for i, _ in enumerate(mcu["VDD"]):
        two("C%d" % (70 + i), "C", "100n", "0805", "MCU", "3V3", "GND")
