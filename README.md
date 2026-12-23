# Borka

**Borka** is a game engine written in C, with minimal external dependencies beyond the standard C library and platform APIs.

## Features

- Multithreaded logging system with compile-time log level filtering.
- PNG image decoding.
- DEFLATE decompression.
- WAV and FLAC audio decoding.
- Layered 2D rendering with per-layer offsets.
- Entity-Component-System (ECS) architecture.
- Bitmap font rendering with per-font character sets.
- Asynchronous audio playback with mixing and looping.
- Console for changing variables and running commands from the terminal while the game runs.

## Supported Platforms

### Linux

- **Windowing** Wayland
- **Rendering** Software renderer
- **Audio** ALSA

### Windows

Not usable yet. Only logging is implemented; the window, renderer, audio and
console input backends are stubs.

## Local Development

### Prerequisites

- gcc
- make

#### Linux

- Wayland client development files
- ALSA development files
- valgrind (optional, for `make valgrind`)

On Debian and Ubuntu, everything can be installed with:

```sh
sudo apt install gcc make libwayland-dev libasound2-dev valgrind
```

### Quickstart

Build and run the default game (`platformer`):

```sh
make
make run
```

Build and run a specific game instead. `GAME` has to be passed to every
target, since `make run` on its own builds and runs the default:

```sh
make GAME=audio
make run GAME=audio
```

### Games

`platformer` is the game currently in development. The rest are examples
that verify your build environment:

- `logging` - only exercises the logging system, no window/audio/renderer required
- `window` - opens a window and pumps events until closed, no renderer/audio/ECS
- `render` - opens a window and exercises every renderer primitive (filled/outlined rectangles, textures, texture regions, text), no audio/ECS
- `audio` - loads and plays a sound, no window/renderer/ECS
- `input` - opens a window and logs key press/release events, no audio/ECS
- `breakout` - a full game, test the renderer, audio and input systems
- `platformer` - a 2D platformer, work in progress

### Build Options

| Variable | Values | Default |
|---|---|---|
| `GAME` | `platformer`, `breakout`, `logging`, `window`, `render`, `audio`, `input` | `platformer` |
| `BUILD` | `debug`, `trace`, `release` | `debug` |
| `PLATFORM` | `linux`, `windows` | `linux` |
| `WINDOW_BACKEND` | `wayland`, `win32` | `wayland` |
| `RENDER_BACKEND` | `software` | `software` |
| `AUDIO_FORMATS` | space separated list of `wav`, `flac` | `flac` |

What each `BUILD` changes:

| `BUILD` | Lowest log level | Asserts | Compiled with |
|---|---|---|---|
| `debug` | debug | on | debug symbols |
| `trace` | trace | on | debug symbols |
| `release` | warning | off | `-O3` and link-time optimization, symbols stripped |

`debug` and `trace` builds read assets straight from `assets/<GAME>`, so changes
to them don't need a rebuild. `release` builds get their own copy.

Only the audio formats listed in `AUDIO_FORMATS` are compiled in, so a game
that ships `.flac` assets links no `.wav` decoding code and vice versa. Set it
per game in `src/games/<game>.mk` to override the default.

### Other Makefile Targets

| Target | Description |
|---|---|
| `make` / `make all` | Build the selected `GAME` |
| `make run` | Build (if needed) and run the selected `GAME` |
| `make valgrind` | Build and run under Valgrind with leak-check enabled, using the suppressions in `valgrind.supp` |
| `make clean` | Remove build output for the selected `GAME` and `BUILD` type |
| `make clean-all` | Remove all build output |

### Logs

Logs are printed to the terminal and written to `bin/<GAME>/<BUILD>/logs/`. A new
file is started every session, and whenever the current one passes 100 MB. The
five previous files are kept as `.log.1` (newest) to `.log.5`.

### Console

Games with a `BrApp` read commands from the terminal they were started from. Type a command and press enter while the game runs:

| Command | Description |
|---|---|
| `help` | List every command, including the game's own |
| `var list` | Show every variable |
| `var <name>` | Show a variable |
| `var <name>=<value>` | Set a variable, without spaces around the `=` |
| `var <name> reset` | Restore a variable to its default |

Variables are whole numbers with a minimum and maximum, and values outside that
range are rejected. Changes last until the game is closed.

Replies are printed as info logs, so `release` builds run commands without
showing any reply except warnings and errors.

Games add their own variables and commands with `br_console_register_int` and
`br_console_register_command`. See `include/borka_console.h`.

### Audio Assets

Audio has to be 8bit mono at 22050 Hz, matching `BR_AUDIO_BITS_PER_SAMPLE`,
`BR_AUDIO_CHANNELS` and `BR_AUDIO_SAMPLE_RATE` in `include/borka_audio.h`.
Anything else is rejected when the sound is loaded.

Author sounds as `.wav`, then encode them to `.flac` for shipping:

```sh
flac --best --no-padding --no-seektable -o sound.flac sound.wav
metaflac --remove --block-type=VORBIS_COMMENT --dont-use-padding sound.flac
```

### Texture Assets

Textures have to be 8bit RGBA PNGs without interlacing. The decoder checks the
IHDR and refuses anything else:

| IHDR field | Required | Rejected with |
|---|---|---|
| `bit_depth` | 8 | `Only 8-bit PNG supported` |
| `color_type` | 6 (RGBA) | `Only RGBA PNG supported` |
| `interlace_method` | 0 (none) | `Interlaced PNG not supported` |

RGBA is required even when the image is fully opaque, which is the easy one to
get wrong: editors commonly save small sprites as palette or plain RGB, and
those fail to load rather than being converted.

Only `IHDR`, `IDAT` and `IEND` are read and every other chunk is skipped, so
colour profiles, text and timestamps that an exporter adds are dead weight in
the shipped asset. Strip metadata on export, or afterwards with a tool such as
`optipng -strip all texture.png`.

### Font Assets

A font atlas is a texture (see Texture Assets) holding equally sized glyphs,
packed with no padding, left to right and row by row. The atlas can be a
single row or a grid. The game names the characters in atlas order when it
sets up the font:

```c
BrFont font;
br_font_init(&font, atlas, (BrVec2){8, 8}, (BrVec2){2, 2},
             "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789");
```

Characters not in the charset, including space unless it is listed, are left
blank. Text is monospace, so every character takes the same width.
`br_font_init` fails if the charset has more characters than the atlas has
glyphs.

### Adding a new game

1. Create `src/games/mygame` and add your source files there
2. Create `src/games/mygame.mk`:
```makefile
GAME_OUT = mygame
GAME_SRC = $(shell find src/games/mygame -name '*.c')
```
3. Create a `BrApp` and run the main loop. The engine limits the frame rate, reads
   the console and handles closing and resizing the window:
```c
while (br_app_update(app)) {
  BrEvent event;
  while (br_app_poll_event(app, &event))
    game_handle_event(&game, event);

  game_update(&game, app->delta_time);
}
```
4. Add assets to `assets/mygame/`, if the game has any
5. Build with `make GAME=mygame`
