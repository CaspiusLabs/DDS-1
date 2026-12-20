"""Generate the DDS-1 wiring schematic (SVG) from the pinout."""
import sys
from xml.sax.saxutils import escape

W, H = 1900, 1500
MCU_X0, MCU_X1 = 760, 1100
ROW = 24
GAP = 34
out = []


def t(x, y, s, size=13, anchor="start", weight="normal", fill="#111", family="DejaVu Sans"):
    out.append(f'<text x="{x}" y="{y}" font-family="{family}" font-size="{size}" '
               f'text-anchor="{anchor}" font-weight="{weight}" fill="{fill}">{escape(s)}</text>')


def box(x, y, w, h, title, sub=None, fill="#f4f7fb", stroke="#33506e"):
    out.append(f'<rect x="{x}" y="{y}" width="{w}" height="{h}" rx="6" fill="{fill}" '
               f'stroke="{stroke}" stroke-width="1.6"/>')
    t(x + w / 2, y + 18, title, 14, "middle", "bold")
    if sub:
        for i, line in enumerate(sub.split("\n")):
            t(x + w / 2, y + 34 + i * 14, line, 11, "middle", fill="#444")


def line(x0, y0, x1, y1, color="#33506e", width=1.4, dash=None):
    d = f' stroke-dasharray="{dash}"' if dash else ""
    out.append(f'<line x1="{x0}" y1="{y0}" x2="{x1}" y2="{y1}" stroke="{color}" '
               f'stroke-width="{width}"{d}/>')


def dot(x, y, color="#33506e"):
    out.append(f'<circle cx="{x}" cy="{y}" r="3" fill="{color}"/>')


def arrow(x0, y0, x1, y1, color="#33506e", label=None, width=1.6):
    line(x0, y0, x1, y1, color, width)
    import math
    a = math.atan2(y1 - y0, x1 - x0)
    p = [(x1, y1), (x1 - 9 * math.cos(a - 0.4), y1 - 9 * math.sin(a - 0.4)),
         (x1 - 9 * math.cos(a + 0.4), y1 - 9 * math.sin(a + 0.4))]
    out.append('<polygon points="' + " ".join(f"{px:.1f},{py:.1f}" for px, py in p) +
               f'" fill="{color}"/>')
    if label:
        t((x0 + x1) / 2, (y0 + y1) / 2 - 5, label, 11, "middle", fill=color)


# Groups: (title, subtitle, [(signal, pin)], box width)
LEFT = [
    ("Display 4\" ST7796 320x480", "SPI2 + DMA, 5 V module, provisional", [
        ("SCK", "PB13"), ("MOSI", "PC1"), ("CS", "PB12"), ("DC", "PD8"),
        ("RESET", "PD9"), ("BL", "PD10")]),
    ("Capacitive touch", "I2C1, 4.7 k pull-ups to 3.3 V on WeAct board\nRESET: separate GPIO, unassigned", [
        ("SCL", "PB8"), ("SDA", "PB9"), ("INT", "PA10")]),
    ("PCM5102A DAC", "SAI1 block A, no MCLK\nSCK, FMT, FLT, DEMP = GND\nXSMT = 3.3 V", [
        ("LRCK", "PE4"), ("BCK", "PE5"), ("DIN", "PE6")]),
    ("MIDI IN/OUT adapter", "USART2 31250 baud\nIN through optocoupler", [
        ("OUT (TX)", "PA2"), ("IN (RX)", "PA3")]),
]
RIGHT = [
    ("7 x EC11 encoders", "A/B to GPIO (pull-up), C to GND\npush switches go to the matrix\nscanned in a 1 kHz timer IRQ", [
        ("SELECT A", "PD0"), ("SELECT B", "PD1"),
        ("PRESETS A", "PD3"), ("PRESETS B", "PD5"),
        ("ALGORITHM A", "PE0"), ("ALGORITHM B", "PE1"),
        ("KNOB1 A", "PE7"), ("KNOB1 B", "PE8"),
        ("KNOB2 A", "PE9"), ("KNOB2 B", "PE15"),
        ("KNOB3 A", "PC6"), ("KNOB3 B", "PC7"),
        ("KNOB4 A", "PB0"), ("KNOB4 B", "PB1")]),
    ("Switch matrix 4 x 5", "12 pads (2 x 6) + 7 encoder pushes\n1N4148 in series with each switch\ncolumns: internal pull-up", [
        ("ROW1", "PA0"), ("ROW2", "PA1"), ("ROW3", "PA8"), ("ROW4", "PA15"),
        ("COL1", "PB10"), ("COL2", "PB11"), ("COL3", "PC4"), ("COL4", "PC5"),
        ("COL5", "PD14")]),
    ("Pad LEDs: 2 x 74HC595", "12 LEDs, series resistor each\nGPIO bit-banged; separate from SPI1 flash", [
        ("SCK", "PA5"), ("SER (DATA)", "PA7"), ("RCLK (LATCH)", "PA4")]),
    ("MASTER pot 10 k", "3.3 V / wiper / GND", [("WIPER", "PA6")]),
    ("USB host (USB-A)", "OTG HS, internal FS PHY\nVBUS via load switch + 500 mA polyfuse", [
        ("D-", "PB14"), ("D+", "PB15"), ("VBUS EN", "PD15")]),
]


