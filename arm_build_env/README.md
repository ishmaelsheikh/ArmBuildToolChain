# ARM GCC Makefile Build Environment

Builds a bare-metal C project into an **ELF** (plus HEX, BIN, MAP and LST files) for ARM
Cortex-M controllers using the GNU Arm toolchain (`arm-none-eabi-gcc`) and GNU make,
driven from `build.bat`.

Supported devices (selected with `DEVICE`):

| DEVICE      | Controller          | Core                   | Board used by the sample            |
|-------------|---------------------|------------------------|-------------------------------------|
| `s32k344`   | NXP S32K344 (default) | Cortex-M7, FPv5-SP   | S32K3X4EVB-T172, green LED PTA30    |
| `stm32f407` | ST STM32F407VG      | Cortex-M4F, FPv4-SP    | STM32F407 Discovery, LED PD12       |

## Layout

```
arm_build_env/
├── build.bat                     # entry point: sets PATH, checks tools, calls make
├── Makefile                      # generic rules: compile, link, hex/bin/lst, clean
├── make/
│   ├── settings.mk               # HOW: toolchain, flags, debug/release, output dirs
│   ├── input.mk                  # WHAT: DEVICE, project name, sources, includes, defines
│   └── device/
│       ├── s32k344.mk            # core/FPU, device sources, linker script, memory sizes
│       └── stm32f407.mk
├── linker/
│   ├── s32k3xx_flash.ld          # IVT + vector table + PFLASH/DTCM/SRAM layout
│   └── stm32f407vg_flash.ld
├── source/
│   ├── app/                      # main.c - device independent
│   ├── common/                   # systick, syscalls, board.h, system.h interfaces
│   └── device/
│       ├── s32k344/              # startup (IVT, ECC init), system (SWT/FPU), clock (PLL 160 MHz), board (SIUL2)
│       └── stm32f407/            # startup, system, board (GPIO)
└── output/<device>/<debug|release>/
    ├── obj/...                   # .o, .d (deps), .su (stack usage)
    └── blinky.elf .hex .bin .map .lst
```

## Flow

```
build.bat ──► sets PATH, validates args, finds make
    └─► make -jN <target> BUILD_CFG=<cfg> HOST_SHELL=cmd [DEVICE=...]
          Makefile
            ├── include make/settings.mk            (toolchain, flag policy)
            ├── include make/input.mk               (DEVICE, sources, defines)
            └── include make/device/$(DEVICE).mk    (CPU/FPU, device files, memory)
          *.c ──gcc──► obj/*.o ──ld (+.ld, --defsym sizes)──► .elf ──objcopy──► .hex/.bin
                                                                  └─objdump──► .lst
```

## Prerequisites: tools to install

Building needs **two tools**: the Arm GNU Toolchain and GNU Make. Git is only needed
to clone the repository. Everything was tested on Windows 11 with the versions below.

| # | Tool | Version tested | Needed for | winget package ID |
|---|------|----------------|------------|-------------------|
| 1 | **Arm GNU Toolchain** (arm-none-eabi) | 14.2.Rel1 (gcc 14.2.1) | compiler, linker, objcopy, objdump, size | `Arm.GnuArmEmbeddedToolchain` |
| 2 | **GNU Make** for Windows (ezwinports) | 4.4.1 | runs the Makefile | `ezwinports.make` |
| 3 | Git for Windows *(optional)* | 2.41 | cloning / version control | `Git.Git` |

`build.bat` adds the toolchain and make folders to `PATH` itself, so you don't have to
edit the system `PATH`.

### 1. Install

Run in PowerShell or cmd (no administrator prompt is needed for make; the toolchain
installer may ask for elevation):

```powershell
winget install --id Arm.GnuArmEmbeddedToolchain --version 14.2.Rel1 -e
winget install --id ezwinports.make -e
```

Without winget, download them manually instead:
- Arm GNU Toolchain: https://developer.arm.com/downloads/-/arm-gnu-toolchain-downloads.
  Pick the **Windows (mingw-w64-i686) hosted, AArch32 bare-metal target
  (arm-none-eabi)** `.exe` installer.
- GNU Make: https://sourceforge.net/projects/ezwinports/files/. Get
  `make-4.4.1-without-guile-w32-bin.zip` and unzip it to a folder **without spaces**,
  e.g. `C:\Tools\make`.

