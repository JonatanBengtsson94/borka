use crate::ball::TRAIL_LENGTH;
use borka::prelude::*;
use rust_embed::Embed;
use std::sync::Arc;

#[derive(Embed)]
#[folder = "../../../assets/breakout/"]
// The sources of the FLAC files.
#[exclude = "*.wav"]
pub struct Files;

#[derive(Resource)]
pub struct Assets {
    pub font: Arc<Font>,
    pub background: Texture,
    pub ball: Texture,
    pub paddle: Texture,
    /// Largest, nearest the ball, first.
    pub trail: [TextureRegion; TRAIL_LENGTH],
    pub green_brick: BrickAssets,
    pub red_brick: BrickAssets,
    pub blue_brick: BrickAssets,

    /// The ball flattened after hitting something above or below it.
    pub ball_squash_vertical: Arc<Animation>,
    /// The ball narrowed after hitting something beside it.
    pub ball_squash_horizontal: Arc<Animation>,
    /// The paddle dipping down when hit, and springing back.
    pub paddle_recoil: Arc<Animation>,

    pub paddle_hit: Sound,
    pub wall_hit: Sound,
    pub brick_hit: Sound,
    pub menu_music: Music,
    pub level_music: Music,
}

pub struct BrickAssets {
    pub whole: TextureRegion,
    pub breaking: Arc<Animation>,
}

impl LoadAssets for Assets {
    fn load(loader: &mut Loader) -> Result<Self, borka::Error> {
        let ball = loader.texture("textures/ball.png")?;
        let squash = loader.texture("textures/ball_squash.png")?;
        let paddle = loader.texture("textures/paddle.png")?;
        let trail = loader.texture("textures/trail.png")?;
        let bricks = loader.texture("textures/bricks.png")?;

        // The offsets keep each frame centred on the ball's 8x8 collider.
        let vertical = [
            (squash.region(uvec2(0, 0), uvec2(10, 6)), ivec2(-1, 1)),
            (squash.region(uvec2(10, 0), uvec2(9, 7)), ivec2(-1, 1)),
            (ball.into(), ivec2(0, 0)),
        ];
        let horizontal = [
            (squash.region(uvec2(20, 0), uvec2(6, 10)), ivec2(1, -1)),
            (squash.region(uvec2(30, 0), uvec2(7, 9)), ivec2(1, -1)),
            (ball.into(), ivec2(0, 0)),
        ];
        let recoil = [2, 1, 0].map(|dip| (paddle.into(), ivec2(0, dip)));

        Ok(Self {
            font: loader.font(
                "fonts/font_atlas.png",
                uvec2(8, 8),
                uvec2(2, 2),
                "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789",
            )?,
            background: loader.texture("textures/background.png")?,
            ball,
            paddle,
            trail: [
                trail.region(uvec2(0, 0), uvec2(4, 4)),
                trail.region(uvec2(8, 0), uvec2(2, 2)),
                trail.region(uvec2(16, 0), uvec2(1, 1)),
            ],
            green_brick: load_brick(bricks, 0),
            red_brick: load_brick(bricks, 1),
            blue_brick: load_brick(bricks, 2),
            ball_squash_vertical: bounce_animation(vertical),
            ball_squash_horizontal: bounce_animation(horizontal),
            paddle_recoil: bounce_animation(recoil),
            paddle_hit: loader.sound("sfx/paddle.flac")?,
            wall_hit: loader.sound("sfx/wall.flac")?,
            brick_hit: loader.sound("sfx/brick.flac")?,
            menu_music: loader.music("music/background.flac")?,
            level_music: loader.music("music/gameplay.flac")?,
        })
    }
}

fn load_brick(atlas: Texture, row: u32) -> BrickAssets {
    let size = uvec2(16, 8);
    let whole = atlas.region(uvec2(0, row * size.y), size);
    BrickAssets {
        whole,
        breaking: Animation::from_strip(whole, 3, IVec2::ZERO, 0.05, AnimationEnd::Despawn),
    }
}

fn bounce_animation(frames: [(TextureRegion, IVec2); 3]) -> Arc<Animation> {
    let frames = frames.map(|(region, offset)| Frame { region, offset });
    Animation::new(frames.into(), 0.04, AnimationEnd::Hold)
}
