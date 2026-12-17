#==============================================================================
#  input.mk  -  WHAT to build
#------------------------------------------------------------------------------
#  Everything project-specific: target device, name, source files, include
#  paths, defines and libraries. All paths are RELATIVE to the project root
#  (the folder holding build.bat / Makefile). Use forward slashes.
#==============================================================================

#------------------------------------------------------------------------------
# Target device  ->  loads make/device/<DEVICE>.mk
#   s32k344   : NXP S32K344  (Cortex-M7)      <- default
#   stm32f407 : ST STM32F407 (Cortex-M4F)
# Override per build:  build.bat all debug DEVICE=stm32f407
#------------------------------------------------------------------------------
DEVICE ?= s32k344

#------------------------------------------------------------------------------
# Project name  ->  output/<DEVICE>/<cfg>/<PROJECT_NAME>.elf
#------------------------------------------------------------------------------
PROJECT_NAME := blinky

#------------------------------------------------------------------------------
# Application source directories: every *.c, *.s and *.S file inside is
# compiled (not recursive - list sub-folders explicitly).
# The device folder (DEVICE_SRC_DIRS) is added automatically.
#------------------------------------------------------------------------------
SRC_DIRS := \
    source/common \
    source/app

# Individual extra files outside SRC_DIRS
SRC_FILES :=

# Files to leave out (exact relative path)
SRC_EXCLUDE :=

#------------------------------------------------------------------------------
# Include paths  (-I)   - device include dirs are added automatically
#------------------------------------------------------------------------------
INC_DIRS := \
    source/common \
    source/app

#------------------------------------------------------------------------------
# Preprocessor defines  (-D)  -  write NAME or NAME=VALUE
# Device defines (DEVICE_DEFINES) are added automatically.
#------------------------------------------------------------------------------
DEFINES := \
    LED_BLINK_MS=500U

# S32K3X4EVB-T172 user RGB LED: PTA29 red, PTA30 green, PTA31 blue (active high)
ifeq ($(DEVICE),s32k344)
  DEFINES += LED_PIN=30U
endif

#------------------------------------------------------------------------------
# Libraries
#------------------------------------------------------------------------------
LIB_DIRS :=
LIBS     := -lc -lm -lnosys

#------------------------------------------------------------------------------
# Optional per-project extra flags (added after settings.mk flags)
#------------------------------------------------------------------------------
USER_CFLAGS  :=
USER_ASFLAGS :=
USER_LDFLAGS :=
