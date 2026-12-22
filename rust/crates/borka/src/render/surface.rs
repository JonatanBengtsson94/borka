use super::renderer::{
    FORMAT, PipelineOptions, begin_pass, bind_texture, create_pipeline, create_texture_layout,
};
use crate::{Color, DrawQueue, Error, Renderer, Textures};
use glam::{UVec2, Vec2};
use std::sync::Arc;
use winit::event_loop::ActiveEventLoop;
use winit::window::Window;

/// Fills a window with what a [`Renderer`] draws.
pub(crate) struct WindowRenderer {
    renderer: Renderer,
    instance: wgpu::Instance,
    window: Arc<Window>,
    surface: wgpu::Surface<'static>,
    config: wgpu::SurfaceConfiguration,
    game_size: UVec2,
    pipeline: wgpu::RenderPipeline,
    game: wgpu::BindGroup,
}

impl WindowRenderer {
    pub(crate) fn new(
        event_loop: &ActiveEventLoop,
        window: Arc<Window>,
        game_size: UVec2,
    ) -> Result<Self, Error> {
        let display = Box::new(event_loop.owned_display_handle());
        let descriptor = wgpu::InstanceDescriptor::new_with_display_handle_from_env(display);
        let instance = wgpu::Instance::new(descriptor);
        let surface = instance.create_surface(window.clone())?;
        let adapter = pollster::block_on(instance.request_adapter(&wgpu::RequestAdapterOptions {
            compatible_surface: Some(&surface),
            ..Default::default()
        }))?;
        let renderer = Renderer::with_adapter(&adapter, game_size)?;

        let size = window.inner_size();
        let mut config = surface
            .get_default_config(&adapter, size.width.max(1), size.height.max(1))
            .ok_or(Error::SurfaceUnsupported)?;
        let supported = surface.get_capabilities(&adapter);
        config.format = pick_format(&supported.formats);
        config.present_mode = pick_present_mode(&supported.present_modes);
        log::debug!("Configuring the surface: {config:?}");
        surface.configure(&renderer.device, &config);

        let layout = create_texture_layout(&renderer.device);
        let pipeline = create_pipeline(
            &renderer.device,
            &PipelineOptions {
                label: "upscale",
                shader: wgpu::include_wgsl!("upscale.wgsl"),
                layouts: &[Some(&layout)],
                buffers: &[],
                topology: wgpu::PrimitiveTopology::TriangleList,
                format: config.format,
                blend: None,
            },
        );
        debug_assert_eq!(renderer.target.format(), FORMAT);
        let game = bind_texture(&renderer.device, &layout, &renderer.target);
        Ok(Self {
            renderer,
            instance,
            window,
            surface,
            config,
            game_size,
            pipeline,
            game,
        })
    }

    pub(crate) fn resize(&mut self, size: UVec2) {
        // Minimized windows can have no size, which a surface cannot.
        if size.cmpeq(UVec2::ZERO).any() {
            return;
        }
        log::debug!("Resizing the surface to {size}");
        self.config.width = size.x;
        self.config.height = size.y;
        self.surface.configure(&self.renderer.device, &self.config);
    }

    /// Skips the frame if the window cannot be drawn to right now, for example
    /// since it is hidden.
    pub(crate) fn render(&mut self, draws: &DrawQueue, textures: &Textures) -> Result<(), Error> {
        let mut outdated = false;
        let frame = match self.surface.get_current_texture() {
            wgpu::CurrentSurfaceTexture::Success(frame) => frame,
            wgpu::CurrentSurfaceTexture::Suboptimal(frame) => {
                outdated = true;
                frame
            }
            wgpu::CurrentSurfaceTexture::Outdated => {
                log::debug!("The surface is outdated, configuring it again");
                self.surface.configure(&self.renderer.device, &self.config);
                return Ok(());
            }
            wgpu::CurrentSurfaceTexture::Lost => {
                log::warn!("The surface is lost, creating it again");
                self.surface = self.instance.create_surface(self.window.clone())?;
                self.surface.configure(&self.renderer.device, &self.config);
                return Ok(());
            }
            skipped @ (wgpu::CurrentSurfaceTexture::Timeout
            | wgpu::CurrentSurfaceTexture::Occluded
            | wgpu::CurrentSurfaceTexture::Validation) => {
                log::trace!("Skipping a frame: {skipped:?}");
                return Ok(());
            }
        };

        self.renderer.render(draws, textures);

        let view = frame.texture.create_view(&Default::default());
        let mut encoder = self
            .renderer
            .device
            .create_command_encoder(&Default::default());
        let mut pass = begin_pass(&mut encoder, "upscale", &view, Color::BLACK);
        let window_size = UVec2::new(self.config.width, self.config.height);
        let (position, size) = fit(self.game_size, window_size);
        pass.set_viewport(position.x, position.y, size.x, size.y, 0.0, 1.0);
        pass.set_pipeline(&self.pipeline);
        pass.set_bind_group(0, &self.game, &[]);
        pass.draw(0..3, 0..1);
        drop(pass);
        self.renderer.queue.submit([encoder.finish()]);

        self.window.pre_present_notify();
        self.renderer.queue.present(frame);
        if outdated {
            self.surface.configure(&self.renderer.device, &self.config);
        }
        Ok(())
    }
}

