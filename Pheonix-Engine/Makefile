# =========================
# Pheonix Engine Makefile
# =========================

.DEFAULT_GOAL := all

# --- Project config ---
APPLICATION_NAME ?= Pheonix Engine
APPLICATION_VERSION ?= 0x0100

ENGINE_NAME := PheonixEngine
SYSTEMS_NAME := PheonixEngineSystems

PSTDLIB_DIR := ../PheonixCore/pheonix_stdlib
PSTDLIB_BIN_DIR := $(PSTDLIB_DIR)/bin

SRC_DIR := src
INC_DIR := inc
BUILD_DIR := build
BIN_DIR := bin

# --- Colors ---

GREEN := \033[0;32m
YELLOW := \033[1;33m
RED := \033[0;31m
CYAN := \033[0;36m
RESET := \033[0m

# --- Toolchains ---

CC := gcc

# --- Host Stuff ---

UNAME_S := $(shell uname -s | tr '[:upper:]' '[:lower:]')
ARCH ?= $(shell uname -m)
OS ?= $(UNAME_S)

ifneq ($(findstring mingw,$(UNAME_S)),)
    ifeq ($(OS),$(UNAME_S))
        override OS := windows
    endif
endif

ifneq ($(findstring msys,$(UNAME_S)),)
    ifeq ($(OS),$(UNAME_S))
        override OS := windows
    endif
endif

ifeq ($(ARCH),i686)
    ARCH := x86
else ifeq ($(ARCH),x86_64)
    ARCH := x86_64
else ifeq ($(ARCH),aarch64)
    ARCH := arm64
endif

# --- Outputs ---

OUT_DIR := $(BIN_DIR)/$(OS)/$(ARCH)

ENGINE_EXT :=
SYSTEMS_PREFIX := lib
SYSTEMS_EXT := so

ifeq ($(OS),windows)
    ENGINE_EXT := .exe
    SYSTEMS_PREFIX :=
    SYSTEMS_EXT := dll
    IMPORT_LIB := $(OUT_DIR)/lib$(SYSTEMS_NAME).dll.a
    PSTDLIB_FILENAME ?= pstdlib.dll
else
    SYSTEMS_PREFIX := lib
    SYSTEMS_EXT := so
    PSTDLIB_FILENAME ?= libpstdlib.so
endif

ENGINE_TARGET := $(OUT_DIR)/$(ENGINE_NAME)$(ENGINE_EXT)
SYSTEMS_TARGET := $(OUT_DIR)/$(SYSTEMS_PREFIX)$(SYSTEMS_NAME).$(SYSTEMS_EXT)

PSTDLIB_LINK_TARGET := $(PSTDLIB_BIN_DIR)/$(OS)/$(ARCH)/$(PSTDLIB_FILENAME)
PSTDLIB_PSRT := $(PSTDLIB_BIN_DIR)/$(OS)/$(ARCH)/psrt.o

# --- Build config ---

CSTD := -std=c11
WARN := -Wall -Wextra -Wno-pedantic -Wstrict-prototypes

OPT_LEVEL ?= 3
TARGET_CPU ?= generic

EXTRA ?=
EXTRA_LDFLAGS ?=

GLOBAL_MACROS :=
POSIX := 0

ifeq ($(OS),linux)
    POSIX := 1
else ifeq ($(OS),darwin)
    POSIX := 1
else ifeq ($(OS),freebsd)
    POSIX := 1
else ifeq ($(POSIX),1)
    GLOBAL_MACROS += -D_POSIX_C_SOURCE=200809L
endif

CPU_FLAGS :=
ifneq ($(TARGET_CPU),generic)
    CPU_FLAGS += -march=$(TARGET_CPU) -mtune=$(TARGET_CPU)
endif

INCS := -I$(INC_DIR) -I$(PSTDLIB_DIR)/inc

BASE_CFLAGS := \
    -fno-builtin \
    -nostdlib \
    $(CSTD) \
    $(WARN) \
    $(INCS) \
    -fno-strict-aliasing \
    $(GLOBAL_MACROS) \
    -O$(OPT_LEVEL) \
    $(CPU_FLAGS) \
    $(EXTRA)

ENGINE_BUILD_MACRO ?= __PENGINE_BUILD
SYSTEMS_BUILD_MACRO ?= __PSYSTEMS_BUILD
COMMON_BUILD_MACRO ?= __PCOMMON_BUILD

ENGINE_CFLAGS := $(BASE_CFLAGS) -D$(ENGINE_BUILD_MACRO) -D__PX_APPLICATION_NAME='"$(APPLICATION_NAME)"' -D__PX_APPLICATION_VERSION=$(APPLICATION_VERSION)
SYSTEMS_CFLAGS := $(BASE_CFLAGS) -fPIC -D$(SYSTEMS_BUILD_MACRO) -D__PX_APPLICATION_NAME='"$(APPLICATION_NAME)"' -D__PX_APPLICATION_VERSION=$(APPLICATION_VERSION)
COMMON_CFLAGS := $(BASE_CFLAGS) -fPIC -D$(COMMON_BUILD_MACRO) -D__PX_APPLICATION_NAME='"$(APPLICATION_NAME)"' -D__PX_APPLICATION_VERSION=$(APPLICATION_VERSION)

# --- Linker Vars and stuff ---

SYSTEMS_LIBS ?= -lassimp -lltdl -lpstdlib
ENGINE_LIBS ?= -lassimp -lltdl -lpstdlib

ifeq ($(OS),windows)
    SYSTEMS_LDFLAGS := \
        -shared \
		-fno-builtin \
        -nostdlib \
		-e 0 \
        -L$(PSTDLIB_BIN_DIR)/$(OS)/$(ARCH) \
        -Wl,--out-implib,$(IMPORT_LIB) \
        $(EXTRA_LDFLAGS)

    ENGINE_LDFLAGS := \
        -e _start \
		-fno-builtin \
        -nostdlib \
        -L$(OUT_DIR) \
        -Wl,--no-as-needed \
        $(EXTRA_LDFLAGS)
else
    SYSTEMS_LDFLAGS := \
        -shared \
        -fno-builtin \
        -nostdlib \
        -Wl,--no-undefined \
        -Wl,-rpath,'$$ORIGIN' \
        -L$(PSTDLIB_BIN_DIR)/$(OS)/$(ARCH) \
        $(EXTRA_LDFLAGS)

    ENGINE_LDFLAGS := \
        -e _start \
        -fno-builtin \
        -nostdlib \
        -L$(OUT_DIR) \
        -Wl,--no-as-needed \
        -Wl,--no-undefined \
        -Wl,-rpath,'$$ORIGIN' \
        $(EXTRA_LDFLAGS)
endif

# --- Sources

ENGINE_SRC := $(shell find $(SRC_DIR)/Engine -type f -name '*.c')
SYSTEMS_SRC := $(shell find $(SRC_DIR)/Systems -type f -name '*.c')
COMMON_SRC := $(shell find $(SRC_DIR)/Common -type f -name '*.c')

ENGINE_OBJ := $(patsubst $(SRC_DIR)/Engine/%.c, $(BUILD_DIR)/Engine/%.o, $(ENGINE_SRC))
SYSTEMS_OBJ := $(patsubst $(SRC_DIR)/Systems/%.c, $(BUILD_DIR)/Systems/%.o, $(SYSTEMS_SRC))
COMMON_OBJ := $(patsubst $(SRC_DIR)/Common/%.c,$(BUILD_DIR)/Common/%.o,$(COMMON_SRC))

# --- Compilation ---

# Engine
$(BUILD_DIR)/Engine/%.o: $(SRC_DIR)/Engine/%.c
	@mkdir -p $(dir $@)
	@printf "$(YELLOW) >> :: Compiling Engine Source [%s]\n$(RESET)" "$<"
	@$(CC) $(ENGINE_CFLAGS) -c $< -o $@
	@printf "$(GREEN) >> :: Compiled Engine Source\n$(RESET)"

# Systems
$(BUILD_DIR)/Systems/%.o: $(SRC_DIR)/Systems/%.c
	@mkdir -p $(dir $@)
	@printf "$(YELLOW) >> :: Compiling Systems Source [%s]\n$(RESET)" "$<"
	@$(CC) $(SYSTEMS_CFLAGS) -c $< -o $@
	@printf "$(GREEN) >> :: Compiled Systems Source\n$(RESET)"

# Common
$(BUILD_DIR)/Common/%.o: $(SRC_DIR)/Common/%.c
	@mkdir -p $(dir $@)
	@printf "$(YELLOW) >> :: Compiling Common Source [%s]\n$(RESET)" "$<"
	@$(CC) $(COMMON_CFLAGS) -c $< -o $@
	@printf "$(GREEN) >> :: Compiled Common Source\n$(RESET)"

# --- PSTDLIB ---

$(PSTDLIB_LINK_TARGET) $(PSTDLIB_PSRT):
	@$(MAKE) --no-print-directory -C $(PSTDLIB_DIR) OS=$(OS) ARCH=$(ARCH) CC=$(CC)
$(OUT_DIR)/$(PSTDLIB_FILENAME): $(PSTDLIB_LINK_TARGET)
	@mkdir -p $(OUT_DIR)
	@cp $(PSTDLIB_LINK_TARGET) $@

# --- Linking ---

# Systems
$(SYSTEMS_TARGET): $(COMMON_OBJ) $(SYSTEMS_OBJ) $(PSTDLIB_LINK_TARGET)
	@printf "$(YELLOW) >> :: Linking Pheonix Engine Systems\n$(RESET)"
	@mkdir -p $(dir $@)
	@$(CC) -o $@ $(COMMON_OBJ) $(SYSTEMS_OBJ) $(SYSTEMS_LDFLAGS) $(SYSTEMS_LIBS)
	@printf "$(GREEN) >> :: Linked Pheonix Engine Systems\n$(RESET)"

ifeq ($(OS),windows)
$(IMPORT_LIB): $(SYSTEMS_TARGET)
	@test -f $@ || (printf "$(RED)>> :: [Error] Systems import library was not generated\n$(RESET)"; exit 1)
endif

# Engine Executable
ifeq ($(OS),windows)
$(ENGINE_TARGET): $(COMMON_OBJ) $(ENGINE_OBJ) $(IMPORT_LIB) $(PSTDLIB_PSRT) $(OUT_DIR)/$(PSTDLIB_FILENAME)
	@printf "$(YELLOW) >> :: Linking Pheonix Engine\n$(RESET)"
	@$(CC) $(COMMON_OBJ) $(ENGINE_OBJ) $(PSTDLIB_PSRT) -o $@ $(IMPORT_LIB) $(ENGINE_LDFLAGS) $(ENGINE_LIBS)
	@printf "$(GREEN) >> :: Linked Pheonix Engine\n$(RESET)"
else
$(ENGINE_TARGET): $(COMMON_OBJ) $(ENGINE_OBJ) $(SYSTEMS_TARGET) $(PSTDLIB_PSRT) $(OUT_DIR)/$(PSTDLIB_FILENAME)
	@printf "$(YELLOW) >> :: Linking Pheonix Engine\n$(RESET)"
	@$(CC) $(COMMON_OBJ) $(ENGINE_OBJ) $(PSTDLIB_PSRT) -o $@ $(SYSTEMS_TARGET) $(ENGINE_LDFLAGS) $(ENGINE_LIBS)
	@printf "$(GREEN) >> :: Linked Pheonix Engine\n$(RESET)"
endif

# --- Rules ---
.PHONY: all engine systems clean clean-objects dirs help

all: dirs $(SYSTEMS_TARGET) $(ENGINE_TARGET)
engine: $(ENGINE_TARGET)
systems: $(SYSTEMS_TARGET)
dirs:
	@mkdir -p $(BUILD_DIR)
	@mkdir -p $(OUT_DIR)

# --- Cleaning ---
clean:
	@printf "$(RED) :: Cleaning all build artifacts\n$(RESET)"
	@rm -rf $(BUILD_DIR) $(BIN_DIR)
	@printf "$(RED) :: Cleaned all build artifacts\n$(RESET)"

clean-objects:
	@printf "$(RED) :: Cleaning object artifacts\n$(RESET)"
	@rm -rf $(BUILD_DIR)
	@printf "$(RED) :: Cleaned object artifacts\n$(RESET)"

# --- Helping ---
help:
	@echo "Pheonix Engine Build System"
	@echo ""
	@echo "Targets:"
	@echo "  make              Build everything"
	@echo "  make engine       Build engine executable"
	@echo "  make systems      Build systems shared library"
	@echo "  make clean        Remove all build artifacts"
	@echo "  make clean-objects Remove object files"
	@echo ""
	@echo "Configuration:"
	@echo "  OS                Target OS"
	@echo "  ARCH              Target architecture"
	@echo "  OPT_LEVEL         Optimization level"
	@echo "  TARGET_CPU        Target CPU"
	@echo "  EXTRA             Additional compiler flags"
	@echo "  EXTRA_LDFLAGS     Additional linker flags"
	@echo "  ENGINE_BUILD_MACRO Engine compilation macro"
	@echo ""
	@echo "Outputs:"
	@echo "  $(ENGINE_TARGET)"
	@echo "  $(SYSTEMS_TARGET)"
