//! Opens an empty window.

use borka::prelude::*;
use std::process::ExitCode;

fn main() -> ExitCode {
    borka::run(|| App::new("Window", uvec2(320, 180)))
}
