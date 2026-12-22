/// Why the engine could not start or keep running.
///
/// Only covers what can go wrong in a correct program, such as a missing file
/// or a computer without a usable GPU. Misusing the API panics instead.
#[derive(Debug, thiserror::Error)]
#[non_exhaustive]
pub enum Error {
    /// A file the game asked for does not exist.
    #[error("asset \"{0}\" does not exist")]
    AssetMissing(String),
    /// An image could not be decoded.
    #[error("could not decode image \"{path}\": {source}")]
    Image {
        /// Path of the image.
        path: String,
        /// What was wrong with it.
        source: image::ImageError,
    },
    /// A sound or music track could not be decoded.
    #[error("could not decode audio \"{path}\": {source}")]
    Audio {
        /// Path of the audio file.
        path: String,
        /// What was wrong with it.
        source: kira::sound::FromFileError,
    },
    /// A font was given more characters than its atlas has glyphs.
    #[error("font \"{path}\" has {characters} characters but its atlas only fits {glyphs}")]
    FontTooSmall {
        /// Path of the atlas.
        path: String,
        /// Number of characters asked for.
        characters: usize,
        /// Number of glyphs in the atlas.
        glyphs: usize,
    },
    /// There is no usable GPU or graphics driver.
    #[error("no usable GPU: {0}")]
    NoAdapter(#[from] wgpu::RequestAdapterError),
    /// The GPU refused to be used.
    #[error("could not open the GPU: {0}")]
    Device(#[from] wgpu::RequestDeviceError),
    /// The window could not be drawn to.
    #[error("could not create a surface for the window: {0}")]
    Surface(#[from] wgpu::CreateSurfaceError),
    /// The GPU cannot draw to this kind of window.
    #[error("the GPU cannot draw to the window")]
    SurfaceUnsupported,
    /// A rendered image could not be read back from the GPU.
    #[error("could not read an image back from the GPU: {0}")]
    Readback(String),
    /// The window could not be created.
    #[error("could not create the window: {0}")]
    Window(#[from] winit::error::OsError),
    /// The connection to the window system failed.
    #[error("the window system failed: {0}")]
    EventLoop(#[from] winit::error::EventLoopError),
}
