# Licensing plan: open and closed firmware

DDS-1 will have two firmware builds. Their licenses must never mix.

| Build | Purpose | License | May use GPL code |
| --- | --- | --- | --- |
| **Open firmware** (FM-1 compatible) | Runs FM-1 applications and ports of open community firmware | GPLv3 as a whole, because it links GPLv3 code | Yes |
| **Closed firmware** (commercial) | Product firmware that can be sold without releasing source | Proprietary, built from DDS-1 MIT code and MIT/Apache/BSD third-party code only | **No** |

## The rule

No GPL code goes into the closed firmware path, and nothing in that path may
include, link, copy or be derived from GPL code. This covers in particular:

- `third_party/fm1_open` (M-VAVE FM-1 open firmware: app, `web/` engines, SDK headers)
- Felucca and XoX (GPLv3)
- Emerald-YM GPL code
- Dexed (GPLv3; only the original Google msfa is Apache-2.0)

Code under MIT, Apache-2.0 or BSD may be used in the closed path if its
license notices are kept. Lunar Modulator (MIT) and the Felucca-Engines
submodule (MIT) are allowed after checking each file's header.

The closed firmware gets its own FM engine: written from scratch or based on
the original [msfa](https://github.com/google/music-synthesizer-for-android)
(Apache-2.0), not on the msfa port inside `fm1_open`, whose headers include
GPL files.

## Where GPL code is today

Status on 20 December 2026. "Replace" means: write it again or take it from an
MIT/Apache source before a commercial release.

| Path | License | Used by | Before a commercial release |
| --- | --- | --- | --- |
| `third_party/fm1_open/` (whole submodule) | mixed, application GPL-3.0 with FM1 SDK linking exception | open firmware, benchmark | keep out of the closed build |
| `fm1_open/sdk/include/fm1*.h` (FM-1 API) | GPL-3.0 with linking exception | `board/dds1` | closed firmware uses its own API, not `fm1.h` |
| `fm1_open/web/synth/dx7synth.c`, `dx7math.c`, `fixed.c`, `adsr.c` | GPL-3.0 with linking exception | benchmark | replace: new FM engine |
| `fm1_open/web/synth/dx7core.c`, `dx7note.c`, `dx7env.c`, `dx7lfo.c`, `dx7pitchenv.c` | Apache-2.0 (msfa, modified by M-VAVE), but they include GPL headers | benchmark | replace with upstream msfa (Apache-2.0) |
| `fm1_open/app/fm_factory.c`, `fm_library.c` | GPL-3.0 with linking exception | benchmark (factory patches) | replace: own patch loader |
| `fm1_open/app/fm_factory.inc` (factory DX7 bank) | Apache-2.0 | benchmark | own sound bank preferred |
| `board/dds1/` | MIT (DDS-1 code), but implements and includes the GPL FM-1 API | open firmware | open firmware only |
| `host/bench/` | MIT (DDS-1 code), links GPL engine files | PC tool, not shipped | fine as a tool; not part of either firmware |

DDS-1's own files in `docs/`, `firmware/` and the README contain no GPL code.

## Checklist before a commercial release

- [ ] Closed firmware tree builds with no include path into `third_party/fm1_open` or any other GPL project.
- [ ] Own hardware API (not `fm1.h`) for the closed firmware.
- [ ] FM engine written from scratch or based on upstream msfa (Apache-2.0), with its NOTICE kept.
- [ ] Own patch format and sound bank.
- [ ] Every third-party file in the closed build has an MIT, Apache-2.0 or BSD header, listed in a `THIRD_PARTY.md`.
