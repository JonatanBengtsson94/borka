use crate::audio::{Audio, Music, Sound};
use crate::{Error, Font, Texture, Textures};
use bevy_ecs::prelude::*;
use glam::UVec2;
use rust_embed::RustEmbed;
use std::borrow::Cow;
use std::sync::Arc;

/// The textures, fonts and sounds of a game, loaded before it starts.
///
/// Add them with [`App::load_assets`](crate::App::load_assets), and systems can
/// then use them as a resource.
pub trait LoadAssets: Resource + Sized {
    /// Loads everything. The game does not start if this fails.
    fn load(loader: &mut Loader) -> Result<Self, Error>;
}

/// Loads files for [`LoadAssets`]. Paths are relative to the asset folder.
pub struct Loader<'a> {
    read: fn(&str) -> Option<Cow<'static, [u8]>>,
    textures: &'a mut Textures,
    audio: &'a mut Audio,
}

impl Loader<'_> {
    /// Loads a PNG. Any color type and bit depth is converted to 8-bit RGBA.
    pub fn texture(&mut self, path: &str) -> Result<Texture, Error> {
        let bytes = self.bytes(path)?;
        let image = image::load_from_memory(&bytes).map_err(|source| Error::Image {
            path: path.into(),
            source,
        })?;
        Ok(self.textures.add(image.into_rgba8()))
    }

    /// Loads a font from an atlas. See [`Font::new`] for how the atlas is laid
    /// out.
    pub fn font(
        &mut self,
        path: &str,
        glyph_size: UVec2,
        spacing: UVec2,
        characters: &str,
    ) -> Result<Arc<Font>, Error> {
        let atlas = self.texture(path)?;
        match Font::new(atlas, glyph_size, spacing, characters) {
            Ok(font) => Ok(Arc::new(font)),
            Err(glyphs) => Err(Error::FontTooSmall {
                path: path.into(),
                characters: characters.chars().count(),
                glyphs,
            }),
        }
    }

    /// Loads a FLAC or WAV as a sound effect. It is decoded right away, so
    /// that it plays without delay.
    pub fn sound(&mut self, path: &str) -> Result<Sound, Error> {
        let bytes = self.bytes(path)?;
        self.audio.add_sound(bytes).map_err(|source| Error::Audio {
            path: path.into(),
            source,
        })
    }

    /// Loads a FLAC or WAV as music. It is decoded while it plays, since a long
    /// track takes a lot of time and memory to decode up front.
    pub fn music(&mut self, path: &str) -> Result<Music, Error> {
        let bytes = self.bytes(path)?;
        self.audio.add_music(bytes).map_err(|source| Error::Audio {
            path: path.into(),
            source,
        })
    }

    /// Reads a file as it is.
    pub fn bytes(&mut self, path: &str) -> Result<Cow<'static, [u8]>, Error> {
        let bytes = (self.read)(path).ok_or_else(|| Error::AssetMissing(path.into()))?;
        log::debug!("Read asset \"{path}\", {} bytes", bytes.len());
        Ok(bytes)
    }
}

pub(crate) fn load<Files: RustEmbed, Assets: LoadAssets>(world: &mut World) -> Result<(), Error> {
    let assets = world.resource_scope(|world, mut textures: Mut<Textures>| {
        let mut audio = world.resource_mut::<Audio>();
        Assets::load(&mut Loader {
            read: |path| Files::get(path).map(|file| file.data),
            textures: &mut textures,
            audio: &mut audio,
        })
    })?;
    world.insert_resource(assets);
    Ok(())
}