/// The game's colors are already the ones to show, so the surface must not
/// convert them to sRGB again.
///
/// An sRGB surface could instead be drawn to through a view of another format,
/// but OpenGL does not support that.
fn pick_format(supported: &[wgpu::TextureFormat]) -> wgpu::TextureFormat {
    let format = supported.iter().find(|format| {
        matches!(
            format,
            wgpu::TextureFormat::Rgba8Unorm | wgpu::TextureFormat::Bgra8Unorm
        )
    });
    match format {
        Some(&format) => format,
        None => {
            log::warn!("Colors may look wrong, the window only supports {supported:?}");
            supported[0]
        }
    }
}

/// Mailbox shows the newest frame each time the screen refreshes. The game never
/// has to wait for the screen, and still does not tear.
fn pick_present_mode(supported: &[wgpu::PresentMode]) -> wgpu::PresentMode {
    if supported.contains(&wgpu::PresentMode::Mailbox) {
        return wgpu::PresentMode::Mailbox;
    }
    wgpu::PresentMode::Fifo
}

/// Where to put the game in the window: centered, and as large as fits. Pixels
/// are scaled by a whole number to keep them equally large, unless the window
/// is smaller than the game.
fn fit(game: UVec2, window: UVec2) -> (Vec2, Vec2) {
    let scale = (window.as_vec2() / game.as_vec2()).min_element();
    if scale < 1.0 {
        let size = (game.as_vec2() * scale).min(window.as_vec2());
        return ((window.as_vec2() - size) / 2.0, size);
    }
    let size = game * scale as u32;
    // Rounded down, since half a pixel would blur every edge.
    (((window - size) / 2).as_vec2(), size.as_vec2())
}

#[cfg(test)]
mod tests {
    use super::*;
    use glam::{uvec2, vec2};

    #[test]
    fn picks_a_format_that_keeps_colors_as_they_are() {
        use wgpu::TextureFormat::{Bgra8Unorm, Bgra8UnormSrgb, Rgba8Unorm, Rgba16Float};
        assert_eq!(pick_format(&[Bgra8UnormSrgb, Bgra8Unorm]), Bgra8Unorm);
        assert_eq!(pick_format(&[Rgba16Float, Rgba8Unorm]), Rgba8Unorm);
        assert_eq!(pick_format(&[Bgra8UnormSrgb]), Bgra8UnormSrgb);
    }

    #[test]
    fn scales_by_whole_numbers_and_centers() {
        let game = uvec2(256, 240);
        assert_eq!(fit(game, game), (Vec2::ZERO, vec2(256.0, 240.0)));
        assert_eq!(fit(game, uvec2(768, 720)), (Vec2::ZERO, vec2(768.0, 720.0)));
        assert_eq!(
            fit(game, uvec2(1920, 1080)),
            (vec2(448.0, 60.0), vec2(1024.0, 960.0))
        );
        assert_eq!(fit(game, uvec2(257, 243)).0, vec2(0.0, 1.0));
    }

    #[test]
    fn shrinks_to_fit_a_window_smaller_than_the_game() {
        let window = uvec2(128, 200);
        let (position, size) = fit(uvec2(256, 240), window);
        assert_eq!(size, vec2(128.0, 120.0));
        assert_eq!(position, vec2(0.0, 40.0));
        assert!((position + size).cmple(window.as_vec2()).all());
    }
}