### 2. Where they are installed

| Tool | Default install folder (what `build.bat` expects) |
|------|---------------------------------------------------|
| Arm GNU Toolchain | `C:\Program Files (x86)\Arm GNU Toolchain arm-none-eabi\14.2 rel1\bin` (contains `arm-none-eabi-gcc.exe`) |
| GNU Make (winget) | `%LOCALAPPDATA%\Microsoft\WinGet\Links\make.exe`, a link to the real file in `%LOCALAPPDATA%\Microsoft\WinGet\Packages\ezwinports.make_Microsoft.Winget.Source_8wekyb3d8bbwe\bin\make.exe` |

`%LOCALAPPDATA%` is usually `C:\Users\<your user>\AppData\Local`.

### 3. Point build.bat at them (only if your paths differ)

The two paths are set at the top of [`build.bat`](build.bat):

```bat
set "GCC_ARM_BIN=C:\Program Files (x86)\Arm GNU Toolchain arm-none-eabi\14.2 rel1\bin"
set "MAKE_BIN=%LOCALAPPDATA%\Microsoft\WinGet\Links"
```

Change them if you installed a different toolchain version (the folder name contains
the version, e.g. `13.3 rel1`) or unzipped make somewhere else, e.g.
`set "MAKE_BIN=C:\Tools\make\bin"`. If a tool is already on your `PATH`, you can leave
its line as it is: `build.bat` falls back to `PATH`, and `mingw32-make.exe` is also
accepted instead of `make.exe`.

### 4. Check the installation

Open a **new** terminal so it picks up the updated `PATH`, then run:

```powershell
& "C:\Program Files (x86)\Arm GNU Toolchain arm-none-eabi\14.2 rel1\bin\arm-none-eabi-gcc.exe" --version
& "$env:LOCALAPPDATA\Microsoft\WinGet\Links\make.exe" --version
```

You should see `arm-none-eabi-gcc ... 14.2.1` and `GNU Make 4.4.1`. Then, from
`arm_build_env`, run `build.bat`. Its header shows the GCC and make versions it found.
If a tool is missing, it stops with `[ERROR] arm-none-eabi-gcc not found` or
`[ERROR] GNU make not found` and exit code 3.

### 5. Optional: flashing / debugging tools

Not needed to build. To load the ELF onto a board you need a debug probe and its
software. For example:
- S32K344: PEmicro Multilink, SEGGER J-Link, Lauterbach, or NXP S32 Design Studio
- STM32F407: ST-LINK (on the Discovery board) with STM32CubeProgrammer or OpenOCD

## Usage

```bat
build.bat                               :: all, debug, default device (s32k344)
build.bat all release
build.bat rebuild debug
build.bat all debug DEVICE=stm32f407    :: other device, separate output folder
build.bat clean                         :: clean debug output of the default device
build.bat cleanall                      :: delete whole output\
build.bat info                          :: print resolved device/sources/flags
build.bat all debug V=1                 :: show full gcc command lines
build.bat all release WERROR=1          :: warnings become errors
```

The script returns make's exit code, so it can be used in CI (`if errorlevel 1 ...`).

## S32K344 specifics

The S32K3 does not start like a plain Cortex-M. The startup files cover three points:

1. **Image Vector Table (IVT)** at `0x00400000` (`.boot_header`). The boot ROM (SBAF)
   checks the marker `0x5AA55AA5`, starts core CM7_0, and takes the vector table address
   from IVT offset `0x0C`. The vector table sits at `0x00401000`.
2. **ECC RAM.** DTCM and SRAM must be written with full 64-bit stores before they are
   read or partially written. `Reset_Handler` is a `naked` function that clears both
   regions in assembly *before* the stack is used, then calls `Startup_C()`.
3. **Watchdog SWT_0** can be running out of reset. `SystemInit()` unlocks and disables
   it. Define `KEEP_SWT0_ENABLED` to keep it on, then service it yourself.

Memory use: `.data`, `.bss`, heap and stack are in **DTCM** (128 KB, zero wait state, never
cached). Put large buffers in system SRAM with `__attribute__((section(".sram")))`.
Those buffers are zero-filled by the ECC init.

### Core clock (S32K3_CLOCK)

