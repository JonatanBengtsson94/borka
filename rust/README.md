# Borka in Rust

The engine and its games rebuilt in Rust, on top of established crates. It will
replace the C version once it has caught up.

## Features

- Entity-Component-System (ECS) architecture, with
  [`bevy_ecs`](https://docs.rs/bevy_ecs).
- Layered 2D rendering on the GPU with per-layer offsets, scaled up to the
  window by whole numbers.
- Sprite animations.
- Bitmap font rendering with per-font character sets.
- Scenes, which clean up after themselves when changed.
- Sound effects and looping music from WAV and FLAC files.
- Console for changing variables, changing scenes and running commands from the
  terminal while the game runs.
- Games run without a window, GPU or audio device in tests.

## Supported Platforms

- **Linux** on Wayland and X11, with Vulkan or OpenGL, and ALSA.
- **Windows** with Direct3D 12 or Vulkan, and WASAPI. It compiles, but has not been
  tried yet.

## Local Development

### Prerequisites

- [Rust](https://rustup.rs)
- On Linux, a C linker and the ALSA development files. On Debian and Ubuntu:

```sh
sudo apt install gcc pkg-config libasound2-dev
```

### Quickstart

Run these from this folder. Build and run the default game (`platformer`):

```sh
cargo run
```

Build and run a specific game, or an example of a part of the engine:

```sh
cargo run -p breakout
cargo run -p borka --example render
```

Add `--release` for an optimized build. It has the assets built in, so the
executable is all there is to ship. Debug builds read them from `assets/`, and
only need a restart when they change.

### Games

- `platformer` - a 2D platformer, work in progress
- `breakout` - a full game, test the renderer, audio and input systems

### Examples

- `logging` - only logs, no window
- `window` - opens an empty window
- `render` - draws everything the renderer can draw
- `audio` - plays music with a sound effect over it
- `input` - logs key press/release events

### Tests

```sh
cargo test --workspace
```

The tests that look at rendered images need a GPU, or a software driver such as
the one in `mesa-vulkan-drivers`. They are skipped without one. Set
`BORKA_REQUIRE_GPU=1` to have them fail instead.

### Cross Compiling

To build for Windows on Linux, install the target and a linker for it once:

```sh
rustup target add x86_64-pc-windows-gnu
sudo apt install gcc-mingw-w64-x86-64
```

```sh
cargo build --release --workspace --target x86_64-pc-windows-gnu
```

### Logs

Logs are printed to the terminal. Debug builds show debug logs and up, release
builds info and up. `RUST_LOG` overrides it, for everything or per crate:

```sh
RUST_LOG=trace cargo run
RUST_LOG=warn,borka=trace cargo run
```

### Assets

The games share their assets with the C version, in `assets/` at the root of the
repository.

- **Textures** are PNG files.
- **Audio** is FLAC or WAV files.
- **Fonts** are textures holding equally sized glyphs, packed with no padding,
  left to right and row by row. The game names the characters in that order when
  it loads the font. Other characters are left blank.

### Adding a new game

1. Create `games/mygame`, with a `Cargo.toml` like the one in `games/platformer`
2. Add it to `members` in the `Cargo.toml` of this folder
3. Add assets to `assets/mygame/` at the root of the repository
4. Run it with `cargo run -p mygame`
