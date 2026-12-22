use crate::audio::{self, Audio, PlaySound};
use crate::console::{self, Console};
use crate::scene;
use crate::{
    CommandResult, DrawQueue, Error, Input, KeyCode, LoadAssets, Renderer, Scene, Scenes, Textures,
    Time, Var, VarValue, Vars, animation, assets, sprite,
};
use bevy_ecs::prelude::*;
use bevy_ecs::schedule::ScheduleLabel;
use bevy_ecs::system::ScheduleSystem;
use glam::UVec2;
use image::RgbaImage;
use rust_embed::RustEmbed;

/// Schedule that runs once, after the assets are loaded and before the first
/// scene.
#[derive(ScheduleLabel, Clone, Copy, Debug, PartialEq, Eq, Hash)]
pub struct Startup;

/// Schedule that runs every frame, for input and game logic.
#[derive(ScheduleLabel, Clone, Copy, Debug, PartialEq, Eq, Hash)]
pub struct Update;

/// Schedule that runs every frame after [`Update`] and any scene change. The
/// engine plays animations and sounds in it.
#[derive(ScheduleLabel, Clone, Copy, Debug, PartialEq, Eq, Hash)]
pub struct PostUpdate;

/// Schedule that runs every frame after [`PostUpdate`], for drawing to the
/// [`DrawQueue`].
#[derive(ScheduleLabel, Clone, Copy, Debug, PartialEq, Eq, Hash)]
pub struct Draw;

/// Resource that closes the game after the current frame when set to true.
#[derive(Resource, Debug, Default)]
pub struct Exit(pub bool);

type LoadFn = Box<dyn FnOnce(&mut World) -> Result<(), Error>>;

/// A game: its systems, scenes, assets and state.
///
/// Give it to [`run`](crate::run) to play it in a window. It can also be run
/// without one by calling [`start`](Self::start) once and then
/// [`step`](Self::step) for every frame, which is how games are tested.
pub struct App {
    world: World,
    title: String,
    size: UVec2,
    load: Vec<LoadFn>,
    change_scene: Vec<fn(&mut World)>,
    update_messages: Vec<fn(&mut World)>,
    started: bool,
}

impl App {
    /// Creates a game with a window title and a resolution in pixels. The
    /// window can be any size, and the game is scaled up to fit it.
    ///
    /// # Panics
    ///
    /// If the width or height is 0.
    pub fn new(title: impl Into<String>, size: UVec2) -> Self {
        assert!(size.cmpgt(UVec2::ZERO).all(), "a game needs a size");

        let mut world = World::new();
        world.init_resource::<Time>();
        world.init_resource::<Input>();
        world.init_resource::<Textures>();
        world.init_resource::<Audio>();
        world.init_resource::<DrawQueue>();
        world.init_resource::<Console>();
        world.init_resource::<Vars>();
        world.init_resource::<Exit>();
        world.add_schedule(Schedule::new(Startup));
        world.add_schedule(Schedule::new(Update));
        world.add_schedule(Schedule::new(PostUpdate));
        world.add_schedule(Schedule::new(Draw));

        let mut app = Self {
            world,
            title: title.into(),
            size,
            load: Vec::new(),
            change_scene: Vec::new(),
            update_messages: Vec::new(),
            started: false,
        };
        app.add_message::<PlaySound>();
        app.add_systems(PostUpdate, (animation::animate, audio::play_sounds));
        app.add_systems(Draw, (sprite::draw_sprites, sprite::draw_texts).chain());
        app.add_command("quit", "Close the game", quit);
        app
    }

    /// Adds systems to a schedule, such as [`Update`] or
    /// [`OnEnter`](crate::OnEnter).
    pub fn add_systems<M>(
        &mut self,
        schedule: impl ScheduleLabel,
        systems: impl IntoScheduleConfigs<ScheduleSystem, M>,
    ) -> &mut Self {
        self.world
            .resource_mut::<Schedules>()
            .add_systems(schedule, systems);
        self
    }

    /// Adds a resource, replacing any of the same type.
    pub fn insert_resource(&mut self, resource: impl Resource) -> &mut Self {
        self.world.insert_resource(resource);
        self
    }

    /// Adds a type of message, which systems can then send to each other. A
    /// message can be read until the end of the frame after the one it was sent
    /// in.
    pub fn add_message<M: Message>(&mut self) -> &mut Self {
        self.world.init_resource::<Messages<M>>();
        self.update_messages
            .push(|world| world.resource_mut::<Messages<M>>().update());
        self
    }

