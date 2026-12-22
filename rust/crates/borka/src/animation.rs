use crate::{Sprite, TextureRegion, Time};
use bevy_ecs::prelude::*;
use glam::IVec2;
use std::sync::Arc;

/// What an animation does after its last frame.
#[derive(Clone, Copy, Debug, PartialEq, Eq)]
pub enum AnimationEnd {
    /// Start over from the first frame.
    Loop,
    /// Stay on the last frame.
    Hold,
    /// Despawn the entity, for one-off effects.
    Despawn,
}

/// One frame of an [`Animation`].
#[derive(Clone, Copy, Debug)]
pub struct Frame {
    /// What to draw.
    pub region: TextureRegion,
    /// How far from the entity's position to draw it.
    pub offset: IVec2,
}

/// A series of frames. Shared between all entities that play it.
#[derive(Debug)]
pub struct Animation {
    frames: Vec<Frame>,
    frame_time: f32,
    end: AnimationEnd,
}

impl Animation {
    /// Creates an animation that shows each frame for `frame_time` seconds.
    ///
    /// # Panics
    ///
    /// If there are no frames, or if `frame_time` is not above 0.
    pub fn new(frames: Vec<Frame>, frame_time: f32, end: AnimationEnd) -> Arc<Self> {
        assert!(!frames.is_empty(), "an animation needs a frame");
        assert!(frame_time > 0.0, "frames must be shown for some time");
        Arc::new(Self {
            frames,
            frame_time,
            end,
        })
    }

    /// Creates an animation from frames that follow each other to the right in
    /// a sprite sheet, all with the same offset.
    ///
    /// # Panics
    ///
    /// As [`Animation::new`], or if a frame is outside the texture.
    pub fn from_strip(
        first: TextureRegion,
        count: u32,
        offset: IVec2,
        frame_time: f32,
        end: AnimationEnd,
    ) -> Arc<Self> {
        let frames = (0..count)
            .map(|index| Frame {
                region: first.step_right(index),
                offset,
            })
            .collect();
        Self::new(frames, frame_time, end)
    }

    /// The first frame.
    pub fn first(&self) -> Frame {
        self.frames[0]
    }

    /// The last frame.
    pub fn last(&self) -> Frame {
        self.frames[self.frames.len() - 1]
    }
}

/// Plays an [`Animation`] by changing the entity's [`Sprite`].
#[derive(Component, Clone, Debug)]
pub struct Animator {
    animation: Arc<Animation>,
    frame: usize,
    elapsed: f32,
    finished: bool,
}

impl Animator {
    /// Starts playing an animation.
    pub fn new(animation: &Arc<Animation>) -> Self {
        Self {
            animation: animation.clone(),
            frame: 0,
            elapsed: 0.0,
            finished: false,
        }
    }

    /// Rests on the last frame of an animation until told to play.
    pub fn at_end(animation: &Arc<Animation>) -> Self {
        Self {
            frame: animation.frames.len() - 1,
            finished: true,
            ..Self::new(animation)
        }
    }

    /// Plays an animation from its first frame, even if it is already playing.
    pub fn play(&mut self, animation: &Arc<Animation>) {
        *self = Self::new(animation);
    }

    /// Whether this is the animation playing, or the last one that did.
    pub fn is_playing(&self, animation: &Arc<Animation>) -> bool {
        Arc::ptr_eq(&self.animation, animation)
    }

    /// Whether the last frame has been shown. Never true for looping
    /// animations.
    pub fn is_finished(&self) -> bool {
        self.finished
    }

    fn advance(&mut self, delta: f32) {
        self.elapsed += delta;
        while self.elapsed >= self.animation.frame_time {
            self.elapsed -= self.animation.frame_time;
            if self.frame + 1 < self.animation.frames.len() {
                self.frame += 1;
            } else if self.animation.end == AnimationEnd::Loop {
                self.frame = 0;
            } else {
                self.finished = true;
                return;
            }
        }
    }
}

pub(crate) fn animate(
    mut commands: Commands,
    time: Res<Time>,
    mut animated: Query<(Entity, &mut Animator, &mut Sprite)>,
) {
    for (entity, mut animator, mut sprite) in &mut animated {
        if animator.finished {
            continue;
        }
        animator.advance(time.delta());

        let frame = animator.animation.frames[animator.frame];
        sprite.region = frame.region;
        sprite.offset = frame.offset;

        if animator.finished && animator.animation.end == AnimationEnd::Despawn {
            log::trace!("Despawning {entity}, its animation is finished");
            commands.entity(entity).despawn();
        }
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use crate::Textures;
    use glam::uvec2;
    use image::RgbaImage;

    fn animation(end: AnimationEnd) -> Arc<Animation> {
        let sheet = Textures::default().add(RgbaImage::new(24, 8));
        let first = sheet.region(uvec2(0, 0), uvec2(8, 8));
        Animation::from_strip(first, 3, IVec2::ZERO, 0.1, end)
    }

    #[test]
    fn a_loop_starts_over() {
        let mut animator = Animator::new(&animation(AnimationEnd::Loop));
        animator.advance(0.05);
        assert_eq!(animator.frame, 0);
        animator.advance(0.06);
        assert_eq!(animator.frame, 1);
        animator.advance(0.2);
        assert_eq!(animator.frame, 0);
        assert!(!animator.is_finished());
    }

    #[test]
    fn a_held_animation_stays_on_its_last_frame() {
        let mut animator = Animator::new(&animation(AnimationEnd::Hold));
        animator.advance(5.0);
        assert_eq!(animator.frame, 2);
        assert!(animator.is_finished());
    }

    #[test]
    fn playing_restarts_a_resting_animation() {
        let animation = animation(AnimationEnd::Hold);
        let mut animator = Animator::at_end(&animation);
        assert!(animator.is_finished() && animator.is_playing(&animation));
        animator.play(&animation);
        assert_eq!(animator.frame, 0);
        assert!(!animator.is_finished());
    }
}
