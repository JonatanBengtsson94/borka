//! Logs at every level, and closes. Try it with `RUST_LOG=trace`.

use borka::prelude::*;
use std::process::ExitCode;

fn main() -> ExitCode {
    borka::run(app)
}

fn app() -> App {
    let mut app = App::new("Logging", uvec2(320, 180));
    app.add_systems(Startup, log_everything);
    app
}

fn log_everything(mut exit: ResMut<Exit>) {
    trace!("TEST: Trace log");
    debug!("TEST: Debug log");
    info!("TEST: Info log");
    warn!("TEST: Warn log");
    error!("TEST: Error log");
    exit.0 = true;
}
