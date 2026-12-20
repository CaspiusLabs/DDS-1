#!/usr/bin/env python3
"""Validate the linked DDS-1 firmware ELF against the documented memory map.

Checks:
  * vector table at 0x08000000, initial SP = top of DTCM, Thumb reset
    handler inside flash;
  * every allocated section lies inside the memory it is meant for;
  * DMA sections sit in their MPU non-cacheable windows, 32-byte aligned;
  * the stack guard is 32-byte aligned (MPU region requirement);
  * the special-section probes of the self-test are present;
  * the binary contains no section outside flash with file contents
    (i.e. the .bin is a pure flash image).

Uses arm-none-eabi-readelf / -nm / -objcopy only; no Python packages.
"""
import argparse
import os
import re
import struct
import subprocess
import sys
import tempfile

ITCM = (0x00000000, 64 * 1024)
FLASH = (0x08000000, 2048 * 1024)
DTCM = (0x20000000, 128 * 1024)
AXI = (0x24000000, 480 * 1024)
AXI_DMA = (0x24078000, 32 * 1024)
SRAM1_DMA = (0x30000000, 128 * 1024)
SRAM23 = (0x30020000, 160 * 1024)
SRAM4_DMA = (0x38000000, 64 * 1024)

# section name -> (VMA region, LMA region or None if same / NOLOAD)
EXPECTED = {
    ".isr_vector": (FLASH, None),
    ".text": (FLASH, None),
    ".rodata": (FLASH, None),
    ".ARM": (FLASH, None),
    ".preinit_array": (FLASH, None),
    ".init_array": (FLASH, None),
    ".fini_array": (FLASH, None),
    ".itcm_text": (ITCM, FLASH),
    ".data": (DTCM, FLASH),
    ".bss": (DTCM, None),
    ".noinit": (DTCM, None),
    "._user_heap_stack": (DTCM, None),
    ".axi_bss": (AXI, None),
    ".dma_d1": (AXI_DMA, None),
    ".dma_d2": (SRAM1_DMA, None),
    ".d2_bss": (SRAM23, None),
    ".dma_d3": (SRAM4_DMA, None),
}
OPTIONAL = {".preinit_array", ".init_array", ".fini_array", ".ARM"}
DMA_SECTIONS = {".dma_d1", ".dma_d2", ".dma_d3"}
REQUIRED_SYMBOLS = [
    "Reset_Handler", "HardFault_Handler", "MemManage_Handler", "BusFault_Handler",
    "UsageFault_Handler", "NMI_Handler", "SysTick_Handler", "platform_init_ram_sections",
    "_estack", "_stack_guard", "_sheap", "_eheap", "main",
    "platform_fault_record", "platform_fault_stack",
]

failures = []


def fail(msg):
    failures.append(msg)
    print("FAIL:", msg)


def ok(msg):
    print("ok:  ", msg)


def inside(addr, size, region):
    base, length = region
    return base <= addr and addr + size <= base + length


def run(cmd):
    return subprocess.run(cmd, check=True, capture_output=True, text=True).stdout


def sections(prefix, elf):
    out = run([prefix + "readelf", "-S", "-W", elf])
    result = {}
    for line in out.splitlines():
        m = re.match(r"\s*\[\s*\d+\]\s+(\S+)\s+(\S+)\s+([0-9a-f]+)\s+([0-9a-f]+)\s+([0-9a-f]+)\s+\S+\s+(\S*)", line)
        if m:
            name, typ, addr, off, size, flags = m.groups()
            result[name] = dict(type=typ, addr=int(addr, 16), size=int(size, 16), flags=flags)
    return result


def load_addresses(prefix, elf):
    """VMA -> LMA from the program headers."""
    out = run([prefix + "readelf", "-l", "-W", elf])
    segs = []
    for line in out.splitlines():
        m = re.match(r"\s*LOAD\s+0x[0-9a-f]+\s+0x([0-9a-f]+)\s+0x([0-9a-f]+)\s+0x([0-9a-f]+)\s+0x([0-9a-f]+)", line)
        if m:
            vaddr, paddr, filesz, memsz = (int(x, 16) for x in m.groups())
            segs.append((vaddr, paddr, filesz, memsz))
    return segs