| `S32K3_CLOCK`      | CORE_CLK | Source                                   |
|--------------------|----------|------------------------------------------|
| `pll160` (default) | 160 MHz  | 16 MHz crystal (FXOSC) → PLL → PHI0      |
| `firc48`           | 48 MHz   | internal FIRC, PLL left off              |

```bat
build.bat all debug                      :: 160 MHz
build.bat all debug S32K3_CLOCK=firc48   :: 48 MHz
```

`Clock_InitPll160MHz()` (`source/device/s32k344/clock_s32k344.c`) is called from
`SystemInit()` and does the following:

1. Enables the FXOSC and PLL module clocks in MC_ME.
2. Starts the crystal and waits for it to stabilise.
3. Programs the PLL: 16 MHz ÷ 4 × 240 = 960 MHz VCO, ÷ 2 ÷ 3 = 160 MHz, then waits for lock.
4. Sets the bus dividers while still on FIRC.
5. Switches MUX_0 to PLL_PHI0.

| Clock         | Divider | Frequency |
|---------------|---------|-----------|
| CORE_CLK      | /1      | 160 MHz   |
| AIPS_PLAT_CLK | /2      | 80 MHz    |
| AIPS_SLOW_CLK | /4      | 40 MHz    |
| HSE_CLK       | /2      | 80 MHz    |
| DCM_CLK       | /4      | 40 MHz    |
| LBIST_CLK     | /4      | 40 MHz    |
| QSPI_MEM_CLK  | /1      | 160 MHz   |

Every wait has a timeout. If any step fails, the core stays on FIRC.
`SystemCoreClockUpdate()` reads the actual frequency back from MC_CGM and the PLL,
so SysTick timing is correct either way.

The register map and PLL settings follow the Apache NuttX S32K344EVB port, which runs
this board at 160 MHz. The bus dividers follow the S32K3xx datasheet's 160 MHz
operating point (HSE_CLK 80 MHz).

**Flash wait states are not changed.** The datasheet requires RWSC = 4 for
133–167 MHz. Like NuttX, this code relies on the reset value. If your setup shows
flash read errors at 160 MHz, program RWSC from RAM before the MUX_0 switch.
**Check this against the S32K3xx reference manual.**

No cache or MPU setup is done. Add those in `system_s32k344.c` when the application
needs them.

### Other S32K3 family members

Copy `make/device/s32k344.mk` to e.g. `s32k342.mk`. Then set `__PFLASH_SIZE`,
`__DTCM_SIZE` and `__SRAM_SIZE` from that part's reference manual and adjust
`S32K344_IRQ_COUNT` if needed. Build it with `DEVICE=s32k342`. The linker script
`s32k3xx_flash.ld` is shared.

### Flashing / debugging

Load `blinky.elf` with a debugger that supports S32K3 (e.g. Lauterbach, PEmicro
Multilink, SEGGER J-Link, or the S32 Design Studio debugger). The ELF already contains
the IVT, so no separate boot header is needed.

## Adding a new device

1. `make/device/<name>.mk`: `MCU_CPU`, `MCU_FPU`, `MCU_FLOAT_ABI`, `DEVICE_SRC_DIRS`,
   `DEVICE_INC_DIRS`, `DEVICE_DEFINES`, `DEVICE_LINKER_SCRIPT`, `DEVICE_MEM_DEFS`.
2. `source/device/<name>/`: startup (vector table, `Reset_Handler`),
   `SystemInit`/`SystemCoreClockUpdate` (see `common/system.h`), and
   `Board_Init`/`Board_LedToggle` (see `common/board.h`).
3. A linker script in `linker/`.

## Notes

- Keep the project path free of special characters. Spaces are fine, because make only sees relative paths.
- Editing any `.mk` file or the `Makefile` triggers a full rebuild, because objects depend on them.
- Changing flags on the command line (`S32K3_CLOCK=...`, `WERROR=1`, ...) also rebuilds
  what they affect. The effective flags are kept in `output/<device>/<cfg>/build_flags.txt`.
- Header changes rebuild only the affected files (`-MMD -MP` dependency files).
- To use the vendor's assembly startup instead (e.g. NXP RTD `startup_cm7.s`), put it in a
  `SRC_DIRS` folder and list the C startup in `SRC_EXCLUDE`, so each vector table is defined only once.
