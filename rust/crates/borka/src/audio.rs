use bevy_ecs::prelude::*;
use kira::sound::FromFileError;
use kira::sound::static_sound::StaticSoundData;
use kira::sound::streaming::{StreamingSoundData, StreamingSoundHandle};
use kira::{AudioManager, AudioManagerSettings, Decibels, DefaultBackend, Tween};
use std::borrow::Cow;
use std::io::Cursor;
use std::sync::Arc;

/// A loaded sound effect. Play it by sending a [`PlaySound`] message.
#[derive(Clone, Copy, Debug, PartialEq, Eq, Hash)]
pub struct Sound(usize);

/// A loaded music track. Play it with [`Audio::play_music`].
#[derive(Clone, Copy, Debug, PartialEq, Eq, Hash)]
pub struct Music(usize);

/// Message that plays a sound effect.
///
/// It is a message, and not a function on [`Audio`], so that systems playing
/// sounds can run at the same time, and tests can see what was played.
#[derive(Message, Clone, Copy, Debug, PartialEq)]
pub struct PlaySound {
    /// The sound to play.
    pub sound: Sound,
    /// How loud, where 0 is silent and 1 is as loud as the file.
    pub volume: f32,
}

/// Plays music and sound effects.
///
/// Without an audio device the game runs as normal, but silently.
#[derive(Resource, Default)]
pub struct Audio {
    manager: Option<AudioManager<DefaultBackend>>,
    sounds: Vec<StaticSoundData>,
    music: Vec<Arc<[u8]>>,
    current: Option<Music>,
    playing: Option<StreamingSoundHandle<FromFileError>>,
}

impl Audio {
    /// Loops a music track, replacing the one playing. Does nothing if it is
    /// already playing, so that scenes can share a track without restarting it.
    ///
    /// A volume of 0 is silent and 1 is as loud as the file.
    pub fn play_music(&mut self, music: Music, volume: f32) {
        if self.current == Some(music) {
            return;
        }
        self.stop_music();
        log::debug!("Playing {music:?} at volume {volume}");
        self.current = Some(music);

        let Some(manager) = &mut self.manager else {
            return;
        };
        let data = StreamingSoundData::from_cursor(Cursor::new(self.music[music.0].clone()))
            .expect("the track was decoded once when it was loaded")
            .loop_region(0.0..)
            .volume(to_decibels(volume));
        match manager.play(data) {
            Ok(handle) => self.playing = Some(handle),
            Err(error) => log::warn!("Could not play {music:?}: {error}"),
        }
    }

    /// Stops the music.
    pub fn stop_music(&mut self) {
        self.current = None;
        if let Some(mut handle) = self.playing.take() {
            handle.stop(Tween::default());
        }
    }

    /// The music track that is playing.
    pub fn current_music(&self) -> Option<Music> {
        self.current
    }

    pub(crate) fn open_device(&mut self) {
        match AudioManager::new(AudioManagerSettings::default()) {
            Ok(manager) => self.manager = Some(manager),
            Err(error) => log::warn!("No audio device, the game will be silent: {error}"),
        }
    }

    pub(crate) fn add_sound(&mut self, bytes: Cow<'static, [u8]>) -> Result<Sound, FromFileError> {
        self.sounds
            .push(StaticSoundData::from_cursor(Cursor::new(bytes))?);
        Ok(Sound(self.sounds.len() - 1))
    }

    pub(crate) fn add_music(&mut self, bytes: Cow<'static, [u8]>) -> Result<Music, FromFileError> {
        let bytes: Arc<[u8]> = bytes.into();
        StreamingSoundData::from_cursor(Cursor::new(bytes.clone()))?;
        self.music.push(bytes);
        Ok(Music(self.music.len() - 1))
    }

    fn play(&mut self, message: &PlaySound) {
        log::trace!("Playing {:?} at volume {}", message.sound, message.volume);
        let Some(manager) = &mut self.manager else {
            return;
        };
        let data = self.sounds[message.sound.0].volume(to_decibels(message.volume));
        if let Err(error) = manager.play(data) {
            log::warn!("Could not play {:?}: {error}", message.sound);
        }
    }
}

fn to_decibels(volume: f32) -> Decibels {
    assert!(volume >= 0.0, "volume cannot be negative");
    Decibels((20.0 * volume.log10()).max(Decibels::SILENCE.0))
}

pub(crate) fn play_sounds(mut audio: ResMut<Audio>, mut messages: MessageReader<PlaySound>) {
    for message in messages.read() {
        audio.play(message);
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn converts_volume_to_decibels() {
        assert_eq!(to_decibels(1.0), Decibels::IDENTITY);
        assert_eq!(to_decibels(0.0), Decibels::SILENCE);
        assert!((to_decibels(0.5).0 + 6.02).abs() < 0.01);
    }

    #[test]
    fn rejects_files_that_are_not_audio() {
        let mut audio = Audio::default();
        assert!(audio.add_sound(Cow::Borrowed(b"not audio")).is_err());
        assert!(audio.add_music(Cow::Borrowed(b"not audio")).is_err());
    }
}