def layout(groups, top):
    rows = []
    y = top
    for title, sub, sigs in groups:
        nsub = len(sub.split("\n")) if sub else 0
        header = 30 + nsub * 14
        g_top = y
        sig_ys = []
        y += header
        for s in sigs:
            sig_ys.append(y)
            y += ROW
        rows.append((title, sub, sigs, g_top, y - g_top + 6, sig_ys))
        y += GAP
    return rows, y


TOP = 300
lrows, lend = layout(LEFT, TOP + 40)
rrows, rend = layout(RIGHT, TOP)
mcu_bottom = max(lend, rend) - GAP + 10

# Title
t(W / 2, 34, "DDS-1 v1 prototype: wiring schematic", 22, "middle", "bold")
t(W / 2, 56, "Block-level wiring for the breadboard prototype. Pins follow docs/pinout.md. "
  "Not a PCB schematic: module-internal parts are not shown.", 12, "middle", fill="#555")

# MCU
box(MCU_X0, TOP - 40, MCU_X1 - MCU_X0, mcu_bottom - TOP + 40,
    "WeAct STM32H743VIT6 core board",
    "Cortex-M7 480 MHz, 1 MB RAM\n8 MB QSPI + 8 MB SPI flash, microSD (SDMMC1)",
    fill="#fff8e8", stroke="#8a6d1f")

LBX, LBW = 380, 300
for title, sub, sigs, gy, gh, ys in lrows:
    box(LBX, gy, LBW, gh, title, sub)
    for (sig, pin), y in zip(sigs, ys):
        t(LBX + LBW - 8, y + 4, sig, 12, "end", family="DejaVu Sans Mono")
        line(LBX + LBW, y, MCU_X0, y)
        dot(LBX + LBW, y)
        t(MCU_X0 + 8, y + 4, pin, 12, "start", "bold", "#8a6d1f", "DejaVu Sans Mono")

RBX, RBW = 1180, 330
for title, sub, sigs, gy, gh, ys in rrows:
    box(RBX, gy, RBW, gh, title, sub)
    for (sig, pin), y in zip(sigs, ys):
        t(RBX + 8, y + 4, sig, 12, "start", family="DejaVu Sans Mono")
        line(MCU_X1, y, RBX, y)
        dot(RBX, y)
        t(MCU_X1 - 8, y + 4, pin, 12, "end", "bold", "#8a6d1f", "DejaVu Sans Mono")

# Far-left: audio chain and MIDI jacks
pcm = lrows[2]
pcm_mid = pcm[3] + pcm[4] / 2
box(40, pcm[3] - 70, 250, 62, "Headphone amplifier", "5 V module")
box(40, pcm[3] + 4, 250, 46, "PHONES jack 6.35 mm", None, fill="#eef6ee", stroke="#3d7a45")
box(40, pcm[3] + 60, 250, 62, "AUDIO OUT jacks 6.35 mm", "L/MONO and R (line out)",
    fill="#eef6ee", stroke="#3d7a45")
arrow(LBX, pcm_mid - 18, 290, pcm[3] - 40, label="L/R")
arrow(165, pcm[3] - 8, 165, pcm[3] + 4)
arrow(LBX, pcm_mid + 18, 290, pcm[3] + 90, label="L/R")

midi = lrows[3]
box(40, midi[3], 250, 70, "MIDI DIN jacks", "IN and OUT (5-pin)", fill="#eef6ee", stroke="#3d7a45")
arrow(LBX, midi[3] + 35, 290, midi[3] + 35, label="DIN")

