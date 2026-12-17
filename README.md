# Arm_BuildTool

Makefile-based GCC build environment for bare-metal ARM Cortex-M projects, driven
from `build.bat` on Windows. It produces ELF/HEX/BIN images for:

- **NXP S32K344** (Cortex-M7, default): IVT boot header, ECC RAM init, PLL at 160 MHz
- **ST STM32F407** (Cortex-M4F)

Everything is in [`arm_build_env/`](arm_build_env/). Start with its
[README](arm_build_env/README.md).

## Tools to install

| Tool | Install command | Default path used by `build.bat` |
|------|-----------------|----------------------------------|
| Arm GNU Toolchain 14.2.Rel1 | `winget install --id Arm.GnuArmEmbeddedToolchain --version 14.2.Rel1 -e` | `C:\Program Files (x86)\Arm GNU Toolchain arm-none-eabi\14.2 rel1\bin` |
| GNU Make 4.4.1 | `winget install --id ezwinports.make -e` | `%LOCALAPPDATA%\Microsoft\WinGet\Links` |

If you install them somewhere else, edit `GCC_ARM_BIN` / `MAKE_BIN` at the top of
`arm_build_env\build.bat`. Full details, manual downloads and checks are in
[Prerequisites](arm_build_env/README.md#prerequisites-tools-to-install).

## Build

```bat
cd arm_build_env
build.bat all debug
```
