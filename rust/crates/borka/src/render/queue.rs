use crate::{Color, Font, TextureRegion};
use bevy_ecs::prelude::*;
use glam::{IVec2, UVec2, ivec2, uvec2};
use std::collections::HashMap;

/// Collects what to draw this frame.
///
/// Draw to it in the [`Draw`](crate::Draw) schedule. Nothing is drawn straight
/// away: everything is sorted by layer first, with lower layers further back.
/// Within a layer, what was added last ends up in front. The queue is emptied
/// every frame.
///
/// Positions are in pixels from the top left corner of the screen.
#[derive(Resource)]
pub struct DrawQueue {
    clear_color: Color,
    quads: Vec<Quad>,
    layer_offsets: HashMap<i32, IVec2>,
}

/// Everything is drawn as rectangles, textured or not.
#[derive(Clone, Copy, Debug, PartialEq)]
pub(crate) struct Quad {
    pub layer: i32,
    pub position: IVec2,
    pub size: UVec2,
    pub region: Option<TextureRegion>,
    pub color: Color,
    pub flip_x: bool,
}

impl Default for DrawQueue {
    fn default() -> Self {
        Self {
            clear_color: Color::BLACK,
            quads: Vec::new(),
            layer_offsets: HashMap::new(),
        }
    }
}

impl DrawQueue {
    /// Sets the color behind everything. Stays until it is changed.
    pub fn set_clear_color(&mut self, color: Color) {
        self.clear_color = color;
    }

    /// Moves everything on a layer, for example with a camera. Stays until it
    /// is changed.
    pub fn set_layer_offset(&mut self, layer: i32, offset: IVec2) {
        self.layer_offsets.insert(layer, offset);
    }

    /// Draws a filled rectangle.
    pub fn rectangle_filled(&mut self, layer: i32, position: IVec2, size: UVec2, color: Color) {
        self.quads.push(Quad {
            layer,
            position,
            size,
            region: None,
            color,
            flip_x: false,
        });
    }

    /// Draws the one pixel wide outline of a rectangle, inside its size.
    pub fn rectangle_outlined(&mut self, layer: i32, position: IVec2, size: UVec2, color: Color) {
        if size.cmple(uvec2(2, 2)).any() {
            self.rectangle_filled(layer, position, size, color);
            return;
        }
        // The sides stop short of the corners, which would otherwise be drawn
        // twice and stand out with a transparent color.
        let UVec2 {
            x: width,
            y: height,
        } = size;
        let far = size.as_ivec2() - IVec2::ONE;
        let sides = [
            (ivec2(0, 0), uvec2(width, 1)),
            (ivec2(0, far.y), uvec2(width, 1)),
            (ivec2(0, 1), uvec2(1, height - 2)),
            (ivec2(far.x, 1), uvec2(1, height - 2)),
        ];
        for (offset, size) in sides {
            self.rectangle_filled(layer, position + offset, size, color);
        }
    }

    /// Draws a texture or a part of one, optionally mirrored left to right.
    pub fn texture(
        &mut self,
        layer: i32,
        position: IVec2,
        region: impl Into<TextureRegion>,
        flip_x: bool,
    ) {
        let region = region.into();
        self.quads.push(Quad {
            layer,
            position,
            size: region.size,
            region: Some(region),
            color: Color::WHITE,
            flip_x,
        });
    }

    /// Draws a line of text. Characters the font lacks are left blank.
    pub fn text(&mut self, layer: i32, position: IVec2, font: &Font, text: &str) {
        for (offset, glyph) in font.layout(text) {
            self.texture(layer, position + offset, glyph, false);
        }
    }

    pub(crate) fn clear(&mut self) {
        self.quads.clear();
    }

    pub(crate) fn clear_color(&self) -> Color {
        self.clear_color
    }

    /// What to draw, back to front and with the layer offsets added.
    pub(crate) fn sorted(&self) -> Vec<Quad> {
        let mut quads = self.quads.clone();
        for quad in &mut quads {
            if let Some(&offset) = self.layer_offsets.get(&quad.layer) {
                quad.position += offset;
            }
        }
        // Keeps the order within each layer, since the sort is stable.
        quads.sort_by_key(|quad| quad.layer);
        quads
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    fn positions(queue: &DrawQueue) -> Vec<IVec2> {
        queue.sorted().iter().map(|quad| quad.position).collect()
    }

    #[test]
    fn sorts_by_layer_and_keeps_the_order_within_one() {
        let mut queue = DrawQueue::default();
        for (layer, x) in [(1, 0), (0, 1), (1, 2), (-1, 3), (0, 4)] {
            queue.rectangle_filled(layer, ivec2(x, 0), UVec2::ONE, Color::WHITE);
        }
        let order: Vec<_> = positions(&queue)
            .iter()
            .map(|position| position.x)
            .collect();
        assert_eq!(order, [3, 1, 4, 0, 2]);
    }

    #[test]
    fn an_offset_moves_only_its_layer_and_outlives_the_frame() {
        let mut queue = DrawQueue::default();
        queue.set_layer_offset(1, ivec2(5, -5));
        queue.clear();
        queue.rectangle_filled(0, IVec2::ZERO, UVec2::ONE, Color::WHITE);
        queue.rectangle_filled(1, IVec2::ZERO, UVec2::ONE, Color::WHITE);
        assert_eq!(positions(&queue), [ivec2(0, 0), ivec2(5, -5)]);
    }

    #[test]
    fn an_outline_covers_every_edge_pixel_once() {
        for size in [uvec2(1, 1), uvec2(2, 5), uvec2(3, 3), uvec2(6, 4)] {
            let mut queue = DrawQueue::default();
            queue.rectangle_outlined(0, IVec2::ZERO, size, Color::WHITE);

            let mut covered = HashMap::new();
            for quad in queue.sorted() {
                for y in 0..quad.size.y as i32 {
                    for x in 0..quad.size.x as i32 {
                        *covered.entry(quad.position + ivec2(x, y)).or_insert(0) += 1;
                    }
                }
            }
            for y in 0..size.y as i32 {
                for x in 0..size.x as i32 {
                    let edge = x == 0 || y == 0 || x == size.x as i32 - 1 || y == size.y as i32 - 1;
                    let count = covered.get(&ivec2(x, y)).copied().unwrap_or(0);
                    assert_eq!(count, i32::from(edge), "pixel ({x}, {y}) of {size}");
                }
            }
        }
    }
}
