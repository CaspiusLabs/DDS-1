# 4-inch ST7796 display and FT6336U touch module

Integration specification for the DDS-1 display and capacitive touch module,
and the planned firmware architecture around it.

> [!WARNING]
> **Do not connect this module directly to the STM32H743 yet.**
> The module's signal voltage levels, pull-up voltages, reset and backlight
> circuits and both FPC connector pinouts have not been confirmed. A 5 V
> module supply does not mean the signal pins accept, or produce, 3.3 V
> logic levels. Wire it to the MCU only after every item in the
> [hardware verification checklist](#11-hardware-verification-checklist) has
> been confirmed from module documentation or measurement.

**Status:** documentation and planning only. Nothing in this document has
been tested on hardware. No ST7796 or FT6336U driver exists in the
repository yet. All MCU pin assignments are provisional proposals taken from
[the DDS-1 pinout](../pinout.md).

How to read this document:

- **Confirmed** means stated by the seller's specification for the purchased
  module, or by a cited datasheet or board schematic. Seller specifications
  are not independently verified.
- **Controller datasheet** means a property of the controller IC itself. The
  module may add regulators, level shifters, pull-ups or other circuits that
  change what the MCU sees on the connector, so these values do not
  automatically apply at the module pins.
- **Unverified** means not known yet. Do not design around a guess.

## 1. Module overview

DDS-1 uses a 4-inch 320 x 480 colour TFT with a capacitive touch panel as its
main user interface. The FM-1 user interface is 240 x 240, so the larger
panel can host a 240 x 240 FM-1 compatible area plus DDS-1 specific controls
(see the [README](../../README.md#project-goals-and-fm-1-compatibility)).

The module contains two independent parts:

- an LCD panel driven by an **ST7796** controller over a 4-line SPI interface;
- a capacitive touch panel read by an **FT6336U** controller over I²C.

The LCD and the touch panel have **separate FPC connectors**. Their pinouts,
supply requirements and electrical characteristics must be documented
separately and must not be assumed to be interchangeable.

## 2. Confirmed specifications

Source: seller's specification of the selected module, as recorded for this
project. These values are as declared by the seller and have not been
measured.

| Parameter | Value | Source |
| --- | --- | --- |
| Diagonal | 4 inches | Seller |
| Resolution | 320 x 480 pixels | Seller |
| LCD controller | ST7796 | Seller |
| LCD interface | 4-line SPI (SCK, MOSI, CS, D/C) | Seller |
| Touch type | Capacitive | Seller |
| Touch controller | FT6336U | Seller |
| Touch interface | I²C | Seller |
| Module supply | 5 V | Seller |
| Backlight | 8 white LEDs | Seller |
| Backlight current | approximately 103 mA (declared) | Seller |
| Connectors | Separate FPC connectors for LCD and touch | Seller / project owner |

Controller-level facts from the public datasheets (see
[references](#13-references-and-source-links)). These describe the bare ICs,
not the module connector:

| Controller | Parameter | Datasheet value |
| --- | --- | --- |
| ST7796S | I/O supply VDDI | 1.65 V to 3.3 V |
| ST7796S | Input high / low level | VIH ≥ 0.7 x VDDI, VIL ≤ 0.3 x VDDI |
| ST7796S | Absolute maximum logic input | VDDI + 0.5 V (inputs are not 5 V tolerant at the IC) |
| ST7796S | 4-line serial write clock cycle | 66 ns minimum (about 15 MHz) |
| ST7796S | 4-line serial read clock cycle | 150 ns minimum |
| ST7796S | Reset (RESX) | Active low |
| ST7796S | Pixel formats | 16-bit (RGB565) and 18-bit (RGB666) |
| ST7796S | TE output | Tearing-effect signal, may be left open |
| FT6336U | Supply VDD | 2.8 V to 3.6 V (features list; DC table lists 2.8 V to 3.3 V) |
| FT6336U | I/O supply IOVCC | 1.8 V to 3.6 V |
| FT6336U | Input high / low level | VIH ≥ 0.7 x IOVCC, VIL ≤ 0.3 x IOVCC |
| FT6336U | I²C clock | 10 kHz to 400 kHz |
| FT6336U | Reset (RSTN) | Active low, at least 5 ms low |
| FT6336U | Ready after reset | First touch report at least 300 ms after reset |
| FT6336U | Touch points | Up to two |
| FT6336U | Operating current | 4.32 mA typical (2.8 V, 4-inch panel, 75 Hz report rate) |

The seller names the LCD controller "ST7796". The datasheet used here is for
the ST7796S. The exact controller variant fitted to the module is unverified.

## 3. Unverified specifications

The following are **not known** and must be confirmed from the module
schematic, the seller's documentation, or measurements on the actual module
before wiring:

| Item | Why it matters |
| --- | --- |
| LCD SPI input voltage tolerance at the FPC | The ST7796S I/O rail is at most 3.3 V. If the module has no level shifting, 5 V logic would damage it; if it has 5 V level shifters, 3.3 V MCU outputs may not reach a valid high level. |
| LCD I/O supply (VDDI) and whether an on-module regulator exists | Determines the valid logic levels at the connector. |
| LCD SDO/MISO presence and level | Needed only to read controller registers; must not drive the MCU above 3.3 V. |
| Touch I²C voltage levels | FT6336U IOVCC may be 1.8 V or another rail; the bus must stay at or below 3.3 V. |
| Touch pull-up resistors on the module and their voltage | Pull-ups to 5 V on SDA/SCL would back-drive the MCU and the WeAct board's 3.3 V pull-ups. |
| Touch INT output type and level | Push-pull or open drain, and its high level. |
| LCD reset polarity and electrical requirements | Datasheet says active low at the IC; any on-module RC or level circuit is unknown. |
| Touch reset polarity and electrical requirements | Same as above, for the touch FPC. |
| Backlight input circuit | Whether the LED pin is an anode, a cathode, a transistor base or a PWM input; whether current-limiting resistors are on the module; which rail feeds the LEDs. |
| Backlight current at which voltage | The declared 103 mA does not say from which rail. |
| Whether an external transistor is required for the backlight | Depends on the backlight input circuit. |
| LCD FPC: pin count, pitch, contact side, orientation, signal assignment | Required to build any adapter or cable. |
| Touch FPC: pin count, pitch, contact side, orientation, signal assignment | Required to build any adapter or cable. |
| Whether LCD and touch share any supply or ground pins | Affects power wiring and the reset strategy. |
| Supported pixel format over 4-line SPI on this module | RGB565 is planned; confirm the module accepts it. |
| Panel orientation, scan direction and native touch coordinate axes | Required for the coordinate transformation. |
| Touch I²C slave address | Commonly reported as 0x38 for FT6x36 parts, but not stated in the datasheet copy used here. Confirm with an I²C scan. |

**Do not invent values for these items.** Record each one in this document,
with its source, once it is known.

## 4. LCD and touch architecture

```text
     Module supply: 5 V (seller spec). Which FPC carries which
     supply, and at what voltage, is unverified.
         |                                  |
  +------+----------+             +---------+-------+
  | LCD + backlight |             | Touch panel     |
  | ST7796          |             | FT6336U         |
  | LCD FPC         |             | Touch FPC       |
  +------+----------+             +---------+-------+
         | SPI2: SCK, MOSI,                 | I2C1: SCL, SDA,
         | CS, DC, LCD RESET,               | touch INT,
         | backlight                        | touch RESET
         |                                  |
  +------+----------------------------------+-------+
  |        WeAct STM32H743VIT6 (3.3 V logic)        |
  +-------------------------------------------------+
```

- The LCD and touch are separate devices on separate buses: SPI2 for the
  LCD, I²C1 for the touch controller.
- LCD RESET and touch RESET are **separate signals** on separate FPC
  connectors. They are not shared unless the module schematic proves that
  this is safe (same polarity, same voltage, compatible timing).
- Touch INT tells the MCU that new touch data is ready; the touch controller
  is otherwise polled over I²C.
- The connection between the FPCs and the MCU (adapter board, cable,
  level shifters if needed) is not designed yet. See section 10.

## 5. Proposed connection to STM32H743

**Provisional.** These are proposals from [the DDS-1 pinout](../pinout.md).
They have not been validated electrically, in STM32CubeMX, or on hardware.

### Display (SPI2)

| Signal | MCU pin | Function | Notes |
| --- | --- | --- | --- |
| SCK | PB13 | SPI2_SCK (AF5) | |
| MOSI | PC1 | SPI2_MOSI (AF5) | PB15 is taken by USB host |
| CS | PB12 | GPIO output | Software chip select |
| DC (D/C, RS) | PD8 | GPIO output | Command / data select |
| LCD RESET | PD9 | GPIO output | LCD only, not shared with touch |
| Backlight | PD10 | GPIO output | Through a driver transistor if the module needs one (see section 8) |
| MISO (SDO) | not assigned | | Optional; only for reading controller registers |
| TE | not assigned | | Optional tearing-effect input |

### Touch (I²C1)

| Signal | MCU pin | Function | Notes |
| --- | --- | --- | --- |
| SCL | PB8 | I2C1_SCL (AF4) | WeAct board has a 4.7 kOhm pull-up to 3.3 V |
| SDA | PB9 | I2C1_SDA (AF4) | WeAct board has a 4.7 kOhm pull-up to 3.3 V |
| INT | PA10 | GPIO input, EXTI line 10 | |
| Touch RESET | **not assigned** | GPIO output | Separate GPIO, assignment pending |

### Conflict check

The proposed pins were checked against the current [DDS-1 pinout](../pinout.md)
and the WeAct STM32H7xx V1.2 schematic
([board reference](weact-stm32h7xx.md)):

| Pin | DDS-1 usage elsewhere | WeAct V1.2 board usage | Result |
| --- | --- | --- | --- |
| PB13 | none | header only | No conflict found |
| PC1 | none | header only | No conflict found |
| PB12 | none | header only | No conflict found |
| PD8 | none | header only | No conflict found |
| PD9 | none | header only | No conflict found |
| PD10 | none | header only | No conflict found |
| PB8 | none | Camera connector DVP_SCL (I2C1_SCL), 4.7 kOhm pull-up to 3.3 V (R16) | OK while the camera connector is unused |
| PB9 | none | Camera connector DVP_SDA (I2C1_SDA), 4.7 kOhm pull-up to 3.3 V (R17) | OK while the camera connector is unused |
| PA10 | none | header only | No conflict found. EXTI line 10 is shared with PB10 (matrix column) and PE10 (on-board LCD backlight), but neither is planned as an interrupt source |

Notes:

- PB8 and PB9 already have 4.7 kOhm pull-ups to 3.3 V on the WeAct board.
  Do not add further pull-ups until the touch module's own pull-ups, and their
  voltage, are known. Parallel pull-ups lower the effective resistance; that
  is acceptable within limits, but pull-ups to any rail above 3.3 V are not.
- The touch RESET GPIO is still to be chosen. Pins not used by the current
  DDS-1 pinout or by the WeAct on-board peripherals include PA9, PB5 and PC0.
  These are candidates to evaluate in STM32CubeMX, not assignments. PA9 is
  often used for USB VBUS sensing, so check the USB configuration before
  choosing it.
- To the best of our reading of the STM32H743 alternate-function table,
  PD10 has no timer channel, so hardware PWM dimming on PD10 is not possible.
  Confirm in STM32CubeMX. See section 8.
- No unrelated pin assignments are changed by this document.

## 6. Power requirements and estimated current

The seller specifies a 5 V module supply. In the DDS-1 power plan the 5 V
rail comes from the step-down converter (see [the pinout](../pinout.md) and
[schematic](../schematic/README.md)).

| Load | Estimate | Basis |
| --- | --- | --- |
| Backlight, 8 white LEDs | about 103 mA | Seller declaration; supply rail not stated |
| ST7796 logic and panel drive | unknown | Not in the seller specification; measure |
| FT6336U | about 4.3 mA typical | Datasheet, at 2.8 V and 75 Hz report rate |
| On-module regulator losses | unknown | Depends on whether a regulator exists |
| **Planning budget** | **150 mA on 5 V** | 103 mA + 4.3 mA + margin for unknown loads; replace with a measured value |

The 150 mA figure is a **planning estimate**, not a measurement. Measure the
module's 5 V current with the backlight off, at full brightness, and during
continuous SPI writes, and record the results here.

The backlight current is far beyond what an STM32 GPIO pin may source or
sink, so the backlight must never be powered directly from an MCU pin.

## 7. Logic-level considerations

The STM32H743 uses 3.3 V logic. Some STM32H743 pins are 5 V tolerant (FT)
as inputs under the conditions given in the device datasheet, and others,
including several analog-capable pins, are not. Input tolerance never makes
an output 5 V capable, and it does not protect the module.

Rules for DDS-1:

1. **Do not assume that a 5 V supply means 5 V or 3.3 V signal levels.**
   Determine the logic level of every connector pin before wiring.
2. If the module's SPI inputs are directly connected to the ST7796 (no level
   shifter), they must be driven at or below the controller's VDDI. With
   VDDI = 3.3 V, the STM32 can drive them directly.
3. If the module has 5 V level shifters on its inputs, check that a 3.3 V
   high level from the STM32 meets their input threshold.
4. Any signal from the module to the MCU (touch INT, I²C SDA, optional SDO)
   must not exceed 3.3 V unless the MCU pin is confirmed 5 V tolerant in that
   configuration. For I²C, confirm that no module pull-up goes to 5 V.
5. If the levels do not match, add a level-translation stage. The choice of
   translator (unidirectional for SPI, open-drain bidirectional for I²C)
   depends on the confirmed levels and SPI speed, and is not made here.

## 8. Backlight control considerations

The backlight input circuit on the module is unknown. Possible cases, each of
which needs a different solution:

| Module backlight input | What DDS-1 would need |
| --- | --- |
| Logic-level enable or PWM input driving an on-module transistor | Drive directly from PD10, if the input level is compatible |
| LED anode (with on-module resistors) | High-side switch from the correct supply rail |
| LED cathode (with on-module resistors) | Low-side N-channel MOSFET or NPN transistor |
| Bare LEDs without resistors | Current limiting or a constant-current driver, plus a switch |

- At about 103 mA the backlight cannot be driven from a GPIO in any case
  where the GPIO supplies the LED current.
- Brightness control by PWM needs a timer channel. PD10 appears to have none
  (to be confirmed), so the options are on/off control on PD10, software PWM,
  or moving the backlight to a timer-capable pin in a later pinout revision.
  No pin change is made by this document.
- Keep the backlight off until the LCD has been initialised and the first
  frame written, to avoid showing uninitialised panel contents at power-up.
- The backlight current flows through the module's 5 V and ground path;
  include it in the 5 V budget and in the ground return planning.

## 9. Reset and interrupt handling

### LCD reset (PD9)

- ST7796S RESX is active low at the IC. The module's reset circuit is
  unverified.
- Planned sequence, to be checked against the datasheet timing and the
  module: drive RESET low, wait, release high, wait for the controller to
  become ready, then send the initialisation commands. Take exact pulse
  width and wait times from the ST7796S datasheet, not from example code.
- A software reset command can be used in addition, but does not replace a
  defined hardware reset at power-up.

### Touch reset (GPIO not assigned)

- FT6336U RSTN is active low at the IC, with a minimum low time of 5 ms and
  at least 300 ms before the first touch report.
- **The touch RESET uses its own GPIO.** It must not be tied to the LCD reset
  on PD9: the two controllers have different reset timing and sit on
  different FPC connectors with unverified circuits.
- Until a GPIO is assigned, the touch reset input must not be left floating
  if the module requires it to be driven. Check the module circuit.

### Touch interrupt (PA10)

- Configure PA10 as an EXTI input. The edge (falling or rising) and whether
  INT is push-pull or open drain must be confirmed on the module; if it is
  open drain, a pull-up to 3.3 V is required.
- Keep the interrupt handler short: it only records that new data is
  available. The I²C read happens outside the interrupt, in the touch driver
  task or main loop.
- A polling fallback (read touch status at a fixed rate) is useful for bring-up
  and if INT turns out to be unreliable.

## 10. FPC connector documentation requirements

Before any adapter board or cable is designed, document **each** FPC
connector separately with:

| Item | LCD FPC | Touch FPC |
| --- | --- | --- |
| Number of pins | unknown | unknown |
| Pitch | unknown | unknown |
| Contact side (top or bottom) | unknown | unknown |
| Orientation relative to the panel | unknown | unknown |
| Pin 1 location and marking | unknown | unknown |
| Signal name per pin | unknown | unknown |
| Supply pins and their voltage | unknown | unknown |
| Logic level per signal | unknown | unknown |
| Mating connector part number | unknown | unknown |
| Source of the information (drawing, schematic, measurement) | unknown | unknown |

Record a photo-based description and continuity measurements in addition to
any seller drawing. Do not copy third-party datasheets or drawings into this
repository unless their redistribution terms clearly allow it; link to the
original instead.

## 11. Hardware verification checklist

Complete every item, and record the result and its source in this document,
before connecting the module to the MCU.

- [ ] Identify the exact module (seller listing, part number, PCB markings).
- [ ] Obtain the module schematic or reverse-engineer the relevant circuits.
- [ ] Document the LCD FPC: pin count, pitch, orientation, contact side, pin 1, signal names.
- [ ] Document the touch FPC: pin count, pitch, orientation, contact side, pin 1, signal names.
- [ ] Confirm the LCD controller variant (for example by reading its ID register once wiring is safe).
- [ ] Measure the LCD I/O supply (VDDI) and determine whether SPI inputs are level-shifted.
- [ ] Confirm the logic level of every LCD input: SCK, MOSI, CS, DC, RESET.
- [ ] Measure the touch IOVCC / I²C high level.
- [ ] Locate any pull-ups on SDA, SCL and INT on the module and measure their supply voltage.
- [ ] Confirm the touch INT output type, polarity and level.
- [ ] Confirm LCD reset polarity and any on-module reset circuit.
- [ ] Confirm touch reset polarity and any on-module reset circuit.
- [ ] Identify the backlight circuit and decide whether an external transistor or driver is needed.
- [ ] Measure the backlight current and the rail it is drawn from.
- [ ] Measure total module current on 5 V: backlight off, backlight on, during SPI writes.
- [ ] Assign the touch RESET GPIO in STM32CubeMX and update [the pinout](../pinout.md).
- [ ] Validate all proposed pins and alternate functions in STM32CubeMX.
- [ ] Confirm the touch I²C address with a bus scan at 3.3 V.
- [ ] Confirm the supported pixel format and the native scan orientation.
- [ ] Only then: connect the module to the MCU, first with SPI at a low clock rate.

## 12. Firmware architecture (planned)

This section describes the intended structure. **No driver is implemented
yet**, and none is implemented by this document.

### Layers

```text
  GUI layer (widgets, FM-1 240x240 window, DDS-1 screens)
        |                         ^
        | draw into regions       | touch events (down, move, up)
        v                         |
  Display service                 Input service
  (dirty rectangles, flush)       (event queue, gestures later)
        |                         ^
        v                         |
  ST7796 driver                   FT6336U driver
  (init, set window, write)       (reset, read points)
        |                         ^
        v                         |
  SPI2 + DMA, GPIO                I2C1, EXTI (PA10), GPIO
```

- **Separate drivers.** The ST7796 driver and the FT6336U driver are
  independent modules with no shared state. Each owns its own reset GPIO.
- **Hardware abstraction.** Drivers expose small interfaces (for the LCD:
  initialise, set address window, write pixels, set orientation, backlight;
  for touch: initialise, read raw points). Bus access goes through a thin
  SPI/I²C layer so that drivers can be tested on the host.
- **GUI independence.** The GUI layer works with logical coordinates and
  colour buffers and never touches registers, SPI or I²C directly. Replacing
  the panel or the touch controller should only change a driver.
- **FM-1 compatibility.** `fm1_screen_*` (see [board/dds1](../../board/dds1/README.md))
  is implemented on top of the display service, mapped to a 240 x 240 window
  inside the 320 x 480 panel.

### SPI2 with DMA

- Pixel data is sent with SPI2 TX DMA so that the CPU is free for audio
  rendering while a region is being flushed.
- The ST7796S datasheet gives a 66 ns minimum write clock cycle (about
  15 MHz) for the serial interface. A full 320 x 480 RGB565 frame is
  307,200 bytes; at 15 MHz that takes about 164 ms, i.e. roughly six full
  frames per second. Higher SPI clocks may work on a given module but are
  outside the datasheet specification and must be tested, not assumed.
- Because full-frame updates are slow, the design relies on partial updates.
- DMA1 and DMA2 on the STM32H743 cannot access DTCM. DMA source buffers must
  be placed in AXI SRAM or SRAM1 to SRAM3. With the D-cache enabled, either
  clean the cache for the buffer before starting DMA or place DMA buffers in
  a non-cacheable MPU region.
- The audio path (SAI1 DMA) has priority over display DMA. Choose DMA
  stream priorities accordingly in CubeMX.

### Partial updates and dirty rectangles

- The GUI marks only the regions that changed (a parameter value, a meter, an
  envelope graph) as dirty.
- The display service merges overlapping or adjacent dirty rectangles and
  flushes each one using the controller's column/row address window, so only
  changed pixels cross the SPI bus.
- A parameter change (for example turning an encoder) redraws only the
  affected widget, never the full screen.
- Full-screen redraws happen only on screen changes and on start-up.
- Flushes are rate limited (for example to the panel's practical frame rate)
  so that fast encoder movement coalesces into fewer, larger updates.
- The TE (tearing-effect) signal can be used later to avoid visible tearing,
  if it is available on the FPC.

### Framebuffer strategies

The STM32H743 has about 1 MB of internal SRAM, split into regions: 128 KB
DTCM, 512 KB AXI SRAM, 288 KB SRAM1 to SRAM3 and 64 KB SRAM4 (see RM0433).
Audio buffers, the synthesis engines, USB and file system buffers also need
memory. The WeAct board has no external SDRAM; its QSPI flash is suitable for
read-only assets, not for a framebuffer.

| Strategy | Internal RAM | Advantages | Drawbacks |
| --- | --- | --- | --- |
| Full RGB565 framebuffer | 307,200 bytes (about 60 % of AXI SRAM) | Simple drawing, easy dirty-rectangle flush | Uses most of the largest DMA-capable region |
| Full RGB565 double buffer | 614,400 bytes | Tear-free swaps | Does not fit in any single region; not suitable |
| 8-bit indexed framebuffer + palette, converted to RGB565 during flush | 153,600 bytes + small line buffer | Half the RAM of RGB565, still a full frame | Limited colours, conversion cost on the CPU |
| Partial render buffers (strip or tile), no full framebuffer | for example 320 x 40 x 2 = 25,600 bytes per buffer, two for ping-pong | Small, fits in SRAM1/SRAM2, render one buffer while DMA sends the other | Widgets must be able to redraw any region on request |
| Direct widget rendering into small DMA buffers | a few kilobytes | Lowest RAM use | More complex, overlapping widgets are harder |

The recommended starting point is **partial render buffers with
dirty-rectangle tracking**: two DMA-capable strip buffers in SRAM1 or SRAM2,
with the GUI layer able to redraw any rectangle on request. This keeps AXI
SRAM free for audio and engines, and does not require the full framebuffer to
reside in internal SRAM. The choice should be revisited after measuring the
memory needs of the audio engines and the achievable SPI clock.

Static assets (fonts, icons, background images) can be stored in the
memory-mapped QSPI flash and copied or blended into the render buffers.

### Touch event abstraction

- The FT6336U driver returns raw points (up to two) in the controller's
  native coordinates.
- The input service converts them into events: `touch_down`, `touch_move`,
  `touch_up`, each with logical x, y and a timestamp. Gestures (for example
  swipe) can be added later at this layer.
- Events are queued; the GUI consumes them from the main loop, never from an
  interrupt.
- Debouncing and noise filtering, if needed, live in the input service.

### Orientation and coordinate transformation

- The native scan direction of the LCD and the native axes of the touch panel
  are unverified and may not match each other.
- The LCD orientation is set with the controller's memory-access control
  (rotation and mirroring). The display service exposes the logical
  orientation (portrait 320 x 480 or landscape 480 x 320) to the GUI.
- The input service applies one transformation (swap axes, mirror X, mirror
  Y, scale and offset) so that touch coordinates match the logical display
  coordinates in every orientation.
- Transformation parameters are stored in one place and determined during
  bring-up; a simple calibration screen (touch marked corners) can confirm
  them.

## 13. References and source links

Third-party documents are linked, not copied into this repository.

- [DDS-1 pinout](../pinout.md)
- [DDS-1 wiring schematic](../schematic/README.md)
- [WeAct STM32H7xx board reference](weact-stm32h7xx.md)
- [WeAct STM32H7xx V1.2 schematic (PDF, manufacturer repository)](https://github.com/WeActStudio/MiniSTM32H7xx/blob/master/Hardware/STM32H7xx%20SchDoc%20V12.pdf):
  camera connector I²C pull-ups R16/R17 (4.7 kOhm to 3.3 V) on PB8/PB9.
- [ST7796S datasheet V1.0 (PDF, copy hosted by Espressif)](https://dl.espressif.com/dl/schematics/ST7796S_SPEC_V1.0.pdf)
- [ST7796S datasheet (PDF, copy hosted by LCDwiki)](https://www.lcdwiki.com/res/MSP4021/ST7796S-Sitronix.pdf)
- [FT6336U datasheet V1.1 (PDF, copy hosted by Elecfans)](https://file1.elecfans.com/web2/M00/A3/9C/wKgaomT62w-AGjzBAAa-7olfnu4220.pdf)
- [STM32H743VI product page (STMicroelectronics)](https://www.st.com/en/microcontrollers-microprocessors/stm32h743vi.html):
  datasheet (pin alternate functions, I/O characteristics) and RM0433
  reference manual (memory map, DMA, SPI).
- Seller specification of the selected module: values in section 2. The
  listing link and any seller drawings are to be added once confirmed.
