use crate::{CommandResult, Time};
use bevy_ecs::prelude::*;
use bevy_ecs::schedule::ScheduleLabel;
use std::fmt::Debug;
use std::hash::Hash;

/// The scenes of a game, such as its menus and levels. Normally an enum.
///
/// Add them with [`App::add_scenes`](crate::App::add_scenes).
pub trait Scene: Copy + Eq + Hash + Debug + Send + Sync + 'static {
    /// Every scene, in the order the console lists them.
    const ALL: &'static [Self];

    /// What the scene is called in the console. Must be unique, without spaces
    /// and not "list".
    fn name(self) -> &'static str;
}

/// Schedule that runs when a scene is loaded, to spawn what is in it.
#[derive(ScheduleLabel, Clone, Copy, Debug, PartialEq, Eq, Hash)]
pub struct OnEnter<S: Scene>(pub S);

/// Despawns the entity when the scene changes.
///
/// Everything with a [`Position`](crate::Position) has this already. Add it to
/// other entities that belong to a scene, and remove it from an entity that
/// should live on.
#[derive(Component, Clone, Copy, Debug, Default)]
pub struct DespawnOnSceneChange;

/// The current scene, and which one to load next.
#[derive(Resource, Debug)]
pub struct Scenes<S: Scene> {
    current: Option<S>,
    next: Option<S>,
    loaded_at: f64,
}

impl<S: Scene> Scenes<S> {
    pub(crate) fn new(first: S) -> Self {
        Self {
            current: None,
            next: Some(first),
            loaded_at: 0.0,
        }
    }

    /// The scene being played. `None` only before the first one is loaded.
    pub fn current(&self) -> Option<S> {
        self.current
    }

    /// Switches scene once this frame's [`Update`](crate::Update) systems are
    /// done. Loading the current scene restarts it. Time is resumed if it was
    /// paused.
    pub fn load(&mut self, scene: S) {
        self.next = Some(scene);
    }

    /// Seconds since the current scene was loaded.
    pub fn elapsed(&self, time: &Time) -> f32 {
        (time.elapsed() - self.loaded_at) as f32
    }
}

/// Run condition for systems that only run in one scene.
pub fn in_scene<S: Scene>(scene: S) -> impl Fn(Res<Scenes<S>>) -> bool + Clone {
    move |scenes: Res<Scenes<S>>| scenes.current == Some(scene)
}

pub(crate) fn apply_change<S: Scene>(world: &mut World) {
    let mut scenes = world.resource_mut::<Scenes<S>>();
    let Some(next) = scenes.next.take() else {
        return;
    };
    let mut time = world.resource_mut::<Time>();
    let now = time.elapsed();
    if time.is_paused() {
        time.set_paused(false);
    }

    let mut scenes = world.resource_mut::<Scenes<S>>();
    log::debug!("Changing scene from {:?} to {next:?}", scenes.current);
    scenes.current = Some(next);
    scenes.loaded_at = now;

    world.despawn_all::<With<DespawnOnSceneChange>>();
    // A scene that nothing was added to has no schedule, and is just empty.
    if world.try_run_schedule(OnEnter(next)).is_err() {
        log::debug!("Nothing to spawn in {next:?}");
    }
}

pub(crate) fn command<S: Scene>(
    In(arguments): In<String>,
    mut scenes: ResMut<Scenes<S>>,
) -> CommandResult {
    match arguments.as_str() {
        "" => Err("Missing scene name, try \"scene list\"".into()),
        "list" => {
            let lines: Vec<_> = S::ALL
                .iter()
                .map(|&scene| {
                    if scenes.current == Some(scene) {
                        format!("{} (current)", scene.name())
                    } else {
                        scene.name().to_string()
                    }
                })
                .collect();
            Ok(lines.join("\n"))
        }
        name => match S::ALL.iter().find(|scene| scene.name() == name) {
            Some(&scene) => {
                scenes.load(scene);
                Ok(format!("Switched to scene {name}"))
            }
            None => Err(format!("Unknown scene \"{name}\", try \"scene list\"")),
        },
    }
}
