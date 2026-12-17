#==============================================================================
#  settings.mk  -  HOW to build
#------------------------------------------------------------------------------
#  Toolchain, target CPU, compiler/linker flags, build configurations and
#  output locations. Change this file when you change controller family,
#  toolchain version or global compiler policy.
#  Project content (sources, includes, defines) lives in input.mk.
#==============================================================================

#------------------------------------------------------------------------------
# 1. Host shell detection
#    build.bat passes HOST_SHELL=cmd. When make is run from Git-Bash/MSYS/Linux
#    the default is posix. Recipes use the MKDIR / RMDIR macros below so the
#    same Makefile works in both shells.
#------------------------------------------------------------------------------
ifeq ($(OS),Windows_NT)
  HOST_SHELL ?= cmd
else
  HOST_SHELL ?= posix
endif

ifeq ($(HOST_SHELL),cmd)
  SHELL  := cmd.exe
  winpath = $(subst /,\,$(1))
  MKDIR   = if not exist "$(call winpath,$(1))" mkdir "$(call winpath,$(1))" 2>nul || ver >nul
  RMDIR   = if exist "$(call winpath,$(1))" rmdir /s /q "$(call winpath,$(1))"
  NULLDEV = nul
else
  winpath = $(1)
  MKDIR   = mkdir -p "$(1)"
  RMDIR   = rm -rf "$(1)"
  NULLDEV = /dev/null
endif

#------------------------------------------------------------------------------
# 2. Toolchain (GNU Arm Embedded - arm-none-eabi)
#    Put the toolchain "bin" folder on PATH (build.bat does this), or set
#    TOOLCHAIN_DIR to an absolute path WITHOUT spaces.
#------------------------------------------------------------------------------
CROSS_COMPILE ?= arm-none-eabi-
TOOLCHAIN_DIR ?=
TC := $(if $(TOOLCHAIN_DIR),$(TOOLCHAIN_DIR)/,)$(CROSS_COMPILE)

CC      := $(TC)gcc
AS      := $(TC)gcc -x assembler-with-cpp
LD      := $(TC)gcc
OBJCOPY := $(TC)objcopy
OBJDUMP := $(TC)objdump
SIZE    := $(TC)size
NM      := $(TC)nm

#------------------------------------------------------------------------------
# 3. Target CPU
#    MCU_CPU / MCU_FPU / MCU_FLOAT_ABI are set by make/device/<DEVICE>.mk
#    (DEVICE is chosen in input.mk). Reference values:
#    Cortex-M0/M0+ : MCU_CPU=cortex-m0plus  MCU_FPU=            MCU_FLOAT_ABI=soft
#    Cortex-M3     : MCU_CPU=cortex-m3      MCU_FPU=            MCU_FLOAT_ABI=soft
#    Cortex-M4F    : MCU_CPU=cortex-m4      MCU_FPU=fpv4-sp-d16 MCU_FLOAT_ABI=hard
#    Cortex-M7 SP  : MCU_CPU=cortex-m7      MCU_FPU=fpv5-sp-d16 MCU_FLOAT_ABI=hard
#    Cortex-M7 DP  : MCU_CPU=cortex-m7      MCU_FPU=fpv5-d16    MCU_FLOAT_ABI=hard
#
#    NOTE: flag variables below use "=" (expanded late) because the device
#    file is included after this one.
#------------------------------------------------------------------------------
MCU_FLAGS = -mcpu=$(MCU_CPU) -mthumb \
            $(if $(MCU_FPU),-mfpu=$(MCU_FPU),) \
            -mfloat-abi=$(MCU_FLOAT_ABI)

#------------------------------------------------------------------------------
# 4. Build configuration  (debug | release)  -  selected by build.bat
#------------------------------------------------------------------------------
BUILD_CFG ?= debug

ifeq ($(BUILD_CFG),debug)
  OPT_FLAGS := -Og -g3 -gdwarf-4
  CFG_DEFS  := DEBUG=1
else ifeq ($(BUILD_CFG),release)
  OPT_FLAGS := -Os -g
  CFG_DEFS  := NDEBUG=1
else
  $(error BUILD_CFG must be 'debug' or 'release' (got '$(BUILD_CFG)'))
endif

#------------------------------------------------------------------------------
# 5. Compiler / assembler / linker flag policy
#------------------------------------------------------------------------------
C_STD := gnu11

WARN_FLAGS := -Wall -Wextra -Wshadow -Wdouble-promotion -Wundef \
              -Wstrict-prototypes -Wmissing-prototypes -Wno-unused-parameter

# -ffunction/data-sections + --gc-sections = unused code is dropped from ELF
# -MMD -MP = auto-generate header dependency files (*.d)
BASE_CFLAGS = $(MCU_FLAGS) -std=$(C_STD) $(OPT_FLAGS) $(WARN_FLAGS) \
               -ffunction-sections -fdata-sections -fno-common \
               -fstack-usage -MMD -MP

BASE_ASFLAGS = $(MCU_FLAGS) $(OPT_FLAGS) -MMD -MP

# nano.specs  = newlib-nano (small C library)
# nosys.specs = stub syscalls (no OS / semihosting)
BASE_LDFLAGS = $(MCU_FLAGS) \
                -specs=nano.specs -specs=nosys.specs \
                -Wl,--gc-sections \
                -Wl,--print-memory-usage \
                -Wl,--no-warn-rwx-segments \
                -Wl,--cref

# Treat warnings as errors? (make WERROR=1)
WERROR ?= 0
ifeq ($(WERROR),1)
  BASE_CFLAGS += -Werror
endif

#------------------------------------------------------------------------------
# 6. Output layout:  output/<device>/<cfg>/{obj, <project>.elf/.hex/.bin/.map/.lst}
#------------------------------------------------------------------------------
OUT_ROOT := output
OUT_DIR   = $(OUT_ROOT)/$(DEVICE)/$(BUILD_CFG)
OBJ_DIR   = $(OUT_DIR)/obj

# Show full command lines with: build.bat all debug V=1
V ?= 0
ifeq ($(V),1)
  Q :=
else
  Q := @
endif
