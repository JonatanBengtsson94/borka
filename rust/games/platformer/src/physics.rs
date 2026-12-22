use crate::constants::TILE_SIZE;
use crate::variables::{GRAVITY, MAX_FALL_SPEED};
use crate::{Tile, TileGrid};
use borka::prelude::*;

/// Falls, and collides with tiles.
#[derive(Component, Debug)]
#[require(Velocity)]
pub struct Body {
    /// Size of the collision box, whose top left corner is at the entity's
    /// position.
    pub size: Vec2,
    pub grounded: bool,
}

pub fn gravity(time: Res<Time>, vars: Res<Vars>, mut bodies: Query<(&mut Velocity, &mut Body)>) {
    for (mut velocity, mut body) in &mut bodies {
        // Collision sets it again if the entity is still standing on something.
        body.grounded = false;

        let speed = velocity.0.y + vars.get(&GRAVITY) * time.delta();
        velocity.0.y = speed.min(vars.get(&MAX_FALL_SPEED));
    }
}

pub fn collide_with_tiles(
    mut bodies: Query<(Entity, &mut Position, &mut Velocity, &mut Body), Without<TileGrid>>,
    grids: Query<(&Position, &TileGrid)>,
) {
    for (entity, mut position, mut velocity, mut body) in &mut bodies {
        for (origin, grid) in &grids {
            for cell in cells_under(position.0 - origin.0, body.size, grid) {
                let tile = Aabb::new(
                    origin.0 + (cell * TILE_SIZE).as_vec2(),
                    Vec2::splat(TILE_SIZE as f32),
                );
                let bounds = Aabb::new(position.0, body.size);
                if !bounds.overlaps(&tile) {
                    continue;
                }

                match grid.get(cell) {
                    Tile::Empty => {}
                    Tile::Deathzone => {
                        trace!("{entity} is in a deathzone");
                        // TODO: Kill player
                    }
                    Tile::Ground => {
                        let push = push_out(&bounds, &tile, OpenSides::of(grid, cell));
                        trace!("Tile {cell} pushed {entity} by {push}");
                        position.0 += push;
                        // Pushed up, so there is something to stand on.
                        body.grounded |= push.y < 0.0;
                        if velocity.0.x * push.x < 0.0 {
                            velocity.0.x = 0.0;
                        }
                        if velocity.0.y * push.y < 0.0 {
                            velocity.0.y = 0.0;
                        }
                    }
                }
            }
        }
    }
}

/// The cells that a box may touch, row by row. The position is relative to the
/// grid.
fn cells_under(position: Vec2, size: Vec2, grid: &TileGrid) -> impl Iterator<Item = IVec2> + use<> {
    let tile = TILE_SIZE as f32;
    let first = (position / tile).floor().as_ivec2().max(IVec2::ZERO);
    let last = ((position + size) / tile)
        .floor()
        .as_ivec2()
        .min(grid.size() - IVec2::ONE);
    (first.y..=last.y).flat_map(move |y| (first.x..=last.x).map(move |x| ivec2(x, y)))
}

/// The sides of a tile that others can be pushed out through. A side covered by
/// more ground is closed, since it would only push them into that. Without this,
/// walls and floors made of tiles have seams to get caught on.
#[derive(Clone, Copy, Debug)]
struct OpenSides {
    left: bool,
    right: bool,
    top: bool,
    bottom: bool,
}

impl OpenSides {
    fn of(grid: &TileGrid, cell: IVec2) -> Self {
        let is_open = |x, y| grid.get(cell + ivec2(x, y)) != Tile::Ground;
        Self {
            left: is_open(-1, 0),
            right: is_open(1, 0),
            top: is_open(0, -1),
            bottom: is_open(0, 1),
        }
    }
}

/// The shortest way to move a box out of a tile, through one of its open sides.
fn push_out(bounds: &Aabb, tile: &Aabb, open: OpenSides) -> Vec2 {
    let left = tile.min.x - bounds.max().x;
    let right = tile.max().x - bounds.min.x;
    let up = tile.min.y - bounds.max().y;
    let down = tile.max().y - bounds.min.y;

    let (x, can_push_x) = if -left < right {
        (left, open.left)
    } else {
        (right, open.right)
    };
    let (y, can_push_y) = if -up < down {
        (up, open.top)
    } else {
        (down, open.bottom)
    };

    match (can_push_x, can_push_y) {
        // The box also overlaps the tiles covering those sides, and they push
        // it out.
        (false, false) => Vec2::ZERO,
        (true, false) => vec2(x, 0.0),
        (false, true) => vec2(0.0, y),
        (true, true) if y.abs() <= x.abs() => vec2(0.0, y),
        (true, true) => vec2(x, 0.0),
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    const TILE: Aabb = Aabb::new(vec2(16.0, 16.0), vec2(16.0, 16.0));

    fn push(min: Vec2, grid: &str) -> Vec2 {
        let grid: TileGrid = grid.parse().unwrap();
        let bounds = Aabb::new(min, vec2(16.0, 16.0));
        push_out(&bounds, &TILE, OpenSides::of(&grid, ivec2(1, 1)))
    }

    #[test]
    fn pushes_the_shortest_way_out() {
        let alone = "...\n.#.\n...";
        assert_eq!(push(vec2(16.0, 2.0), alone), vec2(0.0, -2.0));
        assert_eq!(push(vec2(16.0, 30.0), alone), vec2(0.0, 2.0));
        assert_eq!(push(vec2(1.0, 16.0), alone), vec2(-1.0, 0.0));
        assert_eq!(push(vec2(29.0, 16.0), alone), vec2(3.0, 0.0));
    }

    #[test]
    fn does_not_push_into_neighbouring_ground() {
        // Only 1 pixel into the side, but 4 into the top.
        let position = vec2(1.0, 4.0);
        assert_eq!(push(position, "...\n.#.\n..."), vec2(-1.0, 0.0));
        assert_eq!(push(position, "...\n##.\n..."), vec2(0.0, -4.0));
        assert_eq!(push(position, ".#.\n##.\n..."), Vec2::ZERO);
    }
}
