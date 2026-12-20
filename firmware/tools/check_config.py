#!/usr/bin/env python3
"""Check the DDS-1 clock and startup configuration in the sources.

Clock: recomputes the clock tree from Platform/Inc/platform_clock.h and
checks it against STM32H743 limits at VOS1 (valid on silicon revisions Y
and V), the RM0433 flash wait-state table and the WeAct 25 MHz crystal.

Startup: checks that the startup file is the ST template plus only the
documented DDS-1 call, and that the build defines what system_stm32h7xx.c
and the startup sequence depend on.
"""
import os
import re
import sys

HERE = os.path.dirname(os.path.abspath(__file__))
FW = os.path.dirname(HERE)
failures = []


def fail(msg):
    failures.append(msg)
    print("FAIL:", msg)


def ok(msg):
    print("ok:  ", msg)


def read(rel):
    return open(os.path.join(FW, rel), encoding="utf-8").read()


def macros(text):
    vals = {}
    for name, expr in re.findall(r"#define\s+(PLATFORM_\w+)\s+(.+?)(?:/\*.*)?$", text, re.M):
        expr = re.sub(r"(\d+)u\b", r"\1", expr.strip())
        vals[name] = expr
    resolved = {}

    def ev(name, depth=0):
        if name in resolved:
            return resolved[name]
        expr = vals[name]
        expr = re.sub(r"\bPLATFORM_\w+\b", lambda m: str(ev(m.group(0), depth + 1)), expr)
        resolved[name] = int(eval(expr.replace("/", "//"), {"__builtins__": {}}))
        return resolved[name]

    for n in vals:
        try:
            ev(n)
        except Exception:
            pass
    return resolved


# RM0433 flash wait states at VOS1 (AXI clock upper bound per WS).
VOS1_WS = [(0, 70e6), (1, 140e6), (2, 210e6), (3, 225e6)]


def check_clock():
    m = macros(read("Platform/Inc/platform_clock.h"))
    hse, ref, vco = m["PLATFORM_HSE_HZ"], m["PLATFORM_PLL1_REF_HZ"], m["PLATFORM_PLL1_VCO_HZ"]
    sysclk, cpu, hclk, apb = (m["PLATFORM_SYSCLK_HZ"], m["PLATFORM_CPU_HZ"],
                              m["PLATFORM_HCLK_HZ"], m["PLATFORM_APB_HZ"])
    print(f"HSE {hse/1e6:g} MHz, ref {ref/1e6:g} MHz, VCO {vco/1e6:g} MHz, SYSCLK {sysclk/1e6:g} MHz, "
          f"CPU {cpu/1e6:g} MHz, HCLK {hclk/1e6:g} MHz, APB {apb/1e6:g} MHz, "
          f"VOS{m['PLATFORM_VOS']}, {m['PLATFORM_FLASH_WS']} WS")

    checks = [
        (hse == 25_000_000, "HSE is the 25 MHz WeAct crystal"),
        (4e6 <= ref <= 8e6, "PLL1 reference in 4-8 MHz (PLL1RGE range 2)"),
        (192e6 <= vco <= 836e6, "PLL1 VCO in the wide range 192-836 MHz"),
        (m["PLATFORM_PLL1_P"] % 2 == 0, "DIVP1 even"),
        (m["PLATFORM_VOS"] == 1, "VOS1 selected"),
        (cpu <= 400e6, "CPU <= 400 MHz (VOS1 limit, revisions Y and V)"),
        (hclk <= 200e6, "HCLK <= 200 MHz (VOS1)"),
        (apb <= 100e6, "APB clocks <= 100 MHz (VOS1)"),
    ]
    for cond, msg in checks:
        (ok if cond else fail)(msg)

    needed_ws = next(ws for ws, fmax in VOS1_WS if hclk <= fmax)
    if m["PLATFORM_FLASH_WS"] != needed_ws:
        fail(f"flash wait states {m['PLATFORM_FLASH_WS']}, table requires {needed_ws}")
    else:
        ok(f"flash latency {needed_ws} WS matches RM0433 at VOS1 for {hclk/1e6:g} MHz")

    src = read("Platform/Src/platform_clock.c")
    expect = {
        f"FLASH_LATENCY_{m['PLATFORM_FLASH_WS']}": "flash latency passed to HAL",
        "PWR_REGULATOR_VOLTAGE_SCALE1": "VOS1 programmed",
        "RCC_PLL1VCIRANGE_2": "PLL1 input range 4-8 MHz programmed",
        "RCC_PLL1VCOWIDE": "wide VCO programmed",
        "RCC_HSE_ON": "HSE crystal (not bypass)",
        "PWR_LDO_SUPPLY": "LDO supply",
        "RCC_SYSCLK_DIV1": "D1CPRE /1",
        "RCC_HCLK_DIV2": "HPRE /2",
    }
    for token, msg in expect.items():
        (ok if token in src else fail)(f"platform_clock.c: {msg} ({token})")

    conf = read("Core/Inc/stm32h7xx_hal_conf.h")
    mhse = re.search(r"#define\s+HSE_VALUE\s+\((\d+)UL\)", conf)
    if not mhse or int(mhse.group(1)) != hse:
        fail("stm32h7xx_hal_conf.h HSE_VALUE does not match 25 MHz")
    cmake = read("cmake/stm32h743.cmake")
    if "HSE_VALUE=25000000UL" not in cmake:
        fail("cmake/stm32h743.cmake does not define HSE_VALUE=25000000UL")
    else:
        ok("HSE_VALUE = 25 MHz in hal_conf and CMake")


