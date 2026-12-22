use crate::constants::layer;
use borka::prelude::*;

const SHAKE_DURATION: f32 = 0.15;
// Seconds between each new offset. Changing it every frame would look like a
// blur at high frame rates.
const SHAKE_STEP_TIME: f32 = 1.0 / 60.0;
// Pixels, at the start of the shake.
const SHAKE_STRENGTH: f32 = 2.0;

#[derive(Resource, Debug, Default)]
pub struct Camera {
    offset: IVec2,
    shake_time: f32,
    step_time: f32,
}

impl Camera {
    /// Starts a screen shake. One already running starts over, since adding
    /// them up would make several breaks in a row shake harder and harder.
    pub fn shake(&mut self) {
        trace!("Screen shake started");
        self.shake_time = SHAKE_DURATION;
        self.step_time = 0.0;
    }

    fn update(&mut self, delta: f32) {
        if self.shake_time <= 0.0 {
            self.offset = IVec2::ZERO;
            return;
        }

        self.shake_time -= delta;
        self.step_time -= delta;
        if self.step_time > 0.0 {
            return;
        }
        self.step_time += SHAKE_STEP_TIME;

        let fade = (self.shake_time / SHAKE_DURATION).max(0.0);
        let range = (SHAKE_STRENGTH * fade).round() as i32;
        self.offset = ivec2(fastrand::i32(-range..=range), fastrand::i32(-range..=range));
    }
}

/// Moves the world. The background stays put, since moving it would show its
/// edges, and so does the UI.
pub fn shake(time: Res<Time>, mut camera: ResMut<Camera>, mut queue: ResMut<DrawQueue>) {
    camera.update(time.delta());
    queue.set_layer_offset(layer::BEHIND, camera.offset);
    queue.set_layer_offset(layer::WORLD, camera.offset);
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn a_shake_stays_within_its_strength_and_ends() {
        let mut camera = Camera::default();
        camera.shake();
        let mut moved = false;
        for _ in 0..20 {
            camera.update(1.0 / 60.0);
            moved |= camera.offset != IVec2::ZERO;
            assert!(camera.offset.abs().max_element() <= SHAKE_STRENGTH as i32);
        }
        assert!(moved);
        assert_eq!(camera.offset, IVec2::ZERO);
    }
}
