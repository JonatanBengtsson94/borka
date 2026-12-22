use borka::prelude::*;
use rust_embed::Embed;
use std::sync::Arc;

#[derive(Embed)]
#[folder = "../../../assets/platformer/"]
#[exclude = "*placeholder_player.png"]
pub struct Files;

#[derive(Resource)]
pub struct Assets {
    pub font: Arc<Font>,
    pub ground: Texture,
    pub deathzone: Texture,
    pub player: PlayerAnimations,
}

pub struct PlayerAnimations {
    pub idle: Arc<Animation>,
    pub run: Arc<Animation>,
    pub jump: Arc<Animation>,
    pub fall: Arc<Animation>,
}

impl LoadAssets for Assets {
    fn load(loader: &mut Loader) -> Result<Self, borka::Error> {
        Ok(Self {
            font: loader.font(
                "fonts/font_atlas.png",
                uvec2(8, 8),
                uvec2(2, 2),
                "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789",
            )?,
            ground: loader.texture("textures/ground_placeholder.png")?,
            deathzone: loader.texture("textures/deathzone_placeholder.png")?,
            player: load_player(loader.texture("textures/player.png")?),
        })
    }
}

fn load_player(sheet: Texture) -> PlayerAnimations {
    const FRAME_SIZE: u32 = 48;
    // The character stands at the bottom centre of its sprite sheet cell.
    const OFFSET: IVec2 = ivec2(-16, -16);

    let animation = |row, count, frame_time, end| {
        let first = sheet.region(uvec2(0, row * FRAME_SIZE), UVec2::splat(FRAME_SIZE));
        Animation::from_strip(first, count, OFFSET, frame_time, end)
    };
    PlayerAnimations {
        idle: animation(0, 6, 0.15, AnimationEnd::Loop),
        run: animation(1, 8, 0.08, AnimationEnd::Loop),
        jump: animation(3, 4, 0.08, AnimationEnd::Hold),
        fall: animation(4, 4, 0.1, AnimationEnd::Hold),
    }
}