# Display/touch note to the left
disp = lrows[0]
box(40, disp[3], 250, 88, "Module power", "Display: 5 V (seller spec), logic unverified\nTouch, PCM5102A, MIDI: per module\nMCU logic 3.3 V")

# Far right: pads / leds / usb-a
mat = rrows[1]
box(1580, mat[3], 280, 90, "Pads 2 x 6", "12 x PB86 with LED\nencoder pushes: SELECT, PRESETS,\nALGORITHM, KNOB1-4",
    fill="#eef6ee", stroke="#3d7a45")
arrow(RBX + RBW, mat[3] + 40, 1580, mat[3] + 40)
led = rrows[2]
arrow(RBX + RBW, led[3] + 30, 1580, mat[3] + 80, label="LED")
usb = rrows[4]
box(1580, usb[3], 280, 60, "USB-A socket (back panel)", "MIDI keyboards, storage",
    fill="#eef6ee", stroke="#3d7a45")
arrow(RBX + RBW, usb[3] + 30, 1580, usb[3] + 30)

# Top: power chain, USB device, SWD
PY = 100
box(40, PY, 190, 66, "DC IN 9-12 V", "5.5/2.1 mm, 2 A min", fill="#eef6ee", stroke="#3d7a45")
box(290, PY, 150, 66, "SS34", "reverse-polarity\ndiode")
box(500, PY, 150, 66, "POWER switch", None, fill="#eef6ee", stroke="#3d7a45")
box(710, PY, 220, 66, "Step-down 5 V", "MP1584-class, 2 A min")
arrow(230, PY + 33, 290, PY + 33)
arrow(440, PY + 33, 500, PY + 33)
arrow(650, PY + 33, 710, PY + 33)
# 5 V rail
RAIL_Y = PY + 110
line(820, PY + 66, 820, RAIL_Y, "#b03030", 2.2)
line(530, RAIL_Y, 1720, RAIL_Y, "#b03030", 2.2)
t(1725, RAIL_Y + 4, "+5 V rail", 13, "start", "bold", "#b03030")
for x, lab in [(930, "board 5V pin"), (530, "display, PCM5102A, amp"), (1720, "USB-A VBUS switch")]:
    arrow(x, RAIL_Y, x, TOP - 40 if x == 930 else RAIL_Y + 30, "#b03030")
    t(x + 6, RAIL_Y + 24, lab, 11, "start", fill="#b03030")
t(940, TOP - 48, "3.3 V from board LDO to logic, pull-ups, pot", 11, "start", fill="#b03030")

box(1000, PY, 230, 66, "USB-C device (board)", "PA11/PA12, OTG FS\npanel extension: MIDI, data, update",
    fill="#eef6ee", stroke="#3d7a45")
box(1290, PY, 200, 66, "SWD header (board)", "PA13 SWDIO, PA14 SWCLK\nto ST-Link V2")
box(1550, PY, 290, 66, "microSD (board)", "SDMMC1 PC8-PC12, PD2, detect PD4\npanel extension cable",
    fill="#eef6ee", stroke="#3d7a45")

# Legend
LY = mcu_bottom + 40
t(40, LY, "Notes", 14, "start", "bold")
notes = [
    "Camera connector (DCMI/DVP) is unused. PA4, PA6 and PA7 are shared with DCMI signals; DDS-1 uses them for 74HC595 LATCH, MASTER ADC and 74HC595 DATA. Do not connect a camera while these functions are assigned.",
    "The 74HC595 chain uses GPIO PA5/PA7/PA4 and is separate from SPI1 flash (PB3/PB4/PD6/PD7). PA5 is not assigned to an on-board peripheral in the WeAct V1.2 schematic.",
    "Check clocks (SAI1 44.1 kHz, 48 MHz USB), DMA streams and the 5 V path with USB-C connected in CubeMX and on the bench before soldering.",
]
for i, n in enumerate(notes):
    t(40, LY + 22 + i * 18, "- " + n, 12, fill="#333")

height = LY + 22 + len(notes) * 18 + 20
svg = (f'<svg xmlns="http://www.w3.org/2000/svg" width="{W}" height="{height}" '
       f'viewBox="0 0 {W} {height}"><rect width="100%" height="100%" fill="white"/>'
       + "".join(out) + "</svg>")
open(sys.argv[1], "w").write(svg)
print(height)
