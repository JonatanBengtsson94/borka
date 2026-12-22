use crate::audio::Audio;
use crate::console::Terminal;
use crate::render::WindowRenderer;
use crate::{App, Error, Input, logger};
use glam::UVec2;
use std::process::ExitCode;
use std::sync::Arc;
use std::time::{Duration, Instant};
use winit::application::ApplicationHandler;
use winit::dpi::LogicalSize;
use winit::event::{ElementState, KeyEvent, WindowEvent};
use winit::event_loop::{ActiveEventLoop, ControlFlow, EventLoop};
use winit::keyboard::PhysicalKey;
use winit::window::{Window, WindowId};

// How many times larger than the game the window opens.
const WINDOW_SCALE: u32 = 3;

// Seconds. A long frame, such as after dragging the window, would otherwise
// move things so far that they pass through each other.
const MAX_DELTA: f32 = 0.05;

// At most 500 updates per second. That is more than a screen shows, but the
// game reacts to keys sooner and moves things in smaller steps.
const UPDATE_TIME: Duration = Duration::from_millis(2);

/// Plays a game in a window until it is closed. Return what it returns from
/// `main`.
///
/// Takes a function that builds the game instead of the game itself, so that
/// logging works while it is built. Set the `RUST_LOG` environment variable to
/// choose what to log, for example `RUST_LOG=trace`.
pub fn run(build: impl FnOnce() -> App) -> ExitCode {
    logger::init();
    match play(build()) {
        Ok(()) => ExitCode::SUCCESS,
        Err(error) => {
            log::error!("{error}");
            ExitCode::FAILURE
        }
    }
}

fn play(mut app: App) -> Result<(), Error> {
    app.world_mut().resource_mut::<Audio>().open_device();
    app.start()?;
    if app.should_exit() {
        return Ok(());
    }

    let event_loop = EventLoop::new()?;
    let mut runner = Runner {
        app,
        terminal: Terminal::open(),
        view: None,
        last_update: Instant::now(),
        rate: Rate::new(),
        error: None,
    };
    event_loop.run_app(&mut runner)?;
    match runner.error {
        Some(error) => Err(error),
        None => Ok(()),
    }
}

struct View {
    window: Arc<Window>,
    renderer: WindowRenderer,
}

/// Logs how often the game updates and draws, which can differ.
struct Rate {
    since: Instant,
    updates: u32,
    draws: u32,
}

impl Rate {
    fn new() -> Self {
        Self {
            since: Instant::now(),
            updates: 0,
            draws: 0,
        }
    }

    fn log(&mut self) {
        let seconds = self.since.elapsed().as_secs_f32();
        if seconds < 1.0 {
            return;
        }
        log::trace!(
            "{:.0} updates and {:.0} draws per second",
            self.updates as f32 / seconds,
            self.draws as f32 / seconds
        );
        *self = Self::new();
    }
}

struct Runner {
    app: App,
    terminal: Terminal,
    // Created once the window system is ready.
    view: Option<View>,
    last_update: Instant,
    rate: Rate,
    // Kept until the event loop has stopped, since its callbacks return nothing.
    error: Option<Error>,
}

impl Runner {
    fn open(&self, event_loop: &ActiveEventLoop) -> Result<View, Error> {
        let size = self.app.size();
        let logical = |size: UVec2| LogicalSize::new(size.x, size.y);
        let attributes = Window::default_attributes()
            .with_title(self.app.title())
            .with_inner_size(logical(size * WINDOW_SCALE))
            .with_min_inner_size(logical(size));
        let window = Arc::new(event_loop.create_window(attributes)?);
        let renderer = WindowRenderer::new(event_loop, window.clone(), size)?;
        log::debug!("Opened a window of {:?}", window.inner_size());
        Ok(View { window, renderer })
    }

    fn update(&mut self) {
        for line in self.terminal.lines() {
            match self.app.execute(&line) {
                Ok(answer) => answer.lines().for_each(|line| log::info!("{line}")),
                Err(error) => log::warn!("{error}"),
            }
        }

        let now = Instant::now();
        let delta = (now - self.last_update).as_secs_f32().min(MAX_DELTA);
        self.last_update = now;
        self.app.step(delta);
        self.rate.updates += 1;
        self.rate.log();
    }

    fn draw(&mut self) -> Result<(), Error> {
        let Some(view) = &mut self.view else {
            return Ok(());
        };
        self.rate.draws += 1;
        let world = self.app.world();
        view.renderer.render(world.resource(), world.resource())
    }
}

impl ApplicationHandler for Runner {
    fn resumed(&mut self, event_loop: &ActiveEventLoop) {
        if self.view.is_some() {
            return;
        }
        match self.open(event_loop) {
            Ok(view) => {
                self.view = Some(view);
                self.last_update = Instant::now();
            }
            Err(error) => {
                self.error = Some(error);
                event_loop.exit();
            }
        }
    }

    fn window_event(&mut self, event_loop: &ActiveEventLoop, _: WindowId, event: WindowEvent) {
        match event {
            WindowEvent::CloseRequested | WindowEvent::Destroyed => event_loop.exit(),
            WindowEvent::Resized(size) => {
                if let Some(view) = &mut self.view {
                    view.renderer.resize(UVec2::new(size.width, size.height));
                }
            }
            WindowEvent::Focused(false) => {
                self.app.world_mut().resource_mut::<Input>().release_all();
            }
            WindowEvent::KeyboardInput {
                event:
                    KeyEvent {
                        physical_key: PhysicalKey::Code(key),
                        state,
                        repeat: false,
                        ..
                    },
                ..
            } => match state {
                ElementState::Pressed => self.app.press(key),
                ElementState::Released => self.app.release(key),
            },
            WindowEvent::RedrawRequested => {
                if let Err(error) = self.draw() {
                    self.error = Some(error);
                    event_loop.exit();
                }
            }
            _ => {}
        }
    }

    // Updates here and not when redrawing, since redraws can be held back until
    // the screen is ready for the next one.
    fn about_to_wait(&mut self, event_loop: &ActiveEventLoop) {
        if self.view.is_none() {
            return;
        }
        if self.last_update.elapsed() >= UPDATE_TIME {
            self.update();
            if self.app.should_exit() {
                event_loop.exit();
                return;
            }
            if let Some(view) = &self.view {
                view.window.request_redraw();
            }
        }
        event_loop.set_control_flow(ControlFlow::WaitUntil(self.last_update + UPDATE_TIME));
    }
}
