use env_logger::Builder;
use log::LevelFilter;

// Dependencies whose debug logs would drown out the game's.
const NOISY: &[&str] = &[
    "bevy_ecs",
    "calloop",
    "cpal",
    "globset",
    "naga",
    "sctk",
    "symphonia_bundle_flac",
    "symphonia_core",
    "wgpu",
    "wgpu_core",
    "wgpu_hal",
    "winit",
];

pub(crate) fn init() {
    // Info is on in release builds too, since that is how the console answers.
    let mut level = LevelFilter::Info;
    if cfg!(debug_assertions) {
        level = LevelFilter::Debug;
    }

    let mut builder = Builder::new();
    builder.filter_level(level);
    for module in NOISY {
        builder.filter_module(module, LevelFilter::Warn);
    }
    // Fails if there already is a logger, which is then the one to use.
    let _ = builder.parse_default_env().try_init();
}
