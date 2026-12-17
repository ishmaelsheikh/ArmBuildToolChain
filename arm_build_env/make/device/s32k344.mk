#==============================================================================
#  device/s32k344.mk  -  NXP S32K344 (Cortex-M7, lock-step, FPv5 single prec.)
#------------------------------------------------------------------------------
#  Selected from input.mk with  DEVICE := s32k344
#  Other S32K3 family members (S32K342, S32K341, S32K314, S32K324 ...) use the
#  same core settings: copy this file, rename it, and adjust the memory sizes
#  below to the reference-manual values for that part.
#==============================================================================

# --- Core ---------------------------------------------------------------------
MCU_CPU       := cortex-m7
MCU_FPU       := fpv5-sp-d16
MCU_FLOAT_ABI := hard

# --- Device sources / headers -------------------------------------------------
DEVICE_SRC_DIRS := source/device/s32k344
DEVICE_INC_DIRS := source/device/s32k344
DEVICE_DEFINES  := S32K344 CPU_S32K344 FIRC_VALUE=48000000U FXOSC_VALUE=16000000U

# --- Core clock ---------------------------------------------------------------
#   pll160 : 16 MHz crystal -> PLL -> CORE_CLK 160 MHz (default)
#   firc48 : internal 48 MHz FIRC, PLL left off
#   Override per build:  build.bat all debug S32K3_CLOCK=firc48
S32K3_CLOCK ?= pll160

ifeq ($(S32K3_CLOCK),pll160)
  DEVICE_DEFINES += S32K3_CLOCK_PLL_160MHZ
else ifeq ($(S32K3_CLOCK),firc48)
  DEVICE_DEFINES += S32K3_CLOCK_FIRC_48MHZ
else
  $(error S32K3_CLOCK must be pll160 or firc48 (got '$(S32K3_CLOCK)'))
endif

# --- Linker script + memory sizes (passed to ld with --defsym) ----------------
#  Program flash usable by the application (4 MB minus SBAF/HSE reserved area)
#  DTCM: .data/.bss/heap/stack     SRAM: buffers placed in section ".sram"
DEVICE_LINKER_SCRIPT := linker/s32k3xx_flash.ld

DEVICE_MEM_DEFS := \
    __PFLASH_SIZE=0x003D4000 \
    __DTCM_SIZE=0x00020000 \
    __SRAM_SIZE=0x00040000
