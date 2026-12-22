//! Borka is a small 2D game engine.
//!
//! It draws pixel art at a fixed resolution and scales it up to the window,
//! plays sound, reads the keyboard and has a console for changing things while
//! the game runs. Game logic is written as [`bevy_ecs`] systems.
//!
//! A game builds an [`App`] and hands it to [`run()`]:
//!
//! ```no_run
//! use borka::prelude::*;
//! use std::process::ExitCode;
//!
//! fn app() -> App {
//!     let mut app = App::new("Hello", uvec2(320, 180));
//!     app.add_systems(Draw, draw);
//!     app
//! }
//!
//! fn draw(mut queue: ResMut<DrawQueue>) {
//!     queue.rectangle_filled(0, ivec2(16, 16), uvec2(48, 48), Color::WHITE);
//! }
//!
//! fn main() -> ExitCode {
//!     borka::run(app)
//! }
//! ```
//!
//! An [`App`] needs neither a window nor a GPU to run, so a whole game can be
//! tested by calling [`App::start`] and [`App::step`].

#![warn(missing_docs)]

mod animation;
mod app;
mod assets;
mod audio;
mod color;
mod console;
mod error;
mod font;
mod input;
mod logger;
mod physics;
mod render;
mod scene;
mod sprite;
mod texture;
mod time;
mod window;

pub use animation::{Animation, AnimationEnd, Animator, Frame};
pub use app::{App, Draw, Exit, PostUpdate, Startup, Update};
pub use assets::{LoadAssets, Loader};
pub use audio::{Audio, Music, PlaySound, Sound};
pub use color::Color;
pub use console::{CommandResult, Var, VarValue, Vars};
pub use error::Error;
pub use font::Font;
pub use input::Input;
pub use physics::{Aabb, Velocity, movement};
pub use render::{DrawQueue, Renderer};
pub use scene::{DespawnOnSceneChange, OnEnter, Scene, Scenes, in_scene};
pub use sprite::{Position, Sprite, Text};
pub use texture::{Texture, TextureRegion, Textures};
pub use time::Time;
pub use window::run;

pub use bevy_ecs;
pub use glam;
pub use image::RgbaImage;
pub use rust_embed;
pub use winit::keyboard::KeyCode;

/// Everything a game normally needs, including the `bevy_ecs` prelude.
pub mod prelude {
    pub use crate::{
        Aabb, Animation, AnimationEnd, Animator, App, Audio, Color, CommandResult,
        DespawnOnSceneChange, Draw, DrawQueue, Exit, Font, Frame, Input, KeyCode, LoadAssets,
        Loader, Music, OnEnter, PlaySound, Position, PostUpdate, Scene, Scenes, Sound, Sprite,
        Startup, Text, Texture, TextureRegion, Time, Update, Var, Vars, Velocity, in_scene,
        movement,
    };
    pub use bevy_ecs::prelude::*;
    pub use glam::{IVec2, UVec2, Vec2, ivec2, uvec2, vec2};
    pub use log::{debug, error, info, trace, warn};
}
