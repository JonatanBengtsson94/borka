CC = gcc
CFLAGS = -Wall -Wextra -std=c99 \
				 -Iinclude \
				 -Isrc/engine \
				 -Isrc/games/$(GAME) \
				 -MMD -MP
LDFLAGS =
VGFLAGS = --leak-check=full --track-origins=yes --show-leak-kinds=definite,indirect --suppressions=$(CURDIR)/valgrind.supp

# Configuration
BUILD ?= debug
WINDOW_BACKEND ?= wayland
RENDER_BACKEND ?= software
PLATFORM ?= linux
GAME ?= platformer
AUDIO_FORMATS ?= flac

# Include game-specific config
include src/games/$(GAME).mk

# Output dirs
OUT_DIR = bin/$(GAME)/$(BUILD)
OUT = $(OUT_DIR)/$(GAME_OUT)

# Precompiled header
PCH = include/pch.h
PCH_GCH = $(PCH).gch

# Source files
ENGINE_SRC = $(shell find src/engine -name '*.c' ! -path '*/platform/*' ! -path '*/audio/formats/*')
SRC = $(ENGINE_SRC) $(GAME_SRC)

# Build specific flags
ifeq ($(BUILD),debug)
	CFLAGS += -DBR_LOG_LEVEL_MIN=1 -g
else ifeq ($(BUILD),trace)
	CFLAGS += -DBR_LOG_LEVEL_MIN=0 -g
else ifeq ($(BUILD),release)
	CFLAGS += -DNDEBUG -DBR_LOG_LEVEL_MIN=3 -O3 -flto -ffunction-sections -fdata-sections
	LDFLAGS += -Wl,--gc-sections -s
endif

# Platform configuration
ifeq ($(PLATFORM),linux)
	CFLAGS += -D_POSIX_C_SOURCE=199309L
	SRC += $(wildcard src/engine/log/platform/linux/*.c)
	SRC += $(wildcard src/engine/console/platform/linux/*.c)
	SRC += $(wildcard src/engine/io/platform/linux/*.c)
	SRC += $(wildcard src/engine/audio/platform/linux/*.c)
	LDFLAGS += -lasound
else ifeq ($(PLATFORM),windows)
	CFLAGS += -D_WIN32_WINNT=0x0600
	SRC += $(wildcard src/engine/log/platform/windows/*.c)
	SRC += $(wildcard src/engine/console/platform/windows/*.c)
	SRC += $(wildcard src/engine/io/platform/windows/*.c)
	SRC += $(wildcard src/engine/audio/platform/windows/*.c)
endif

# Audio format configuration (AUDIO_FORMATS is a space-separated list, e.g. "wav flac")
ifneq (,$(filter flac,$(AUDIO_FORMATS)))
	SRC += src/engine/audio/formats/br_flac.c
	CFLAGS += -DBR_AUDIO_SUPPORT_FLAC
endif

ifneq (,$(filter wav,$(AUDIO_FORMATS)))
	SRC += src/engine/audio/formats/br_wav.c
	CFLAGS += -DBR_AUDIO_SUPPORT_WAV
endif

# Window backend configuration
ifeq ($(WINDOW_BACKEND),wayland)
	LDFLAGS += -lwayland-client
	SRC += $(wildcard src/engine/window/platform/wayland/*.c)

	ifeq ($(RENDER_BACKEND),software)
		SRC += src/engine/render/software/br_software_renderer.c
		SRC += $(wildcard src/engine/render/software/platform/wayland/*.c)
	endif

else ifeq ($(WINDOW_BACKEND),win32)
	SRC += $(wildcard src/engine/window/platform/win32/*.c)

	ifeq ($(RENDER_BACKEND), software)
		SRC += src/engine/render/software/br_software_renderer.c
		SRC += $(wildcard src/engine/render/software/platform/windows/*.c)
	endif
endif

# Object files
OBJ_DIR = $(OUT_DIR)/obj
OBJ = $(patsubst %.c, $(OBJ_DIR)/%.o,$(SRC))
DEPS = $(OBJ:.o=.d)

# Holds the flags of the last build. Only written when they change, so that
# e.g. a different AUDIO_FORMATS rebuilds the objects.
FLAGS_FILE = $(OBJ_DIR)/cflags

.PHONY: all run valgrind clean clean-all prepare_assets FORCE


all: $(OUT) prepare_assets

$(PCH_GCH): $(PCH)
	$(CC) $(CFLAGS) -x c-header $< -o $@

$(FLAGS_FILE): FORCE
	@mkdir -p $(dir $@)
	@echo '$(CFLAGS)' | cmp -s - $@ || echo '$(CFLAGS)' > $@

$(OBJ_DIR)/%.o: %.c $(PCH_GCH) $(FLAGS_FILE)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(OUT): $(OBJ)
	@mkdir -p $(OUT_DIR)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

# Development builds link to the assets, so that a running game sees changes to
# them and what it saves ends up in the source directory. Release builds get a
# copy, so that the output directory works on its own.
prepare_assets:
	@mkdir -p $(OUT_DIR)
	@rm -rf $(OUT_DIR)/assets
ifeq ($(BUILD),release)
	@if [ -d assets/$(GAME) ]; then cp -r assets/$(GAME) $(OUT_DIR)/assets; fi
else
	@if [ -d assets/$(GAME) ]; then ln -s ../../../assets/$(GAME) $(OUT_DIR)/assets; fi
endif

run: $(OUT) prepare_assets
	cd $(OUT_DIR) && ./$(GAME_OUT)

valgrind: $(OUT) prepare_assets
	cd $(OUT_DIR) && valgrind $(VGFLAGS) ./$(GAME_OUT)

clean:
	rm -rf $(OUT_DIR) $(PCH_GCH)

clean-all:
	rm -rf bin/ $(PCH_GCH)

-include $(DEPS)
