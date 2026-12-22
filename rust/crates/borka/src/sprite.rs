use crate::{DespawnOnSceneChange, DrawQueue, Font, TextureRegion};
use bevy_ecs::prelude::*;
use glam::{IVec2, Vec2};
use std::sync::Arc;

/// Where an entity is, in pixels from the top left corner of the world.
///
/// Anything with a position belongs to the current scene, and is despawned when
/// the scene changes. See [`DespawnOnSceneChange`].
#[derive(Component, Clone, Copy, Debug, Default, PartialEq)]
#[require(DespawnOnSceneChange)]
pub struct Position(pub Vec2);

impl Position {
    /// Creates a position.
    pub const fn new(x: f32, y: f32) -> Self {
        Self(Vec2::new(x, y))
    }

    /// The pixel the position is in.
    pub fn pixel(&self) -> IVec2 {
        self.0.floor().as_ivec2()
    }
}

/// Draws a texture region at the entity's [`Position`].
#[derive(Component, Clone, Debug)]
#[require(Position)]
pub struct Sprite {
    /// What to draw.
    pub region: TextureRegion,
    /// Draw order, where lower layers are drawn first.
    pub layer: i32,
    /// How far from the position to draw it.
    pub offset: IVec2,
    /// Whether to mirror it left to right.
    pub flip_x: bool,
}

impl Sprite {
    /// Creates a sprite that is drawn right at the position.
    pub fn new(region: impl Into<TextureRegion>, layer: i32) -> Self {
        Self {
            region: region.into(),
            layer,
            offset: IVec2::ZERO,
            flip_x: false,
        }
    }
}

/// Draws a line of text at the entity's [`Position`].
#[derive(Component, Clone, Debug)]
#[require(Position)]
pub struct Text {
    /// What to write.
    pub content: String,
    /// Font to write it with.
    pub font: Arc<Font>,
    /// Draw order, where lower layers are drawn first.
    pub layer: i32,
}

impl Text {
    /// Creates a line of text.
    pub fn new(content: impl Into<String>, font: &Arc<Font>, layer: i32) -> Self {
        Self {
            content: content.into(),
            font: font.clone(),
            layer,
        }
    }
}

pub(crate) fn draw_sprites(mut queue: ResMut<DrawQueue>, sprites: Query<(&Position, &Sprite)>) {
    for (position, sprite) in &sprites {
        queue.texture(
            sprite.layer,
            position.pixel() + sprite.offset,
            sprite.region,
            sprite.flip_x,
        );
    }
}

pub(crate) fn draw_texts(mut queue: ResMut<DrawQueue>, texts: Query<(&Position, &Text)>) {
    for (position, text) in &texts {
        queue.text(text.layer, position.pixel(), &text.font, &text.content);
    }
}
