GAME_OUT = breakout
GAME_SRC = $(shell find src/games/breakout -name '*.c')
LDFLAGS += -lm
WEB_SUPPORT = yes
