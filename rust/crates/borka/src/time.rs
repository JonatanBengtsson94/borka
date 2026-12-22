use bevy_ecs::prelude::*;

/// How much time has passed in the game.
#[derive(Resource, Debug, Default)]
pub struct Time {
    delta: f32,
    elapsed: f64,
    paused: bool,
}

impl Time {
    /// Seconds since the last frame, or 0 while paused.
    pub fn delta(&self) -> f32 {
        self.delta
    }

    /// Seconds since the game started, not counting time spent paused.
    ///
    /// This is an `f64` since an `f32` would get too coarse after a few hours.
    pub fn elapsed(&self) -> f64 {
        self.elapsed
    }

    /// Stops or resumes time, from the next frame.
    ///
    /// Systems keep running while paused, but everything that moves with
    /// [`delta`](Self::delta) stands still.
    pub fn set_paused(&mut self, paused: bool) {
        log::debug!("Time paused: {paused}");
        self.paused = paused;
    }

    /// Whether time is stopped.
    pub fn is_paused(&self) -> bool {
        self.paused
    }

    pub(crate) fn advance(&mut self, delta: f32) {
        assert!(delta >= 0.0, "time cannot go backwards");
        self.delta = delta;
        if self.paused {
            self.delta = 0.0;
        }
        self.elapsed += f64::from(self.delta);
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn stands_still_while_paused() {
        let mut time = Time::default();
        time.advance(0.5);
        time.set_paused(true);
        time.advance(0.5);
        assert_eq!(time.delta(), 0.0);
        assert_eq!(time.elapsed(), 0.5);

        time.set_paused(false);
        time.advance(0.25);
        assert_eq!(time.delta(), 0.25);
        assert_eq!(time.elapsed(), 0.75);
    }
}
