//! Logs every key that is pressed or released.

use borka::prelude::*;
use std::process::ExitCode;

fn main() -> ExitCode {
    borka::run(app)
}

fn app() -> App {
    let mut app = App::new("Input", uvec2(320, 180));
    app.add_systems(Update, log_keys);
    app
}

fn log_keys(input: Res<Input>) {
    for key in input.all_just_pressed() {
        info!("Key pressed: {key:?}");
    }
    for key in input.all_just_released() {
        info!("Key released: {key:?}");
    }
}
