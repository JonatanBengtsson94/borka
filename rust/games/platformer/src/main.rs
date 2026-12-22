use std::process::ExitCode;

fn main() -> ExitCode {
    borka::run(platformer::app)
}
