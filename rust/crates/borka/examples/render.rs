//! Draws one of everything the renderer can draw.

use borka::prelude::*;
use std::process::ExitCode;
use std::sync::Arc;

#[derive(rust_embed::Embed)]
#[folder = "../../../assets/render/"]
struct Files;

#[derive(Resource)]
struct Assets {
    ball: Texture,
    paddle: Texture,
    red_brick: TextureRegion,
    font: Arc<Font>,
}

impl LoadAssets for Assets {
    fn load(loader: &mut Loader) -> Result<Self, borka::Error> {
        let bricks = loader.texture("textures/bricks.png")?;
        Ok(Self {
            ball: loader.texture("textures/ball.png")?,
            paddle: loader.texture("textures/paddle.png")?,
            red_brick: bricks.region(uvec2(0, 8), uvec2(16, 8)),
            font: loader.font(
                "fonts/font_atlas.png",
                uvec2(8, 8),
                uvec2(2, 2),
                "ABCDEFGHIJKLMNOPQRSTUVWXYZ",
            )?,
        })
    }
}

fn main() -> ExitCode {
    borka::run(app)
}

fn app() -> App {
    let mut app = App::new("Render", uvec2(320, 180));
    app.load_assets::<Files, Assets>().add_systems(Draw, draw);
    app
}

fn draw(mut queue: ResMut<DrawQueue>, assets: Res<Assets>) {
    queue.rectangle_filled(0, ivec2(16, 16), uvec2(48, 48), Color::WHITE);
    queue.rectangle_outlined(0, ivec2(80, 16), uvec2(48, 48), Color::rgb(255, 0, 0));
    queue.texture(0, ivec2(144, 16), assets.ball, false);
    queue.texture(0, ivec2(160, 40), assets.paddle, false);
    queue.texture(0, ivec2(192, 16), assets.red_brick, false);
    queue.text(0, ivec2(16, 100), &assets.font, "BORKA SHAPES");
}
