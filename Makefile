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
WEB_PORT ?= 8000

# Include game-specific config
include src/games/$(GAME).mk

# Output dirs
OUT_DIR = bin/$(BUILD)
BUILD_DIR = $(OUT_DIR)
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
	ifneq ($(PLATFORM),web)
		LDFLAGS += -Wl,--gc-sections -s
	endif
endif

# Platform configuration
ifeq ($(PLATFORM),linux)
	CFLAGS += -D_POSIX_C_SOURCE=199309L
	SRC += $(wildcard src/engine/app/platform/linux/*.c)
	SRC += $(wildcard src/engine/log/platform/linux/*.c)
	SRC += $(wildcard src/engine/console/platform/linux/*.c)
	SRC += $(wildcard src/engine/audio/platform/linux/*.c)
	LDFLAGS += -lasound
else ifeq ($(PLATFORM),windows)
	CFLAGS += -D_WIN32_WINNT=0x0600
	SRC += $(wildcard src/engine/app/platform/windows/*.c)
	SRC += $(wildcard src/engine/log/platform/windows/*.c)
	SRC += $(wildcard src/engine/console/platform/windows/*.c)
	SRC += $(wildcard src/engine/audio/platform/windows/*.c)
else ifeq ($(PLATFORM),web)
	ifneq ($(WEB_SUPPORT),yes)
$(error GAME=$(GAME) does not run on the web. A game that does sets WEB_SUPPORT = yes in src/games/$(GAME).mk)
	endif

	CC = emcc
	CFLAGS += -D_POSIX_C_SOURCE=199309L
	SRC += $(wildcard src/engine/app/platform/web/*.c)
	SRC += $(wildcard src/engine/log/platform/web/*.c)
	SRC += $(wildcard src/engine/console/platform/web/*.c)
	SRC += $(wildcard src/engine/audio/platform/web/*.c)
	WINDOW_BACKEND = web

	# A folder per game, holding everything a web server needs.
	BUILD_DIR = bin/web/$(BUILD)
	OUT_DIR = $(BUILD_DIR)/$(GAME)
	OUT = $(OUT_DIR)/index.html
	WEB_SHELL = src/engine/app/platform/web/shell.html
	# Folders too, since deleting a file only changes its folder.
	WEB_ASSETS = $(shell find assets/$(GAME))
	LDFLAGS += --shell-file $(WEB_SHELL)
	LDFLAGS += --preload-file assets/$(GAME)@/assets
	LDFLAGS += -sENVIRONMENT=web -sSTACK_SIZE=1MB -sALLOW_MEMORY_GROWTH=1

	# The precompiled header is gcc's, and Linux builds share the file.
	PCH_GCH =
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
		SRC += $(wildcard src/engine/render/software/platform/wayland/*.c)
	endif

else ifeq ($(WINDOW_BACKEND),win32)
	SRC += $(wildcard src/engine/window/platform/win32/*.c)

	ifeq ($(RENDER_BACKEND), software)
		SRC += $(wildcard src/engine/render/software/platform/windows/*.c)
	endif

else ifeq ($(WINDOW_BACKEND),web)
	SRC += $(wildcard src/engine/window/platform/web/*.c)

	ifeq ($(RENDER_BACKEND),software)
		SRC += $(wildcard src/engine/render/software/platform/web/*.c)
	endif
endif

# Object files
# Kept per game, since games can compile the engine with different flags.
OBJ_DIR = $(BUILD_DIR)/obj/$(GAME)
OBJ = $(patsubst %.c, $(OBJ_DIR)/%.o,$(SRC))
DEPS = $(OBJ:.o=.d)

# Holds the flags of the last build. Only written when they change, so that
# e.g. a different AUDIO_FORMATS rebuilds the objects.
FLAGS_FILE = $(OBJ_DIR)/cflags

.PHONY: all run valgrind clean clean-all copy_assets FORCE


ifeq ($(PLATFORM),web)
all: $(OUT)
else
all: $(OUT) copy_assets
endif

ifneq ($(PCH_GCH),)
$(PCH_GCH): $(PCH)
	$(CC) $(CFLAGS) -x c-header $< -o $@
endif

$(FLAGS_FILE): FORCE
	@mkdir -p $(dir $@)
	@echo '$(CFLAGS)' | cmp -s - $@ || echo '$(CFLAGS)' > $@

$(OBJ_DIR)/%.o: %.c $(PCH_GCH) $(FLAGS_FILE)
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) -c $< -o $@

$(OUT): $(OBJ) $(WEB_SHELL) $(WEB_ASSETS)
	@mkdir -p $(OUT_DIR)
	$(CC) $(CFLAGS) -o $@ $(OBJ) $(LDFLAGS)

copy_assets:
	@mkdir -p $(OUT_DIR)/assets
	@cp -r assets/$(GAME)/* $(OUT_DIR)/assets/

ifeq ($(PLATFORM),web)
# Browsers refuse to load the game straight from disk. Unlike python's own web
# server, emrun tells them not to keep using files from an older build.
run: $(OUT)
	@echo "Serving $(GAME) on http://localhost:$(WEB_PORT)"
	emrun --no_browser --hostname 127.0.0.1 --port $(WEB_PORT) $(OUT)

valgrind:
	$(error valgrind only works with PLATFORM=linux)
else
run: $(OUT) copy_assets
	cd $(OUT_DIR) && ./$(GAME_OUT)

valgrind: $(OUT) copy_assets
	cd $(OUT_DIR) && valgrind $(VGFLAGS) ./$(GAME_OUT)
endif

clean:
	rm -rf $(BUILD_DIR) $(PCH_GCH)

clean-all:
	rm -rf bin/ $(PCH_GCH)

-include $(DEPS)