    /// Loads assets when the game starts, from the folder that `Files` embeds.
    ///
    /// Debug builds read the files from that folder. Release builds have them
    /// inside the executable.
    pub fn load_assets<Files: RustEmbed + 'static, Assets: LoadAssets>(&mut self) -> &mut Self {
        self.load.push(Box::new(assets::load::<Files, Assets>));
        self
    }

    /// Adds the scenes of the game, and starts in the given one. Also adds a
    /// "scene" command to the console.
    pub fn add_scenes<S: Scene>(&mut self, first: S) -> &mut Self {
        self.world.insert_resource(Scenes::new(first));
        self.change_scene.push(scene::apply_change::<S>);
        self.add_command(
            "scene",
            "\"scene list\" shows every scene, \"scene <name>\" loads one",
            scene::command::<S>,
        )
    }

    /// Adds a variable that can be changed from the console.
    ///
    /// # Panics
    ///
    /// If the variable breaks any of the rules in [`Var`].
    pub fn add_var<T: VarValue>(&mut self, var: Var<T>) -> &mut Self {
        self.world.resource_mut::<Vars>().add(var);
        self
    }

    /// Adds a console command. The system is given what was typed after the
    /// name, and what it returns is shown in the terminal.
    ///
    /// # Panics
    ///
    /// If the name is already taken, or contains a space or "=".
    pub fn add_command<M>(
        &mut self,
        name: &'static str,
        description: &'static str,
        system: impl IntoSystem<In<String>, CommandResult, M> + 'static,
    ) -> &mut Self {
        console::add_command(&mut self.world, name, description, system);
        self
    }

    /// Loads the assets, runs [`Startup`] and loads the first scene.
    ///
    /// # Panics
    ///
    /// If called twice.
    pub fn start(&mut self) -> Result<(), Error> {
        assert!(!self.started, "the app is already started");
        self.started = true;
        log::debug!("Starting {}", self.title);
        for load in std::mem::take(&mut self.load) {
            load(&mut self.world)?;
        }
        self.world.run_schedule(Startup);
        self.change_scene();
        Ok(())
    }

    /// Runs one frame that is `delta` seconds long.
    ///
    /// # Panics
    ///
    /// If the app is not [started](Self::start).
    pub fn step(&mut self, delta: f32) {
        assert!(self.started, "the app is not started");
        self.world.resource_mut::<Time>().advance(delta);
        // A console command may have asked for a new scene.
        self.change_scene();
        self.world.run_schedule(Update);
        self.change_scene();
        self.world.run_schedule(PostUpdate);

        self.world.resource_mut::<DrawQueue>().clear();
        self.world.run_schedule(Draw);

        self.world.resource_mut::<Input>().end_frame();
        for update in &self.update_messages {
            update(&mut self.world);
        }
        self.world.clear_trackers();
    }

    /// Presses a key, as if on the keyboard.
    pub fn press(&mut self, key: KeyCode) {
        self.world.resource_mut::<Input>().press(key);
    }

    /// Lets go of a key, as if on the keyboard.
    pub fn release(&mut self, key: KeyCode) {
        self.world.resource_mut::<Input>().release(key);
    }

    /// Runs a line in the console, as if typed in the terminal.
    pub fn execute(&mut self, line: &str) -> CommandResult {
        console::execute(&mut self.world, line)
    }

    /// Renders the last frame to an image, without a window. Needs a GPU, or a
    /// software driver such as Mesa's lavapipe.
    pub fn screenshot(&self) -> Result<RgbaImage, Error> {
        let mut renderer = Renderer::new(self.size)?;
        renderer.render(self.world.resource(), self.world.resource());
        renderer.read_image()
    }

    /// Everything in the game.
    pub fn world(&self) -> &World {
        &self.world
    }

    /// Everything in the game, to change it.
    pub fn world_mut(&mut self) -> &mut World {
        &mut self.world
    }

    /// The title of the window.
    pub fn title(&self) -> &str {
        &self.title
    }

    /// The resolution of the game in pixels.
    pub fn size(&self) -> UVec2 {
        self.size
    }

    /// Whether the game has asked to be closed, through [`Exit`].
    pub fn should_exit(&self) -> bool {
        self.world.resource::<Exit>().0
    }

    fn change_scene(&mut self) {
        for change in &self.change_scene {
            change(&mut self.world);
        }
    }
}

fn quit(In(_): In<String>, mut exit: ResMut<Exit>) -> CommandResult {
    exit.0 = true;
    Ok("Closing the game".into())
}
