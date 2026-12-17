#==============================================================================
#  device/stm32f407.mk  -  ST STM32F407VG (Cortex-M4F)
#  Selected from input.mk with  DEVICE := stm32f407
#==============================================================================

# --- Core ---------------------------------------------------------------------
MCU_CPU       := cortex-m4
MCU_FPU       := fpv4-sp-d16
MCU_FLOAT_ABI := hard

# --- Device sources / headers -------------------------------------------------
DEVICE_SRC_DIRS := source/device/stm32f407
DEVICE_INC_DIRS := source/device/stm32f407
DEVICE_DEFINES  := STM32F407xx HSI_VALUE=16000000U

# --- Linker script ------------------------------------------------------------
DEVICE_LINKER_SCRIPT := linker/stm32f407vg_flash.ld
DEVICE_MEM_DEFS      :=
