use crate::constants::{GAME_SIZE, layer};
use crate::{Assets, SceneId};
use borka::prelude::*;

pub fn spawn(mut commands: Commands, assets: Res<Assets>) {
    let prompt = "PRESS ANY KEY TO START";
    let size = ivec2(assets.font.text_width(prompt), assets.font.text_height());
    let position = (GAME_SIZE.as_ivec2() - size) / 2;
    commands.spawn((
        Position(position.as_vec2()),
        Text::new(prompt, &assets.font, layer::UI),
    ));
}

pub fn start_game(input: Res<Input>, mut scenes: ResMut<Scenes<SceneId>>) {
    if input.any_just_pressed() {
        debug!("Key pressed in main menu, starting game");
        scenes.load(SceneId::Sandbox);
    }
}
