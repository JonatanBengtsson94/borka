use bevy_ecs::prelude::*;
use std::collections::HashSet;
use winit::keyboard::KeyCode;

/// The state of the keyboard.
///
/// Keys are identified by where they sit on the keyboard, not by the letter
/// they type, so WASD is in the same place on every layout.
#[derive(Resource, Debug, Default)]
pub struct Input {
    pressed: HashSet<KeyCode>,
    just_pressed: HashSet<KeyCode>,
    just_released: HashSet<KeyCode>,
}

impl Input {
    /// Whether the key is held down.
    pub fn pressed(&self, key: KeyCode) -> bool {
        self.pressed.contains(&key)
    }

    /// Whether the key was pressed this frame. Holding it does not repeat.
    pub fn just_pressed(&self, key: KeyCode) -> bool {
        self.just_pressed.contains(&key)
    }

    /// Whether the key was let go of this frame.
    pub fn just_released(&self, key: KeyCode) -> bool {
        self.just_released.contains(&key)
    }

    /// The keys that were pressed this frame, in no particular order.
    pub fn all_just_pressed(&self) -> impl Iterator<Item = KeyCode> + '_ {
        self.just_pressed.iter().copied()
    }

    /// The keys that were let go of this frame, in no particular order.
    pub fn all_just_released(&self) -> impl Iterator<Item = KeyCode> + '_ {
        self.just_released.iter().copied()
    }

    /// Whether any key was pressed this frame.
    pub fn any_just_pressed(&self) -> bool {
        !self.just_pressed.is_empty()
    }

    /// Turns two opposite keys into a direction: -1, 1, or 0 if neither or
    /// both are held.
    pub fn axis(&self, negative: KeyCode, positive: KeyCode) -> f32 {
        match (self.pressed(negative), self.pressed(positive)) {
            (true, false) => -1.0,
            (false, true) => 1.0,
            _ => 0.0,
        }
    }

    pub(crate) fn press(&mut self, key: KeyCode) {
        if self.pressed.insert(key) {
            log::trace!("Key {key:?} pressed");
            self.just_pressed.insert(key);
        }
    }

    pub(crate) fn release(&mut self, key: KeyCode) {
        if self.pressed.remove(&key) {
            log::trace!("Key {key:?} released");
            self.just_released.insert(key);
        }
    }

    // The window system does not say when a key is let go of in another window,
    // so keys would otherwise get stuck when the window loses focus.
    pub(crate) fn release_all(&mut self) {
        log::debug!("Releasing {} held keys", self.pressed.len());
        self.just_released.extend(self.pressed.drain());
    }

    pub(crate) fn end_frame(&mut self) {
        self.just_pressed.clear();
        self.just_released.clear();
    }
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn a_press_is_only_new_for_one_frame() {
        let mut input = Input::default();
        input.press(KeyCode::Space);
        assert!(input.pressed(KeyCode::Space) && input.just_pressed(KeyCode::Space));

        input.end_frame();
        input.press(KeyCode::Space);
        assert!(input.pressed(KeyCode::Space) && !input.any_just_pressed());

        input.release(KeyCode::Space);
        assert!(!input.pressed(KeyCode::Space) && input.just_released(KeyCode::Space));
    }

    #[test]
    fn a_tap_within_one_frame_is_still_seen() {
        let mut input = Input::default();
        input.press(KeyCode::Space);
        input.release(KeyCode::Space);
        assert!(input.just_pressed(KeyCode::Space) && !input.pressed(KeyCode::Space));
    }

    #[test]
    fn opposite_keys_cancel_out() {
        let mut input = Input::default();
        input.press(KeyCode::KeyA);
        assert_eq!(input.axis(KeyCode::KeyA, KeyCode::KeyD), -1.0);
        input.press(KeyCode::KeyD);
        assert_eq!(input.axis(KeyCode::KeyA, KeyCode::KeyD), 0.0);
    }

    #[test]
    fn losing_focus_releases_every_key() {
        let mut input = Input::default();
        input.press(KeyCode::KeyA);
        input.release_all();
        assert!(!input.pressed(KeyCode::KeyA) && input.just_released(KeyCode::KeyA));
    }
}
