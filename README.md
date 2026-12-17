# Arm_BuildTool

Makefile-based GCC build environment for bare-metal ARM Cortex-M projects, driven
from `build.bat` on Windows. It produces ELF/HEX/BIN images for:

- **NXP S32K344** (Cortex-M7, default): IVT boot header, ECC RAM init, PLL at 160 MHz
- **ST STM32F407** (Cortex-M4F)

Everything is in [`arm_build_env/`](arm_build_env/). Start with its
[README](arm_build_env/README.md).

```bat
cd arm_build_env
build.bat all debug
```