def symbols(prefix, elf):
    out = run([prefix + "nm", elf])
    syms = {}
    for line in out.splitlines():
        parts = line.split()
        if len(parts) == 3:
            syms[parts[2]] = int(parts[0], 16)
    return syms


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--elf", required=True)
    ap.add_argument("--tool-prefix", default="arm-none-eabi-")
    args = ap.parse_args()
    prefix = args.tool_prefix

    secs = sections(prefix, args.elf)
    syms = symbols(prefix, args.elf)
    segs = load_addresses(prefix, args.elf)

    for name in REQUIRED_SYMBOLS:
        if name not in syms:
            fail(f"symbol {name} missing")
    if failures:
        return 1

    # Vector table.
    with tempfile.TemporaryDirectory() as tmp:
        vec = os.path.join(tmp, "vec.bin")
        run([prefix + "objcopy", "-O", "binary", "--only-section=.isr_vector", args.elf, vec])
        with open(vec, "rb") as f:
            sp, reset = struct.unpack("<II", f.read(8))
    if secs[".isr_vector"]["addr"] != FLASH[0]:
        fail(".isr_vector not at 0x08000000")
    else:
        ok(".isr_vector at 0x08000000")
    if sp != DTCM[0] + DTCM[1] or sp != syms["_estack"]:
        fail(f"initial SP 0x{sp:08x}, expected 0x{DTCM[0] + DTCM[1]:08x}")
    else:
        ok(f"initial SP = 0x{sp:08x} (top of DTCM)")
    if reset & 1 == 0 or not inside(reset & ~1, 2, FLASH) or (reset & ~1) != syms["Reset_Handler"]:
        fail(f"reset vector 0x{reset:08x} is not the Thumb Reset_Handler in flash")
    else:
        ok(f"reset vector 0x{reset:08x} -> Reset_Handler (Thumb, flash)")

    # Section placement.
    for name, (region, lma_region) in EXPECTED.items():
        s = secs.get(name)
        if s is None:
            if name not in OPTIONAL:
                fail(f"section {name} missing")
            continue
        if s["size"] and not inside(s["addr"], s["size"], region):
            fail(f"{name} at 0x{s['addr']:08x}+0x{s['size']:x} outside its region 0x{region[0]:08x}+0x{region[1]:x}")
            continue
        if lma_region and s["size"]:
            lmas = [p + (s["addr"] - v) for v, p, fs, ms in segs if v <= s["addr"] < v + ms]
            if not lmas or not inside(lmas[0], s["size"], lma_region):
                fail(f"{name} load address not in flash")
                continue
        if name in DMA_SECTIONS and (s["addr"] % 32 or s["size"] % 32):
            fail(f"{name} not 32-byte aligned")
            continue
        ok(f"{name:18s} 0x{s['addr']:08x} size 0x{s['size']:x}")

    # Unexpected allocated sections.
    for name, s in secs.items():
        if "A" in s["flags"] and s["size"] and name not in EXPECTED:
            fail(f"unexpected allocated section {name} at 0x{s['addr']:08x}")

    # Only flash content in the loadable image.
    for vaddr, paddr, filesz, memsz in segs:
        if filesz and not inside(paddr, filesz, FLASH):
            fail(f"LOAD segment with contents at LMA 0x{paddr:08x} outside flash")
    ok("all file-backed LOAD segments are in flash")

    # Stack guard and stack size.
    guard = syms["_stack_guard"]
    if guard % 32:
        fail(f"_stack_guard 0x{guard:08x} is not 32-byte aligned")
    else:
        ok(f"stack guard at 0x{guard:08x}; stack space above it: {syms['_estack'] - guard} bytes")
    if syms["_estack"] - guard < 0x2000:
        fail("less than 8 KB of stack")
    if syms["_eheap"] - syms["_sheap"] < 0x4000:
        fail("heap smaller than 16 KB")

    # Fault path: persistent record in .noinit, fault stack 8-byte aligned.
    noinit = secs[".noinit"]
    rec = syms["platform_fault_record"]
    if not (noinit["addr"] <= rec < noinit["addr"] + noinit["size"]):
        fail("platform_fault_record is not in .noinit (would be zeroed at boot)")
    else:
        ok(f"platform_fault_record in .noinit at 0x{rec:08x}")
    fstack = syms["platform_fault_stack"]
    if fstack % 8 or not inside(fstack, 1024, DTCM):
        fail(f"platform_fault_stack 0x{fstack:08x} not 8-byte aligned in DTCM")
    else:
        ok(f"fault stack 0x{fstack:08x}-0x{fstack + 1024:08x}, 8-byte aligned")

    # Self-test probes present in each special section.
    for sec in [".axi_bss", ".dma_d1", ".dma_d2", ".d2_bss", ".dma_d3", ".itcm_text"]:
        if secs.get(sec, {}).get("size", 0) == 0:
            fail(f"{sec} is empty: self-test probe missing")

    print()
    if failures:
        print(f"{len(failures)} check(s) failed")
        return 1
    print("check_elf: all checks passed")
    return 0


if __name__ == "__main__":
    sys.exit(main())
