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
LIB_DIR := $(BIN_DIR)/$(OS)/$(ARCH)/libs

# Normalize arch names a bit
ifeq ($(ARCH),x86_64)
    ARCH := x86_64
endif
ifeq ($(ARCH),i686)
    ARCH := x86
endif

PSTDLIB_FILENAME ?= libpstdlib.so
PSTDLIB_LINK_TARGET := $(PSTDLIB_BIN_DIR)/$(OS)/$(ARCH)/$(PSTDLIB_FILENAME)
PSTDLIB_PSRT := $(PSTDLIB_BIN_DIR)/$(OS)/$(ARCH)/psrt.o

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

COMMON_CFLAGS := -fno-builtin -D__PEBUILD=1 $(CSTD) $(WARN) $(INCS) -fno-strict-aliasing $(GLOBAL_MACROS) -O$(OPT_LEVEL) $(CPU_FLAGS) $(EXTRA)
SHARED_CFLAGS := $(COMMON_CFLAGS) -fPIC
CORE_CFLAGS := $(COMMON_CFLAGS) -fno-builtin -nostdlib

SHARED_LDFLAGS := -shared -Wl,-rpath,'$$ORIGIN' $(EXTRA_LDFLAGS)
CORE_LDFLAGS := -e _start -fno-builtin -nostdlib -L$(OUT_DIR) -L$(LIB_DIR) -Wl,--no-as-needed -lpstdlib -lm -lassimp -lltdl -Wl,-rpath,'$$ORIGIN' -Wl,-rpath,'$$ORIGIN/libs' $(EXTRA_LDFLAGS)

# === Sources ===
FOLDERS := $(shell find $(SRC_DIR) -mindepth 1 -maxdepth 1 -type d)
MODULES := $(filter-out $(SRC_DIR)/core,$(FOLDERS))
MODULE_NAMES := $(notdir $(MODULES))

CORE_SRC := $(shell find $(SRC_DIR)/core -type f -name '*.c')

# === Build Rules ===

# > Module Dependencies <
MODULE_DEPS_utils :=
MODULE_DEPS_loaders :=
MODULE_DEPS_window-sys := external
MODULE_DEPS_editor :=
MODULE_DEPS_rendering-sys := external
MODULE_DEPS_event-sys :=
MODULE_DEPS_decoders :=

# > Core Dependencies <
CORE_DEPS := $(MODULE_NAMES)

define MODULE_BUILD
MODULE_SRC_$(1) := $$(shell find $(SRC_DIR)/$(1) -type f -name '*.c')
MODULE_OBJ_$(1) := $$(patsubst $(SRC_DIR)/$(1)/%.c,$(BUILD_DIR)/$(1)/%.o,$$(MODULE_SRC_$(1)))

$$(LIB_DIR)/lib$(1).so: $$(MODULE_OBJ_$(1)) $$(foreach dep,$$(MODULE_DEPS_$(1)),$$(LIB_DIR)/lib$$(dep).so)
	@printf "$(YELLOW) >> :: Linking Module [$(1)]\n$(RESET)"
	@mkdir -p $$(dir $$@)
	@$$(CC) -shared -o $$@ $$^ $$(foreach dep,$$(MODULE_DEPS_$(1)),$$(LIB_DIR)/lib$$(dep).so) $$(SHARED_LDFLAGS)
	@printf "$(GREEN) >> :: Linked Module [$(1)]\n$(RESET)"

$$(MODULE_OBJ_$(1)): $(BUILD_DIR)/$(1)/%.o: $(SRC_DIR)/$(1)/%.c
	@mkdir -p $$(dir $$@)
	@printf "$(YELLOW) >> :: Compiling [$$<]\n$(RESET)"
	@$$(CC) $$(SHARED_CFLAGS) -c $$< -o $$@
	@printf "$(GREEN) >> :: Compiled [$$<]\n$(RESET)"
endef

MODULE_LIBS := $(foreach module,$(MODULE_NAMES),$(LIB_DIR)/lib$(module).so)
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
	@$(CC) $(CORE_OBJ) $(PSTDLIB_PSRT) -o $@ -Wl,--no-as-needed $(foreach dep,$(CORE_DEPS),$(LIB_DIR)/lib$(dep).so) $(CORE_LDFLAGS)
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

