use crate::Assets;
use crate::assets::BrickAssets;
use crate::collision::{Collider, Surface};
use crate::constants::layer;
use borka::prelude::*;

const COLUMNS: u32 = 17;
const ROWS: [Brick; 4] = [Brick::Red, Brick::Blue, Brick::Green, Brick::Green];
const PADDING: u32 = 2;
const ORIGIN: Vec2 = vec2(8.0, 32.0);

#[derive(Component, Clone, Copy, Debug, PartialEq, Eq)]
pub enum Brick {
    Green,
    Red,
    Blue,
}

impl Brick {
    fn assets(self, assets: &Assets) -> &BrickAssets {
        match self {
            Self::Green => &assets.green_brick,
            Self::Red => &assets.red_brick,
            Self::Blue => &assets.blue_brick,
        }
    }
}

pub fn spawn(mut commands: Commands, assets: Res<Assets>) {
    for (brick, row) in ROWS.into_iter().zip(0..) {
        let region = brick.assets(&assets).whole;
        for column in 0..COLUMNS {
            let cell = uvec2(column, row) * (region.size() + PADDING);
            commands.spawn((
                brick,
                Position(ORIGIN + cell.as_vec2()),
                Collider {
                    size: region.size().as_vec2(),
                    surface: Surface::Brick,
                },
                Sprite::new(region, layer::WORLD),
            ));
        }
    }
    debug!("Spawned {} bricks", ROWS.len() as u32 * COLUMNS);
}

/// Replaces a brick with an animation of it breaking.
pub fn smash(
    commands: &mut Commands,
    assets: &Assets,
    entity: Entity,
    brick: Brick,
    position: Vec2,
) {
    let breaking = &brick.assets(assets).breaking;
    commands.entity(entity).despawn();
    commands.spawn((
        Position(position),
        Sprite::new(breaking.first().region, layer::WORLD),
        Animator::new(breaking),
    ));
}
