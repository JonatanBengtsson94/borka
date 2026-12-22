mod assets;
mod constants;
mod levels;
mod menu;
mod physics;
mod player;
mod tile_grid;
mod variables;

pub use assets::Assets;
pub use physics::Body;
pub use player::Player;
pub use tile_grid::{Tile, TileGrid};

use assets::Files;
use borka::prelude::*;

#[derive(Clone, Copy, Debug, PartialEq, Eq, Hash)]
pub enum SceneId {
    MainMenu,
    Sandbox,
}

impl Scene for SceneId {
    const ALL: &'static [Self] = &[Self::MainMenu, Self::Sandbox];

    fn name(self) -> &'static str {
        match self {
            Self::MainMenu => "main_menu",
            Self::Sandbox => "sandbox",
        }
    }
}

pub fn app() -> App {
    let mut app = App::new("Platformer", constants::GAME_SIZE);
    variables::add(&mut app);
    app.load_assets::<Files, Assets>()
        .add_scenes(SceneId::MainMenu)
        .add_systems(OnEnter(SceneId::MainMenu), menu::spawn)
        .add_systems(
            OnEnter(SceneId::Sandbox),
            (player::spawn, levels::spawn_sandbox).chain(),
        )
        .add_systems(Update, menu::start_game.run_if(in_scene(SceneId::MainMenu)))
        .add_systems(
            Update,
            (
                player::act,
                physics::gravity,
                movement,
                physics::collide_with_tiles,
                player::select_animation,
            )
                .chain()
                .run_if(in_scene(SceneId::Sandbox)),
        )
        .add_systems(Draw, tile_grid::draw);
    app
}