def check_startup():
    s = read("startup/startup_stm32h743xx.s")
    order = ["ldr   sp, =_estack", "bl  ExitRun0Mode", "bl  SystemInit", "LoopCopyDataInit",
             "LoopFillZerobss", "bl platform_init_ram_sections", "bl __libc_init_array", "bl  main"]
    pos = -1
    for token in order:
        p = s.find(token)
        if p < 0 or p < pos:
            fail(f"startup: '{token}' missing or out of order")
            return
        pos = p
    ok("startup: SP, ExitRun0Mode, SystemInit, .data, .bss, RAM sections, constructors, main")

    upstream = os.path.join(FW, "Drivers/CMSIS/Device/ST/STM32H7xx/Source/Templates/gcc/startup_stm32h743xx.s")
    if os.path.exists(upstream):
        up = open(upstream, encoding="utf-8").read().splitlines()
        ours = s.splitlines()
        added = [l for l in ours if l not in up]
        removed = [l for l in up if l not in ours]
        code_added = [l for l in added if l.strip() and not l.strip().startswith(("/*", "*", "the ", "  *"))
                      and "DDS-1" not in l and "platform_memory.c" not in l]
        if removed or code_added != ["    bl platform_init_ram_sections"]:
            fail(f"startup differs from ST template beyond the DDS-1 call: +{code_added} -{removed}")
        else:
            ok("startup: identical to ST cmsis-device-h7 template except the DDS-1 call")

    cmake = read("cmake/stm32h743.cmake")
    for define, why in [("STM32H743xx", "device"), ("USE_PWR_LDO_SUPPLY", "ExitRun0Mode selects LDO"),
                        ("DATA_IN_D2_SRAM", "SystemInit enables SRAM1-3 clocks before zeroing")]:
        (ok if re.search(rf"^\s*{define}\b", cmake, re.M) else fail)(f"CMake defines {define} ({why})")
    for flag in ["-mcpu=cortex-m7", "-mfpu=fpv5-d16", "-mfloat-abi=hard", "-mthumb"]:
        (ok if flag in cmake else fail)(f"CMake CPU flag {flag}")


def main():
    check_clock()
    check_startup()
    print()
    if failures:
        print(f"{len(failures)} check(s) failed")
        return 1
    print("check_config: all checks passed")
    return 0


if __name__ == "__main__":
    sys.exit(main())
