#==============================================================================
#  Makefile  -  build RULES (generic, normally not edited)
#------------------------------------------------------------------------------
#  make/settings.mk          : toolchain, flags, build configuration
#  make/input.mk             : device choice, project name, sources, defines
#  make/device/<DEVICE>.mk   : CPU/FPU, device sources, linker script, memory
#
#  Targets : all | elf | hex | bin | lst | size | clean | cleanall | rebuild
#            info | help
#  Vars    : BUILD_CFG=debug|release  DEVICE=<name>  V=1  WERROR=1
#  Normally invoked through build.bat.
#==============================================================================

MAKE_DIR := make
comma    := ,
include $(MAKE_DIR)/settings.mk
include $(MAKE_DIR)/input.mk

DEVICE_MK := $(MAKE_DIR)/device/$(DEVICE).mk
ifeq ($(wildcard $(DEVICE_MK)),)
  $(error Unknown DEVICE '$(DEVICE)': no file $(DEVICE_MK). Available: $(basename $(notdir $(wildcard $(MAKE_DIR)/device/*.mk))))
endif
include $(DEVICE_MK)

BUILD_MAKEFILES := Makefile $(MAKE_DIR)/settings.mk $(MAKE_DIR)/input.mk $(DEVICE_MK)

# Merge device-level settings into the project lists
SRC_DIRS      += $(DEVICE_SRC_DIRS)
INC_DIRS      += $(DEVICE_INC_DIRS)
DEFINES       := $(DEVICE_DEFINES) $(DEFINES)
LINKER_SCRIPT ?= $(DEVICE_LINKER_SCRIPT)

#------------------------------------------------------------------------------
# Collect sources
#------------------------------------------------------------------------------
ALL_SRCS := $(foreach d,$(SRC_DIRS),$(wildcard $(d)/*.c $(d)/*.s $(d)/*.S)) \
            $(SRC_FILES)
ALL_SRCS := $(filter-out $(SRC_EXCLUDE),$(sort $(ALL_SRCS)))

C_SRCS   := $(filter %.c,$(ALL_SRCS))
ASM_SRCS := $(filter %.s %.S,$(ALL_SRCS))

ifeq ($(strip $(C_SRCS)$(ASM_SRCS)),)
  $(error No source files found - check SRC_DIRS / SRC_FILES in input.mk)
endif
ifeq ($(wildcard $(LINKER_SCRIPT)),)
  $(error Linker script '$(LINKER_SCRIPT)' not found - check make/device/$(DEVICE).mk)
endif

# Object tree mirrors the source tree: source/app/main.c -> obj/source/app/main.o
OBJS := $(addprefix $(OBJ_DIR)/,$(addsuffix .o,$(basename $(C_SRCS) $(ASM_SRCS))))
DEPS := $(OBJS:.o=.d)

#------------------------------------------------------------------------------
# Final flags
#------------------------------------------------------------------------------
CPPFLAGS := $(addprefix -I,$(INC_DIRS)) $(addprefix -D,$(DEFINES) $(CFG_DEFS))
CFLAGS   := $(BASE_CFLAGS) $(USER_CFLAGS)
ASFLAGS  := $(BASE_ASFLAGS) $(USER_ASFLAGS)
LDFLAGS  := $(BASE_LDFLAGS) -T$(LINKER_SCRIPT) \
            -Wl,-Map=$(OUT_DIR)/$(PROJECT_NAME).map \
            $(addprefix -Wl$(comma)--defsym$(comma),$(DEVICE_MEM_DEFS)) \
            $(addprefix -L,$(LIB_DIRS)) $(USER_LDFLAGS)

#------------------------------------------------------------------------------
# Flags stamp: the effective tool flags are stored in output/.../build_flags.txt
# and the file is rewritten only when they change. Objects and the ELF depend
# on it, so command-line overrides (S32K3_CLOCK=..., WERROR=1, ...) rebuild
# what they affect instead of silently reusing stale objects.
#------------------------------------------------------------------------------
FLAGS_STAMP := $(OUT_DIR)/build_flags.txt
FLAGS_NOW   := $(CC) $(CFLAGS) $(CPPFLAGS) | $(AS) $(ASFLAGS) | $(LD) $(LDFLAGS) $(LIBS)

ifeq ($(filter clean cleanall info help,$(MAKECMDGOALS)),)
  ifneq ($(file < $(FLAGS_STAMP)),$(FLAGS_NOW))
    $(shell $(call MKDIR,$(OUT_DIR)))
    $(file > $(FLAGS_STAMP),$(FLAGS_NOW))
  endif
endif

#------------------------------------------------------------------------------
# Output files
#------------------------------------------------------------------------------
ELF := $(OUT_DIR)/$(PROJECT_NAME).elf
HEX := $(OUT_DIR)/$(PROJECT_NAME).hex
BIN := $(OUT_DIR)/$(PROJECT_NAME).bin
LST := $(OUT_DIR)/$(PROJECT_NAME).lst

#==============================================================================
# Targets
#==============================================================================
.PHONY: all elf hex bin lst size clean cleanall rebuild info help

all: elf hex bin lst size

elf: $(ELF)
hex: $(HEX)
bin: $(BIN)
lst: $(LST)

# --- Link ---------------------------------------------------------------------
$(ELF): $(OBJS) $(LINKER_SCRIPT) $(BUILD_MAKEFILES) $(FLAGS_STAMP)
	@echo   LD      $@
	$(Q)$(call MKDIR,$(@D))
	$(Q)$(LD) $(LDFLAGS) $(OBJS) -Wl,--start-group $(LIBS) -Wl,--end-group -o $@

# --- Compile C ----------------------------------------------------------------
# Objects depend on the makefiles and the flags stamp: any flag change rebuilds.
$(OBJ_DIR)/%.o: %.c $(BUILD_MAKEFILES) $(FLAGS_STAMP)
	@echo   CC      $<
	$(Q)$(call MKDIR,$(@D))
	$(Q)$(CC) $(CFLAGS) $(CPPFLAGS) -c $< -o $@

# --- Assemble -----------------------------------------------------------------
$(OBJ_DIR)/%.o: %.s $(BUILD_MAKEFILES) $(FLAGS_STAMP)
	@echo   AS      $<
	$(Q)$(call MKDIR,$(@D))
	$(Q)$(AS) $(ASFLAGS) $(CPPFLAGS) -c $< -o $@

$(OBJ_DIR)/%.o: %.S $(BUILD_MAKEFILES) $(FLAGS_STAMP)
	@echo   AS      $<
	$(Q)$(call MKDIR,$(@D))
	$(Q)$(AS) $(ASFLAGS) $(CPPFLAGS) -c $< -o $@

# --- Post-link artifacts ------------------------------------------------------
$(HEX): $(ELF)
	@echo   HEX     $@
	$(Q)$(OBJCOPY) -O ihex $< $@

$(BIN): $(ELF)
	@echo   BIN     $@
	$(Q)$(OBJCOPY) -O binary $< $@

$(LST): $(ELF)
	@echo   LST     $@
	$(Q)$(OBJDUMP) -h -S $< > $(call winpath,$@)

size: $(ELF)
	@echo   ---------------- memory usage: $(BUILD_CFG) ----------------
	$(Q)$(SIZE) --format=berkeley $<

# --- Housekeeping -------------------------------------------------------------
clean:
	@echo   CLEAN   $(OUT_DIR)
	$(Q)$(call RMDIR,$(OUT_DIR))

cleanall:
	@echo   CLEAN   $(OUT_ROOT)
	$(Q)$(call RMDIR,$(OUT_ROOT))

# Sequential on purpose: "rebuild: clean all" would race under -j
rebuild:
	$(Q)$(MAKE) --no-print-directory clean
	$(Q)$(MAKE) --no-print-directory all

info:
	@echo PROJECT     : $(PROJECT_NAME)
	@echo DEVICE      : $(DEVICE)
	@echo BUILD_CFG   : $(BUILD_CFG)
	@echo HOST_SHELL  : $(HOST_SHELL)
	@echo CC          : $(CC)
	@echo CPU FLAGS   : $(MCU_FLAGS)
	@echo LINKER      : $(LINKER_SCRIPT)
	@echo OUTPUT      : $(OUT_DIR)
	@echo C SOURCES   : $(C_SRCS)
	@echo ASM SOURCES : $(ASM_SRCS)
	@echo INCLUDES    : $(INC_DIRS)
	@echo DEFINES     : $(DEFINES) $(CFG_DEFS)
	@echo MEMORY      : $(DEVICE_MEM_DEFS)
	@echo CLOCK       : $(S32K3_CLOCK)

help:
	@echo Targets: all elf hex bin lst size clean cleanall rebuild info help
	@echo Vars   : BUILD_CFG=debug/release  DEVICE=name  V=1  WERROR=1

# Header dependency tracking (generated by -MMD -MP)
-include $(DEPS)
