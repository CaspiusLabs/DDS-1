# DX7 engine benchmark

Builds the open DX7 engine from `fm1_open/web/synth` on a PC and measures
how long it takes to render one 128-frame block at 44.1 kHz with 1 to 32
voices held (sustain pedal on, factory program 0).

```sh
git submodule update --init
make            # host build
./dx7_bench 0 5 # program 0, 5 s of audio per run
make m7-check   # cross-compile the engine for Cortex-M7 (needs arm-none-eabi-gcc)
```

## Results (20 December 2026)

Host: cloud VM, Intel Xeon, gcc -O2, one core.

| Voices | us per block | CPU of real time |
| --- | --- | --- |
| 1 | 2.6 | 0.1 % |
| 8 | 18.4 | 0.6 % |
| 16 | 35.9 | 1.2 % |
| 32 | 73.1 | 2.5 % |

Cost is linear, about 2.3 us per voice per block on the host. One voice
needs 416 bytes of state. The engine compiles for Cortex-M7 without changes:
17.4 KB of code and 4.2 KB of static data (`make m7-check`).

The real voice count on the STM32H743 can only be measured on the board.
At 480 MHz the M7 should leave a lot of room above the 12 voices of the
FM-1, but the host number does not translate directly: memory placement
(ITCM/DTCM for the inner loop and tables) will matter.
