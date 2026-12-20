#!/usr/bin/env python3
"""Check DDS-1 firmware GPIO usage against docs/pinout.md.

Rules:
  1. GPIO ports and pins (GPIOx, GPIO_PIN_n) appear in DDS-1 firmware
     sources only in BSP/DDS1/Inc/bsp_pins.h. GPIO clock enables elsewhere
     may only name ports used in bsp_pins.h.
  2. Every pin defined in bsp_pins.h is a confirmed on-board function from
     the "Used by the board" list of docs/pinout.md (LED, button).
  3. No pin in bsp_pins.h is a provisional display/touch pin or any other
     pin assigned in the DDS-1 pinout table.
  4. bsp_pins.h assigns each pin once.
  5. The pinout table itself assigns each MCU pin to at most one signal.

Third-party code under Drivers/ is not scanned.
"""
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
FW = os.path.dirname(HERE)
ROOT = os.path.dirname(FW)
PINOUT = os.path.join(ROOT, "docs", "pinout.md")
BSP_PINS = os.path.join(FW, "BSP", "DDS1", "Inc", "bsp_pins.h")
SOURCE_DIRS = ["Core", "Platform", "BSP", "App"]

PIN_RE = re.compile(r"\bP([A-K])(\d{1,2})\b")
failures = []


def fail(msg):
    failures.append(msg)
    print("FAIL:", msg)


def expand(text):
    """Pins in a text cell, with ranges like PD11-PD13 or PC8-PC12 expanded."""
    pins = set()
    for m in re.finditer(r"\bP([A-K])(\d{1,2})\s*-\s*P([A-K])(\d{1,2})\b", text):
        if m.group(1) == m.group(3):
            for n in range(int(m.group(2)), int(m.group(4)) + 1):
                pins.add(f"P{m.group(1)}{n}")
    for m in PIN_RE.finditer(text):
        pins.add(f"P{m.group(1)}{m.group(2)}")
    return pins


def parse_pinout():
    text = open(PINOUT, encoding="utf-8").read()

    board_line = re.search(r"\*\*Used by the board, do not touch:\*\*(.*?)\n\n", text, re.S)
    if not board_line:
        fail("docs/pinout.md: 'Used by the board' list not found")
        return {}, set(), set(), set()
    board_text = board_line.group(1)
    led = re.search(r"\bLED\s+(P[A-K]\d+)", board_text)
    button = re.search(r"\bbutton\s+(P[A-K]\d+)", board_text)
    confirmed = {m.group(1) for m in (led, button) if m}
    board_reserved = expand(board_text) - confirmed

    table = {}      # pin -> list of "block / signal"
    provisional = set()
    block = ""
    for line in text.splitlines():
        if not line.startswith("|") or line.startswith("| ---") or line.startswith("| Block"):
            continue
        cells = [c.strip() for c in line.strip().strip("|").split("|")]
        if len(cells) < 3:
            continue
        if cells[0]:
            block = cells[0]
        pin_cell = cells[2]
        for pin in expand(pin_cell):
            table.setdefault(pin, []).append(f"{block} / {cells[1]}")
            if "provisional" in block.lower():
                provisional.add(pin)
    return table, provisional, confirmed, board_reserved


def bsp_pins():
    text = open(BSP_PINS, encoding="utf-8").read()
    ports = dict(re.findall(r"#define\s+(BSP_\w+)_PORT\s+GPIO([A-K])\b", text))
    pins = dict(re.findall(r"#define\s+(BSP_\w+)_PIN\s+GPIO_PIN_(\d+)\b", text))
    result = {}
    for name in sorted(set(ports) | set(pins)):
        if name not in ports or name not in pins:
            fail(f"bsp_pins.h: {name} needs both _PORT and _PIN")
            continue
        result[name] = f"P{ports[name]}{pins[name]}"
    return result


def scan_sources(allowed_ports):
    gpio_port = re.compile(r"\bGPIO([A-K])\b")
    gpio_pin = re.compile(r"\bGPIO_PIN_\d+\b")
    clk = re.compile(r"__HAL_RCC_GPIO([A-K])_CLK_ENABLE|RCC_AHB4ENR_GPIO([A-K])EN")
    for d in SOURCE_DIRS:
        for dirpath, _, files in os.walk(os.path.join(FW, d)):
            for fn in files:
                if not fn.endswith((".c", ".h", ".s")):
                    continue
                path = os.path.join(dirpath, fn)
                rel = os.path.relpath(path, FW)
                if os.path.samefile(path, BSP_PINS):
                    continue
                for no, line in enumerate(open(path, encoding="utf-8"), 1):
                    code = line.split("//")[0]
                    if code.lstrip().startswith(("*", "/*")):
                        continue
                    for m in clk.finditer(code):
                        port = m.group(1) or m.group(2)
                        if port not in allowed_ports:
                            fail(f"{rel}:{no}: enables clock of GPIO{port}, not used in bsp_pins.h")
                    stripped = clk.sub("", code)
                    if gpio_port.search(stripped) or gpio_pin.search(stripped):
                        fail(f"{rel}:{no}: GPIO port/pin outside bsp_pins.h: {line.strip()}")


def main():
    table, provisional, confirmed, board_reserved = parse_pinout()
    print(f"pinout.md: {len(table)} pins in the DDS-1 table, provisional display/touch: "
          f"{', '.join(sorted(provisional))}")
    print(f"pinout.md: confirmed on-board GPIO functions: {', '.join(sorted(confirmed))}")

    for pin, uses in sorted(table.items()):
        if len(uses) > 1:
            fail(f"pinout.md assigns {pin} more than once: {uses}")

    defined = bsp_pins()
    seen = {}
    for name, pin in defined.items():
        print(f"bsp_pins.h: {name} = {pin}")
        if pin in seen:
            fail(f"bsp_pins.h: {pin} used by {seen[pin]} and {name}")
        seen[pin] = name
        if pin in provisional:
            fail(f"bsp_pins.h: {name} uses provisional display/touch pin {pin}")
        if pin in table:
            fail(f"bsp_pins.h: {name} uses {pin}, assigned in the DDS-1 pinout to {table[pin]}")
        if pin in board_reserved:
            fail(f"bsp_pins.h: {name} uses board-reserved pin {pin}")
        if pin not in confirmed:
            fail(f"bsp_pins.h: {name} uses {pin}, which is not a confirmed on-board function")

    scan_sources({pin[1] for pin in defined.values()})

    print()
    if failures:
        print(f"{len(failures)} check(s) failed")
        return 1
    print("check_pins: all checks passed")
    return 0


if __name__ == "__main__":
    sys.exit(main())
