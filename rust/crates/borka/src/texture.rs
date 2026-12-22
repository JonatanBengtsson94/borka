use bevy_ecs::prelude::*;
use glam::UVec2;
use image::RgbaImage;

/// A loaded image. Cheap to copy, since the pixels are kept in [`Textures`].
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct Texture {
    pub(crate) id: usize,
    size: UVec2,
}

impl Texture {
    /// Width and height in pixels.
    pub fn size(&self) -> UVec2 {
        self.size
    }

    /// A part of the texture.
    ///
    /// # Panics
    ///
    /// If the region is outside the texture.
    pub fn region(self, position: UVec2, size: UVec2) -> TextureRegion {
        assert!(
            (position + size).cmple(self.size).all(),
            "region at {position} of size {size} is outside a texture of size {}",
            self.size
        );
        TextureRegion {
            texture: self,
            position,
            size,
        }
    }
}

impl From<Texture> for TextureRegion {
    fn from(texture: Texture) -> Self {
        texture.region(UVec2::ZERO, texture.size)
    }
}

/// A part of a texture, such as one sprite in a sprite sheet.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub struct TextureRegion {
    pub(crate) texture: Texture,
    pub(crate) position: UVec2,
    pub(crate) size: UVec2,
}

impl TextureRegion {
    /// Width and height in pixels.
    pub fn size(&self) -> UVec2 {
        self.size
    }

    /// The region of the same size a number of steps to the right, for sprite
    /// sheets where the frames follow each other.
    ///
    /// # Panics
    ///
    /// If that region is outside the texture.
    pub fn step_right(self, steps: u32) -> Self {
        let position = self.position + UVec2::new(steps * self.size.x, 0);
        self.texture.region(position, self.size)
    }
}

/// Owns the pixels of every loaded texture.
#[derive(Resource, Default)]
pub struct Textures {
    images: Vec<RgbaImage>,
}

impl Textures {
    /// Adds an image, and returns the texture to draw it with.
    pub fn add(&mut self, image: RgbaImage) -> Texture {
        let texture = Texture {
            id: self.images.len(),
            size: image.dimensions().into(),
        };
        log::debug!("Added texture {} of size {}", texture.id, texture.size);
        self.images.push(image);
        texture
    }

    pub(crate) fn images(&self) -> &[RgbaImage] {
        &self.images
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use glam::uvec2;

    fn texture() -> Texture {
        Textures::default().add(RgbaImage::new(32, 16))
    }

    #[test]
    fn steps_through_a_sprite_sheet() {
        let first = texture().region(uvec2(0, 8), uvec2(8, 8));
        assert_eq!(first.step_right(0), first);
        assert_eq!(first.step_right(3).position, uvec2(24, 8));
    }

    #[test]
    #[should_panic(expected = "outside a texture")]
    fn a_region_must_fit() {
        texture().region(uvec2(0, 8), uvec2(8, 8)).step_right(4);
    }
}
