# Firmware foundation: hardware bring-up checklist

The firmware foundation has been built and checked statically only. Use this
checklist the first time it runs on a WeAct STM32H7xx V1.2 board with an
STM32H743VIT6, and record the results (date, board, who) in the table at the
end.

Connect **only** the WeAct board and the programmer. Do not connect the
display, touch module or any other DDS-1 hardware for these tests.

## Preparation

- [ ] Board marking reads STM32H7xx Core Board **V1.2** and the MCU is an
      **STM32H743VIT6** (not the H750, H723 or H7B0 variant of the same PCB).
- [ ] `tools/clean_build_test.sh` passes on the computer used for flashing.
- [ ] Flash `build/debug/dds1_firmware.elf` (see the README, "Flashing").

## Boot and LED

- [ ] After reset the blue LED blinks at 1 Hz (500 ms on, 500 ms off).
      Measure 10 periods with a stopwatch: about 10 s confirms the SysTick
      time base and therefore the 400 MHz clock to within a few percent.
- [ ] Holding K1 keeps the LED on; releasing it returns to the heartbeat
      (confirms PC13 is active high and the internal pull-down works).
- [ ] No 10-blink burst after a normal power-up.

## Debugger checks

With a debugger attached, halt in the heartbeat loop and read
`platform_boot_info`:

- [ ] `dev_id` = `0x450`.
- [ ] `rev_id`: record it. `0x1003` = revision Y (400 MHz max),
      `0x2003` = revision V (480 MHz possible at VOS0).
- [ ] `sysclk_hz` = 400000000, `cpu_hz` = 400000000, `hclk_hz` = 200000000,
      `pclk1_hz` = `pclk2_hz` = 100000000.
- [ ] `flash_latency` = 2, `vos` = 3 (VOS1).
- [ ] `icache_on`, `dcache_on`, `mpu_on` all true.
- [ ] `app_selftest_result` = 0.
- [ ] `reset_flags` after power-up includes `PLATFORM_RESET_POWER` (bit 0);
      after pressing NRST, `PLATFORM_RESET_PIN` (bit 1).

## Clock measurement (optional, recommended)

The firmware does not drive MCO pins. To measure the clock directly, a
temporary debug build can output SYSCLK/10 on MCO2 (PC9). **PC9 is a microSD
data line on the WeAct board**, so only do this with no card inserted, and
do not commit that change.

## Fault path

Use a temporary debug build, not committed:

- [ ] Trigger a fault (e.g. read from `0x60000000`, blocked by MPU region 0):
      the LED shows the MemManage code (2 short blinks, pause). With the
      debugger attached, execution stops at the breakpoint in
      `platform_fault_entry()`; `platform_fault_record.mmfar` = `0x60000000`
      and `platform_fault_record.pc` points at the faulting load.
- [ ] Reset with NRST: the LED shows 10 fast blinks, then the heartbeat.
- [ ] Reset with NRST again: no 10-blink burst (the record was acknowledged).
- [ ] Trigger the fault again and reset twice *during* the 10-blink burst
      (within 1 s): the burst is shown again after each reset, until one
      completes.

## Results

| Date | Board / MCU marking | rev_id | Result | Notes |
| --- | --- | --- | --- | --- |
| | | | | |
