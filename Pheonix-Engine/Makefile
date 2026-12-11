# =========================
# Pheonix Engine Makefile
# =========================

.DEFAULT_GOAL := all

# -------- Project --------
PROJECT_EXTENSION ?=
PROJECT := pheonix-engine$(PROJECT_EXTENSION)

PSTDLIB_DIR := ../PheonixCore/pheonix_stdlib
PSTDLIB_BIN_DIR := $(PSTDLIB_DIR)/bin

SRC_DIR := src
INC_DIR := inc
BUILD_DIR := build
BIN_DIR := bin

# === Colors ===
GREEN := \033[0;32m
YELLOW := \033[1;33m
RED := \033[0;31m
CYAN := \033[0;36m
RESET := \033[0m

# === Toolchain ===
CC := gcc
AR := ar

# === Host Detection ===
OS := $(shell uname -s | tr '[:upper:]' '[:lower:]')
ARCH := $(shell uname -m)

LIB_SUBDIR := libs
LIB_DIR := $(BIN_DIR)/$(OS)/$(ARCH)/$(LIB_SUBDIR)

# Normalize arch names a bit
ifeq ($(ARCH),x86_64)
    ARCH := x86_64
endif
ifeq ($(ARCH),i686)
    ARCH := x86
endif

GLOBAL_MACROS := 
POSIX := 0

ifeq ($(OS),linux)
    POSIX := 1
endif
ifeq ($(OS),darwin)
    POSIX := 1
endif
ifeq ($(OS),freebsd)
    POSIX := 1
endif

ifeq ($(POSIX), 1)
	GLOBAL_MACROS += -D_POSIX_C_SOURCE=200809L
endif

OUT_DIR := $(BIN_DIR)/$(OS)/$(ARCH)
TARGET := $(OUT_DIR)/$(PROJECT)

# === Flags ===
CSTD := -std=c11
WARN := -Wall -Wextra -Wno-pedantic -Wstrict-prototypes
DEFS :=
INCS := -I$(INC_DIR) -I $(PSTDLIB_DIR)/inc

OPT_LEVEL ?= 3
TARGET_CPU ?= generic
EXTRA ?= 
EXTRA_LDFLAGS ?=

CPU_FLAGS :=

ifneq ($(TARGET_CPU),generic)
    CPU_FLAGS += -march=$(TARGET_CPU) -mtune=$(TARGET_CPU)
endif

COMMON_CFLAGS := -fno-builtin -nostdlib $(CSTD) $(WARN) $(INCS) -fno-strict-aliasing $(GLOBAL_MACROS) -O$(OPT_LEVEL) $(CPU_FLAGS) $(EXTRA)
SHARED_CFLAGS := $(COMMON_CFLAGS) -fPIC
CORE_CFLAGS := $(COMMON_CFLAGS) -D__PEBUILD_CORE

ifeq ($(OS),windows)
	SHARED_PREFIX := 
    SHARED_EXT := dll
    SHARED_LDFLAGS := -shared -L$(PSTDLIB_BIN_DIR)/$(OS)/$(ARCH) -lpstdlib $(EXTRA_LDFLAGS)

	IMPORT_LIB_PREFIX := lib
    IMPORT_LIB_EXT := dll.a

	PSTDLIB_FILENAME ?= pstdlib.dll
else
	SHARED_PREFIX := lib
    SHARED_EXT := so
    SHARED_LDFLAGS := -fno-builtin -nostdlib -shared -Wl,-rpath,'$$ORIGIN' -L$(PSTDLIB_BIN_DIR)/$(OS)/$(ARCH) -lpstdlib $(EXTRA_LDFLAGS)

	IMPORT_LIB_PREFIX := lib
    IMPORT_LIB_EXT := so

	PSTDLIB_FILENAME ?= libpstdlib.so
endif

PSTDLIB_LINK_TARGET := $(PSTDLIB_BIN_DIR)/$(OS)/$(ARCH)/$(PSTDLIB_FILENAME)
PSTDLIB_PSRT := $(PSTDLIB_BIN_DIR)/$(OS)/$(ARCH)/psrt.o
CORE_LDFLAGS := -e _start -fno-builtin -nostdlib -L$(OUT_DIR) -L$(LIB_DIR) -Wl,--no-as-needed -lpstdlib -lm -lassimp -lltdl -Wl,-rpath,'$$ORIGIN' -Wl,-rpath,'$$ORIGIN/libs' $(EXTRA_LDFLAGS)

# === Sources ===
FOLDERS := $(shell find $(SRC_DIR) -mindepth 1 -maxdepth 1 -type d)
MODULES := $(filter-out $(SRC_DIR)/core,$(FOLDERS))
MODULE_NAMES := $(notdir $(MODULES))

CORE_SRC := $(shell find $(SRC_DIR)/core -type f -name '*.c')

# === Build Rules ===

# > Module Dependencies <
# CIRDEP_<name> causes builder to understand that the modules have a RUNTIME-SAFE circular dependency and should be built properly in supported operating-systems

MODULE_DEPS_utils := CIRDEP_rendering-sys
MODULE_DEPS_loaders := CIRDEP_rendering-sys
MODULE_DEPS_window-sys := external CIRDEP_pheonix-engine
MODULE_DEPS_editor := rendering-sys CIRDEP_event-sys utils CIRDEP_pheonix-engine
MODULE_DEPS_external :=
MODULE_DEPS_rendering-sys := external decoders CIRDEP_loaders CIRDEP_utils CIRDEP_pheonix-engine window-sys
MODULE_DEPS_event-sys := utils window-sys CIRDEP_editor rendering-sys CIRDEP_pheonix-engine
MODULE_DEPS_decoders :=

MODULE_EXT_DEPS_window-sys := ltdl
MODULE_EXT_DEPS_rendering-sys := ltdl assimp

module_normal_deps = $(filter-out CIRDEP_%,$(MODULE_DEPS_$(1)))
module_circular_deps = $(patsubst CIRDEP_%,%,$(filter CIRDEP_%,$(MODULE_DEPS_$(1))))
module_external_deps = $(MODULE_EXT_DEPS_$(1))
# Strips Special Notations
module_all_deps = $(call module_normal_deps,$(1)) $(call module_circular_deps,$(1))

# > Core Dependencies <
CORE_DEPS := $(MODULE_NAMES)

ifeq ($(OS),windows)
DLLTOOL := dlltool

CIRC_IMPORT_DIR := $(BUILD_DIR)/circular-imports
CORE_IMPORT_LIB := $(CIRC_IMPORT_DIR)/libpheonix-engine.dll.a

$(CORE_IMPORT_LIB): exports/pheonix-engine.def
	@mkdir -p $(dir $@)
	@$(DLLTOOL) -d $< -l $@ -D $(PROJECT)

define CIRCULAR_IMPORT_LIB
$(CIRC_IMPORT_DIR)/$(IMPORT_LIB_PREFIX)$(1).$(IMPORT_LIB_EXT): exports/$(1).def
	@mkdir -p $$(dir $$@)
	@$$(DLLTOOL) -d $$< -l $$@ -D $(SHARED_PREFIX)$(1).$(SHARED_EXT)
endef

CIRCULAR_MODULES := $(filter-out pheonix-engine,$(sort $(foreach m,$(MODULE_NAMES),$(call module_circular_deps,$(m)))))
$(foreach m,$(CIRCULAR_MODULES),$(eval $(call CIRCULAR_IMPORT_LIB,$(m))))
endif

ifeq ($(OS),windows)
define MODULE_BUILD
MODULE_SRC_$(1) := $$(shell find $(SRC_DIR)/$(1) -type f -name '*.c')
MODULE_OBJ_$(1) := $$(patsubst $(SRC_DIR)/$(1)/%.c,$(BUILD_DIR)/$(1)/%.o,$$(MODULE_SRC_$(1)))
MODULE_NORMAL_$(1) := $$(call module_normal_deps,$(1))
MODULE_CIRCULAR_$(1) := $$(call module_circular_deps,$(1))
MODULE_EXTERNAL_$(1) := $$(call module_external_deps,$(1))

$$(LIB_DIR)/$(SHARED_PREFIX)$(1).$(SHARED_EXT): $$(MODULE_OBJ_$(1)) $$(foreach dep,$$(MODULE_NORMAL_$(1)),$$(LIB_DIR)/$(SHARED_PREFIX)$$(dep).$(SHARED_EXT)) $$(foreach dep,$$(MODULE_CIRCULAR_$(1)),$$(CIRC_IMPORT_DIR)/$(IMPORT_LIB_PREFIX)$$(dep).$(IMPORT_LIB_EXT))
	@printf "$(YELLOW) >> :: Linking Module [$(1)]\n$(RESET)"
	@mkdir -p $$(dir $$@)
	@$$(CC) -shared -o $$@ $$(MODULE_OBJ_$(1)) $$(foreach dep,$$(MODULE_NORMAL_$(1)),$$(LIB_DIR)/$(IMPORT_LIB_PREFIX)$$(dep).$(IMPORT_LIB_EXT)) $$(foreach dep,$$(MODULE_CIRCULAR_$(1)),$$(CIRC_IMPORT_DIR)/$(IMPORT_LIB_PREFIX)$$(dep).$(IMPORT_LIB_EXT)) -Wl,--out-implib,$$(LIB_DIR)/$(IMPORT_LIB_PREFIX)$(1).$(IMPORT_LIB_EXT) $$(SHARED_LDFLAGS) $$(foreach dep,$$(MODULE_EXTERNAL_$(1)),-l$$(dep))
	@printf "$(GREEN) >> :: Linked Module [$(1)]\n$(RESET)"

$$(MODULE_OBJ_$(1)): $(BUILD_DIR)/$(1)/%.o: $(SRC_DIR)/$(1)/%.c
	@mkdir -p $$(dir $$@)
	@printf "$(YELLOW) >> :: Compiling [$$<]\n$(RESET)"
	@$$(CC) $$(SHARED_CFLAGS) -D__PEBUILD_$$(shell echo $(1) | tr '[:lower:]-' '[:upper:]_') -c $$< -o $$@
	@printf "$(GREEN) >> :: Compiled [$$<]\n$(RESET)"
endef
else
define MODULE_BUILD
MODULE_SRC_$(1) := $$(shell find $(SRC_DIR)/$(1) -type f -name '*.c')
MODULE_OBJ_$(1) := $$(patsubst $(SRC_DIR)/$(1)/%.c,$(BUILD_DIR)/$(1)/%.o,$$(MODULE_SRC_$(1)))
MODULE_NORMAL_$(1) := $$(call module_normal_deps,$(1))
MODULE_CIRCULAR_$(1) := $$(call module_circular_deps,$(1))
MODULE_EXTERNAL_$(1) := $$(call module_external_deps,$(1))

$$(LIB_DIR)/lib$(1).so: $$(MODULE_OBJ_$(1)) $$(foreach dep,$$(MODULE_NORMAL_$(1)),$$(LIB_DIR)/lib$$(dep).so)
	@printf "$(YELLOW) >> :: Linking Module [$(1)]\n$(RESET)"
	@mkdir -p $$(dir $$@)
	@$$(CC) -shared -o $$@ $$(MODULE_OBJ_$(1)) $$(foreach dep,$$(MODULE_NORMAL_$(1)),$$(LIB_DIR)/lib$$(dep).so) -L$$(LIB_DIR) -Wl,--allow-shlib-undefined $$(SHARED_LDFLAGS) $$(foreach dep,$$(MODULE_EXTERNAL_$(1)),-l$$(dep))
	@printf "$(GREEN) >> :: Linked Module [$(1)]\n$(RESET)"

$$(MODULE_OBJ_$(1)): $(BUILD_DIR)/$(1)/%.o: $(SRC_DIR)/$(1)/%.c
	@mkdir -p $$(dir $$@)
	@printf "$(YELLOW) >> :: Compiling [$$<]\n$(RESET)"
	@$$(CC) $$(SHARED_CFLAGS) -D__PEBUILD_$$(shell echo $(1) | tr '[:lower:]-' '[:upper:]_') -c $$< -o $$@
	@printf "$(GREEN) >> :: Compiled [$$<]\n$(RESET)"
endef
endif

MODULE_LIBS := $(foreach module,$(MODULE_NAMES),$(LIB_DIR)/$(SHARED_PREFIX)$(module).$(SHARED_EXT))
$(foreach module,$(MODULE_NAMES),$(eval $(call MODULE_BUILD,$(module))))

CORE_OBJ := $(patsubst $(SRC_DIR)/core/%.c,$(BUILD_DIR)/core/%.o,$(CORE_SRC))
$(BUILD_DIR)/core/%.o: $(SRC_DIR)/core/%.c
	@printf "$(YELLOW) >> :: Compiling Core Source File [%s]\n$(RESET)" "$<"

	@mkdir -p $(dir $@)
	@$(CC) $(CORE_CFLAGS) -c $< -o $@

	@printf "$(GREEN) >> :: Compiled Core Source File\n$(RESET)"

$(PSTDLIB_LINK_TARGET) $(PSTDLIB_PSRT):
	@$(MAKE) --no-print-directory -C $(PSTDLIB_DIR) OS=$(OS) ARCH=$(ARCH) CC=$(CC)

$(OUT_DIR)/$(PSTDLIB_FILENAME): $(PSTDLIB_LINK_TARGET)
	@mkdir -p $(OUT_DIR)
	@cp $(PSTDLIB_LINK_TARGET) $@

# === Rules ===
.PHONY: all clean clean-objects modules help dirs

all: dirs $(MODULE_LIBS) $(TARGET)
modules: $(MODULE_LIBS)
dirs:
	@mkdir -p $(BUILD_DIR)
	@mkdir -p $(OUT_DIR)
	@mkdir -p $(LIB_DIR)

$(TARGET): $(CORE_OBJ) $(MODULE_LIBS) $(PSTDLIB_PSRT) $(OUT_DIR)/$(PSTDLIB_FILENAME)
	@printf "$(YELLOW) :: Linking Executable [%s]\n$(RESET)" "$@"
	@$(CC) $(CORE_OBJ) $(PSTDLIB_PSRT) -o $@ -Wl,--no-as-needed $(foreach dep,$(CORE_DEPS),$(LIB_DIR)/$(SHARED_PREFIX)$(dep).$(SHARED_EXT)) $(CORE_LDFLAGS)
	@printf "$(GREEN) :: Linked Executable\n$(RESET)"

clean:
	@printf "$(RED) :: Cleaning all build artifacts\n$(RESET)"
	@rm -rf $(BUILD_DIR) $(BIN_DIR)
	@printf "$(RED) :: Cleaned all build artifacts\n$(RESET)"

clean-objects:
	@printf "$(RED) :: Cleaning all object artifacts\n$(RESET)"
	@rm -rf $(BUILD_DIR)
	@printf "$(RED) :: Cleaned all object artifacts\n$(RESET)"

help:
	@echo "Pheonix Engine Build System"
	@echo ""
	@echo "Targets:"
	@echo "  make              Build everything"
	@echo "  make modules      Build all shared libraries"
	@echo "  make clean        Remove all build artifacts"
	@echo "  make clean-objects Remove object files"
	@echo ""
	@echo "Modules:"
	@echo "  $(MODULE_NAMES)"
	@echo ""
	@echo "Output:"
	@echo "  $(TARGET)"
	@echo "Pheonix Engine Build System"
	@echo ""
	@echo "Usage:"
	@echo "  make                Build debug (default)"
	@echo "  make debug          Build debug mode"
	@echo "  make release        Build release mode (UNOPTIMIZED)"
	@echo "  make clean          Remove all build artifacts"
	@echo ""
	@echo "Output:"
	@echo "  $(BIN_DIR)/<os>/<arch>/$(PROJECT)"

