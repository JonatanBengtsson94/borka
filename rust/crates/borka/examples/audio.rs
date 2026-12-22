//! Plays music, with a sound effect over it to show that they are mixed.

use borka::prelude::*;
use std::process::ExitCode;

const BOUNCE_INTERVAL: f64 = 1.5;
const PLAY_TIME: f64 = 20.0;

#[derive(rust_embed::Embed)]
#[folder = "../../../assets/audio/"]
#[exclude = "*.wav"]
struct Files;

#[derive(Resource)]
struct Assets {
    theme: Music,
    bounce: Sound,
}

impl LoadAssets for Assets {
    fn load(loader: &mut Loader) -> Result<Self, borka::Error> {
        Ok(Self {
            theme: loader.music("music/theme.flac")?,
            bounce: loader.sound("sfx/bounce.flac")?,
        })
    }
}

fn main() -> ExitCode {
    borka::run(app)
}

fn app() -> App {
    let mut app = App::new("Audio", uvec2(320, 180));
    app.load_assets::<Files, Assets>()
        .add_systems(Startup, |mut audio: ResMut<Audio>, assets: Res<Assets>| {
            audio.play_music(assets.theme, 0.35);
        })
        .add_systems(Update, bounce);
    app
}

fn bounce(
    time: Res<Time>,
    assets: Res<Assets>,
    mut sounds: MessageWriter<PlaySound>,
    mut exit: ResMut<Exit>,
    mut bounces: Local<u32>,
) {
    if time.elapsed() >= f64::from(*bounces + 1) * BOUNCE_INTERVAL {
        *bounces += 1;
        info!("Bounce at {:.1} seconds", time.elapsed());
        sounds.write(PlaySound {
            sound: assets.bounce,
            volume: 0.7,
        });
    }
    exit.0 = time.elapsed() >= PLAY_TIME;
}
