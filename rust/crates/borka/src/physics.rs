use crate::{Position, Time};
use bevy_ecs::prelude::*;
use glam::Vec2;

/// How fast an entity moves, in pixels per second.
///
/// Only has an effect if the game runs the [`movement`] system.
#[derive(Component, Clone, Copy, Debug, Default, PartialEq)]
#[require(Position)]
pub struct Velocity(pub Vec2);

/// System that moves everything with a [`Velocity`].
///
/// The engine does not run it by itself, since only the game knows where among
/// its own systems it belongs.
pub fn movement(time: Res<Time>, mut moving: Query<(&mut Position, &Velocity)>) {
    for (mut position, velocity) in &mut moving {
        if velocity.0 != Vec2::ZERO {
            position.0 += velocity.0 * time.delta();
        }
    }
}

/// An axis-aligned box, for collisions.
#[derive(Clone, Copy, Debug, PartialEq)]
pub struct Aabb {
    /// The top left corner.
    pub min: Vec2,
    /// Width and height.
    pub size: Vec2,
}

impl Aabb {
    /// Creates a box from its top left corner and size.
    pub const fn new(min: Vec2, size: Vec2) -> Self {
        Self { min, size }
    }

    /// The bottom right corner.
    pub fn max(&self) -> Vec2 {
        self.min + self.size
    }

    /// The middle of the box.
    pub fn center(&self) -> Vec2 {
        self.min + self.size / 2.0
    }

    /// Whether the boxes cover any of the same area. Touching edges do not
    /// count.
    pub fn overlaps(&self, other: &Self) -> bool {
        self.min.cmplt(other.max()).all() && other.min.cmplt(self.max()).all()
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use glam::vec2;

    #[test]
    fn touching_boxes_do_not_overlap() {
        let a = Aabb::new(vec2(0.0, 0.0), vec2(10.0, 10.0));
        assert!(!a.overlaps(&Aabb::new(vec2(10.0, 0.0), vec2(5.0, 5.0))));
        assert!(!a.overlaps(&Aabb::new(vec2(0.0, -5.0), vec2(5.0, 5.0))));
        assert!(a.overlaps(&Aabb::new(vec2(9.9, 9.9), vec2(5.0, 5.0))));
        assert!(a.overlaps(&Aabb::new(vec2(2.0, 2.0), vec2(1.0, 1.0))));
    }
}
