use borka::prelude::*;

#[derive(Resource, Debug, Default)]
pub struct Score {
    pub points: u32,
    /// The most points this session. Not saved.
    pub best: u32,
    pub won: bool,
}

pub fn reset(mut score: ResMut<Score>) {
    score.points = 0;
    score.won = false;
}
