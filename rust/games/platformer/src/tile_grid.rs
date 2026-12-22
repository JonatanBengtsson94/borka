use crate::Assets;
use crate::constants::{TILE_SIZE, layer};
use borka::prelude::*;
use std::str::FromStr;

#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum Tile {
    Empty,
    Ground,
    Deathzone,
}

/// A grid of tiles, with its top left corner at the entity's [`Position`].
///
/// Parsed from one line of text per row, all equally long, with one character
/// per tile: `.` is empty, `#` is ground and `x` is deathzone.
#[derive(Component, Debug)]
#[require(Position)]
pub struct TileGrid {
    // Row by row, from the top left.
    tiles: Vec<Tile>,
    size: IVec2,
}

#[derive(Debug, PartialEq, thiserror::Error)]
pub enum ParseTileGridError {
    #[error("the grid has no tiles")]
    Empty,
    #[error("line {line}: unknown tile '{tile}'")]
    UnknownTile { line: usize, tile: char },
    #[error("line {line}: expected {expected} tiles but got {actual}")]
    UnevenRow {
        line: usize,
        expected: usize,
        actual: usize,
    },
}

impl FromStr for TileGrid {
    type Err = ParseTileGridError;

    fn from_str(text: &str) -> Result<Self, Self::Err> {
        let mut tiles = Vec::new();
        let mut width = 0;
        let mut height = 0;
        for (index, row) in text.lines().enumerate() {
            let line = index + 1;
            let start = tiles.len();
            for character in row.chars() {
                tiles.push(match character {
                    '.' => Tile::Empty,
                    '#' => Tile::Ground,
                    'x' => Tile::Deathzone,
                    tile => return Err(ParseTileGridError::UnknownTile { line, tile }),
                });
            }

            let actual = tiles.len() - start;
            if index == 0 {
                width = actual;
            }
            if actual != width {
                return Err(ParseTileGridError::UnevenRow {
                    line,
                    expected: width,
                    actual,
                });
            }
            height += 1;
        }
        if tiles.is_empty() {
            return Err(ParseTileGridError::Empty);
        }
        debug!("Parsed a {width}x{height} tile grid");
        Ok(Self {
            tiles,
            size: ivec2(width as i32, height),
        })
    }
}

impl TileGrid {
    /// The size of the grid in tiles.
    pub fn size(&self) -> IVec2 {
        self.size
    }

    /// The tile at a position in the grid. Everything outside it is empty.
    pub fn get(&self, position: IVec2) -> Tile {
        if position.cmplt(IVec2::ZERO).any() || position.cmpge(self.size).any() {
            return Tile::Empty;
        }
        self.tiles[(position.y * self.size.x + position.x) as usize]
    }
}

pub fn draw(
    mut queue: ResMut<DrawQueue>,
    assets: Res<Assets>,
    grids: Query<(&Position, &TileGrid)>,
) {
    for (origin, grid) in &grids {
        for y in 0..grid.size.y {
            for x in 0..grid.size.x {
                let texture = match grid.get(ivec2(x, y)) {
                    Tile::Empty => continue,
                    Tile::Ground => assets.ground,
                    Tile::Deathzone => assets.deathzone,
                };
                let position = origin.pixel() + ivec2(x, y) * TILE_SIZE;
                queue.texture(layer::TERRAIN, position, texture, false);
            }
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn parses_rows_of_tiles() {
        let grid: TileGrid = "..#\nx..".parse().unwrap();
        assert_eq!(grid.size(), ivec2(3, 2));
        assert_eq!(grid.get(ivec2(2, 0)), Tile::Ground);
        assert_eq!(grid.get(ivec2(0, 1)), Tile::Deathzone);
        assert_eq!(grid.get(ivec2(1, 1)), Tile::Empty);
    }

    #[test]
    fn everything_outside_is_empty() {
        let grid: TileGrid = "##\n##".parse().unwrap();
        for position in [ivec2(-1, 0), ivec2(0, -1), ivec2(2, 0), ivec2(0, 2)] {
            assert_eq!(grid.get(position), Tile::Empty);
        }
    }

    #[test]
    fn says_what_is_wrong_and_where() {
        let error = |text: &str| text.parse::<TileGrid>().unwrap_err().to_string();
        assert_eq!(error(""), "the grid has no tiles");
        assert_eq!(error("..\n.?"), "line 2: unknown tile '?'");
        assert_eq!(error("..\n..\n."), "line 3: expected 2 tiles but got 1");
    }
}
