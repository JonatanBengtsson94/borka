use crate::{Texture, TextureRegion};
use glam::{IVec2, UVec2, ivec2, uvec2};
use std::collections::HashMap;

/// A bitmap font, where every character is equally large.
///
/// Load one with [`Loader::font`](crate::Loader::font).
#[derive(Debug)]
pub struct Font {
    glyphs: HashMap<char, TextureRegion>,
    advance: IVec2,
    spacing: IVec2,
}

impl Font {
    /// Creates a font from an atlas of equally sized glyphs, without padding
    /// between them. The characters are given in atlas order: left to right,
    /// row by row.
    ///
    /// Returns the number of glyphs in the atlas as an error if there are more
    /// characters than that.
    ///
    /// # Panics
    ///
    /// If the glyph size is zero.
    pub fn new(
        atlas: Texture,
        glyph_size: UVec2,
        spacing: UVec2,
        characters: &str,
    ) -> Result<Self, usize> {
        assert!(glyph_size.cmpgt(UVec2::ZERO).all(), "glyphs have no size");

        let grid = atlas.size() / glyph_size;
        let capacity = (grid.x * grid.y) as usize;
        if characters.chars().count() > capacity {
            return Err(capacity);
        }

        let glyphs = characters
            .chars()
            .zip(0u32..)
            .map(|(character, index)| {
                let cell = uvec2(index % grid.x, index / grid.x);
                (character, atlas.region(cell * glyph_size, glyph_size))
            })
            .collect();
        Ok(Self {
            glyphs,
            advance: (glyph_size + spacing).as_ivec2(),
            spacing: spacing.as_ivec2(),
        })
    }

    /// Width in pixels of a line of text. There is no spacing after the last
    /// character.
    pub fn text_width(&self, text: &str) -> i32 {
        let characters = text.chars().count() as i32;
        (characters * self.advance.x - self.spacing.x).max(0)
    }

    /// Height in pixels of a line of text.
    pub fn text_height(&self) -> i32 {
        self.advance.y - self.spacing.y
    }

    /// Where each glyph of a line of text goes, relative to its top left
    /// corner. Characters the font lacks are left blank.
    pub(crate) fn layout(&self, text: &str) -> impl Iterator<Item = (IVec2, TextureRegion)> {
        text.chars().zip(0i32..).filter_map(|(character, index)| {
            let glyph = self.glyphs.get(&character)?;
            Some((ivec2(index * self.advance.x, 0), *glyph))
        })
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::Textures;
    use image::RgbaImage;

    fn atlas() -> Texture {
        Textures::default().add(RgbaImage::new(16, 16))
    }

    #[test]
    fn measures_text() {
        let font = Font::new(atlas(), uvec2(8, 8), uvec2(2, 2), "ABCD").unwrap();
        assert_eq!(font.text_width(""), 0);
        assert_eq!(font.text_width("A"), 8);
        assert_eq!(font.text_width("A B"), 28);
        assert_eq!(font.text_height(), 8);
    }

    #[test]
    fn lays_out_glyphs_and_skips_missing_ones() {
        let font = Font::new(atlas(), uvec2(8, 8), uvec2(2, 2), "ABCD").unwrap();
        let glyphs: Vec<_> = font.layout("A D").collect();
        assert_eq!(glyphs.len(), 2);
        assert_eq!(
            glyphs[0],
            (ivec2(0, 0), atlas().region(uvec2(0, 0), uvec2(8, 8)))
        );
        assert_eq!(
            glyphs[1],
            (ivec2(20, 0), atlas().region(uvec2(8, 8), uvec2(8, 8)))
        );
    }

    #[test]
    fn needs_a_glyph_for_every_character() {
        assert_eq!(
            Font::new(atlas(), uvec2(8, 8), UVec2::ZERO, "ABCDE").unwrap_err(),
            4
        );
    }
}
