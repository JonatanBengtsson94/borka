# Borka

**Borka** is a game engine written in C, with minimal external dependencies beyond the standard C library and platform APIs.

## Features

- Multithreaded logging system with compile-time log level filtering.
- PNG image decoding.
- DEFLATE decompression.
- WAV and FLAC audio decoding.
- Scenes loaded from JSON files, and switched from the console.
- Tile maps with animated tiles, that pick each piece from its neighbours.
- Layered 2D rendering with per-layer offsets.
- Built-in components for position, rendering and a camera that can follow something.
- Movement and collisions, between entities and with tile maps.
- Animations from sprite sheets.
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
| `release` | info | off | `-O3` and link-time optimization, symbols stripped |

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
| `scene list` | Show every scene |
| `scene <name>` | Load a scene, or restart the current one |
| `quit` | Close the game |
| `volume` | Show the volume |
| `volume <0-100>` | Set the volume of everything that plays, in percent |

Variables are whole numbers with a minimum and maximum, and values outside that
range are rejected. Changes last until the game is closed.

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

### Scene Assets

Scenes are JSON files in `assets/<GAME>/scenes/`, with rows of tiles and a list
of entities. Either can be left out:

```json
{
  "tiles": [
    "....",
    "####"
  ],
  "entities": [
    { "type": "player", "x": 16, "y": 0 }
  ]
}
```

Tile rows have to be equally long, `.` is an empty tile, and positions are whole
pixels.

The game tells the engine which entities and tiles there are. The place of a name
in the list is the number the game gets back for that type:

```c
enum { ENTITY_PLAYER, ENTITY_DOOR };
static const char *const ENTITY_NAMES[] = {"player", "door"};

// Has to outlive the scene manager, so keep it with the game's textures.
game->tile_types[0] = (BrTileType){.symbol = '#',
                                   .texture = ground,
                                   .sheet = BR_TILE_SHEET_EDGES,
                                   .collision_layer = COLLISION_LAYER_GROUND};

BrSceneSetup setup = {
    .entity_names = ENTITY_NAMES,
    .entity_type_count = 2,
    .tile_types = game->tile_types,
    .tile_type_count = 1,
    .tile_size = 16,
    .tile_draw_layer = DRAW_LAYER_WORLD,
};
br_scene_manager_setup(app->scene_manager, &setup);
```

Scenes are loaded by file name, without the extension. This only reads the file.
The switch happens with the next events, where the game gets a
`BR_EVENT_SCENE_LOADED` and creates its own entities:

```c
br_scene_manager_load(app->scene_manager, "level_1");

// In the event handling
case BR_EVENT_SCENE_LOADED:
  for (int i = 0; i < event.data.scene->entity_count; i++)
    create_entity(game, event.data.scene->entities[i]);
  break;
```

The engine creates and draws the tiles, and collides entities with those that
have a `collision_layer`. The game gets them as a map with `br_scene_manager_get_tilemap`.
Which piece of the texture a tile uses depends on its neighbours, with these
layouts:

| Sheet | Layout |
|---|---|
| `BR_TILE_SHEET_EDGES` | 4x4 pieces. Columns are alone, left end, middle and right end, and rows are the same from top to bottom |
| `BR_TILE_SHEET_SURFACE` | Two rows, the surface and what is below it, with one column per animation frame |

If a scene file has a mistake in it, such as an unknown entity type or tile, the
error is logged and the current scene keeps running. See `include/borka_scene.h`
and `include/borka_tilemap.h`.

### Built-in Components

`br_app_create` registers the components that most games need. A game only
registers its own:

| Component | Type | Description |
|---|---|---|
| `BrPosition` | `BR_COMPONENT_POSITION` | Where an entity is in the world |
| `BrVelocity` | `BR_COMPONENT_VELOCITY` | How fast it moves |
| `BrCollider` | `BR_COMPONENT_COLLIDER` | The space it takes up, and what it collides with |
| `BrRenderable` | `BR_COMPONENT_RENDERABLE` | How it looks: a texture, a part of one, a rectangle or text |
| `BrAnimator` | `BR_COMPONENT_ANIMATOR` | Which animation it plays |
| `BrCamera` | `BR_COMPONENT_CAMERA` | Shows the part of the world at its `BrPosition` |

The engine draws every entity with a `BrRenderable` and a `BrPosition`, and the
tiles of the scene, as seen by the camera. Set `screen_space` for what should
stay put on the screen, such as a user interface. Give a background a `depth` to
make it move less than the world, which makes it look further away (parallax).

The camera is an entity like any other, so it is gone after a scene switch.
Without one, the world is shown from (0, 0). Create it with `br_camera_create`,
and call `br_camera_center_on` every frame to follow something. See
`include/borka_component.h` and `include/borka_camera.h`.

The `br_renderer_draw_*` functions can be called during the game's update to draw
something else in the same frame.

### Movement and Collisions

The engine moves every entity with a `BrVelocity` before the game's update. The
layers of a `BrCollider` decide what happens when it runs into something, which
can be another entity or a tile:

- `solid_mask` has the layers it can't move into. It is pushed out and stopped,
  and `touching` tells which sides were pushed on, such as `BR_SIDE_BOTTOM` when
  standing on the ground.
- `mask` has the layers the game wants to know about. Each of them it overlaps
  is a hit that the game can react to:

```c
int count;
const BrHit *hits = br_physics_get_hits(app->physics, &count);
for (int i = 0; i < count; i++) {
  if (hits[i].layer == LAYER_COIN)
    coin_collect(game, hits[i].other);
}
```

The engine has no gravity, so a game that needs it adds to the `BrVelocity` in
its update. Set `paused` in the `BrApp` to stop everything from moving. See
`include/borka_physics.h`.

### Animations

A `BrAnimation` is a row of equally big frames in a texture. An entity with a
`BrAnimator` and a `BrRenderable` of type `BR_RENDERABLE_TEXTURE_REGION` plays
one, and the engine moves it forward and picks the frame to draw:

```c
// Has to outlive the entities that play it, so keep it with the game's textures.
animations->run = (BrAnimation){
    .first_frame = {.texture = player, .position = {0, 48}, .size = {48, 48}},
    .frame_count = 8,
    .frame_time = 0.08f,
    .on_end = BR_ANIMATION_END_LOOP};

br_animator_play(animator, &animations->run);
```

`on_end` can also hold the last frame, or destroy the entity for effects that are
only shown once. Animations stop while the `BrApp` is paused. See
`include/borka_animation.h`.

### Adding a new game

1. Create `src/games/mygame` and add your source files there
2. Create `src/games/mygame.mk`:
```makefile
GAME_OUT = mygame
GAME_SRC = $(shell find src/games/mygame -name '*.c')
```
3. Create a `BrApp` and run the main loop. The engine draws each frame, moves
   and animates entities, limits the frame rate, reads the console and handles
   closing and resizing the window:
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
