use super::queue::Quad;
use crate::{Color, DrawQueue, Error, Textures};
use bytemuck::{Pod, Zeroable};
use glam::UVec2;
use image::{Rgba, RgbaImage};
use std::ops::Range;
use wgpu::util::{BufferInitDescriptor, DeviceExt};

// Not an sRGB format, so colors are blended as they are stored. That is what
// pixel art editors do too.
pub(super) const FORMAT: wgpu::TextureFormat = wgpu::TextureFormat::Rgba8Unorm;

const FIRST_CAPACITY: usize = 1024;

/// Draws a [`DrawQueue`] to an image at the resolution of the game.
///
/// [`run`](crate::run) uses it to fill the window. Creating one yourself is
/// useful for taking pictures of a game without a window.
pub struct Renderer {
    pub(super) device: wgpu::Device,
    pub(super) queue: wgpu::Queue,
    pub(super) target: wgpu::Texture,
    size: UVec2,
    pipeline: wgpu::RenderPipeline,
    screen: wgpu::BindGroup,
    texture_layout: wgpu::BindGroupLayout,
    // Plain rectangles are drawn with this one, so everything uses the same
    // pipeline.
    white: wgpu::BindGroup,
    // By texture id. Textures are only ever added, so new ones are uploaded by
    // continuing from the end.
    textures: Vec<wgpu::BindGroup>,
    instances: wgpu::Buffer,
}

#[repr(C)]
#[derive(Clone, Copy, Pod, Zeroable)]
struct Instance {
    position: [f32; 2],
    size: [f32; 2],
    source: [f32; 2],
    source_size: [f32; 2],
    color: [u8; 4],
}

impl Instance {
    const ATTRIBUTES: [wgpu::VertexAttribute; 5] = wgpu::vertex_attr_array![
        0 => Float32x2, 1 => Float32x2, 2 => Float32x2, 3 => Float32x2, 4 => Unorm8x4
    ];

    fn new(quad: &Quad) -> Self {
        let mut source = [0.0; 2];
        let mut source_size = [0.0; 2];
        if let Some(region) = quad.region {
            source = region.position.as_vec2().to_array();
            source_size = region.size.as_vec2().to_array();
            if quad.flip_x {
                source[0] += source_size[0];
                source_size[0] = -source_size[0];
            }
        }
        Self {
            position: quad.position.as_vec2().to_array(),
            size: quad.size.as_vec2().to_array(),
            source,
            source_size,
            color: quad.color.to_array(),
        }
    }
}

/// Quads in a row that can be drawn in one go, since they share a texture.
#[derive(Debug, PartialEq)]
struct Batch {
    texture: Option<usize>,
    quads: Range<u32>,
}

fn batch(quads: &[Quad]) -> Vec<Batch> {
    let mut batches: Vec<Batch> = Vec::new();
    for (quad, index) in quads.iter().zip(0u32..) {
        let texture = quad.region.map(|region| region.texture.id);
        match batches.last_mut() {
            Some(last) if last.texture == texture => last.quads.end = index + 1,
            _ => batches.push(Batch {
                texture,
                quads: index..index + 1,
            }),
        }
    }
    batches
}

impl Renderer {
    /// Creates a renderer that draws images of the given size, without a
    /// window.
    pub fn new(size: UVec2) -> Result<Self, Error> {
        let instance =
            wgpu::Instance::new(wgpu::InstanceDescriptor::new_without_display_handle_from_env());
        let adapter = pollster::block_on(instance.request_adapter(&Default::default()))?;
        Self::with_adapter(&adapter, size)
    }

    pub(super) fn with_adapter(adapter: &wgpu::Adapter, size: UVec2) -> Result<Self, Error> {
        let info = adapter.get_info();
        log::info!("Rendering with {} ({:?})", info.name, info.backend);

        let (device, queue) =
            pollster::block_on(adapter.request_device(&wgpu::DeviceDescriptor {
                label: Some("borka"),
                // The lowest common denominator, except for the texture size,
                // which also limits the size of the window.
                required_limits:
                    wgpu::Limits::downlevel_webgl2_defaults().using_resolution(adapter.limits()),
                ..Default::default()
            }))?;

        let target = device.create_texture(&wgpu::TextureDescriptor {
            label: Some("game"),
            size: extent(size),
            mip_level_count: 1,
            sample_count: 1,
            dimension: wgpu::TextureDimension::D2,
            format: FORMAT,
            usage: wgpu::TextureUsages::RENDER_ATTACHMENT
                | wgpu::TextureUsages::TEXTURE_BINDING
                | wgpu::TextureUsages::COPY_SRC,
            view_formats: &[],
            texture_binding_view_dimension: None,
        });

        let screen_layout = device.create_bind_group_layout(&wgpu::BindGroupLayoutDescriptor {
            label: Some("screen"),
            entries: &[wgpu::BindGroupLayoutEntry {
                binding: 0,
                visibility: wgpu::ShaderStages::VERTEX,
                ty: wgpu::BindingType::Buffer {
                    ty: wgpu::BufferBindingType::Uniform,
                    has_dynamic_offset: false,
                    min_binding_size: None,
                },
                count: None,
            }],
        });
        let screen_buffer = device.create_buffer_init(&BufferInitDescriptor {
            label: Some("screen"),
            contents: bytemuck::bytes_of(&[size.x as f32, size.y as f32, 0.0, 0.0]),
            usage: wgpu::BufferUsages::UNIFORM,
        });
        let screen = device.create_bind_group(&wgpu::BindGroupDescriptor {
            label: Some("screen"),
            layout: &screen_layout,
            entries: &[wgpu::BindGroupEntry {
                binding: 0,
                resource: screen_buffer.as_entire_binding(),
            }],
        });

        let texture_layout = create_texture_layout(&device);
        let pipeline = create_pipeline(
            &device,
            &PipelineOptions {
                label: "sprite",
                shader: wgpu::include_wgsl!("sprite.wgsl"),
                layouts: &[Some(&screen_layout), Some(&texture_layout)],
                buffers: &[Some(wgpu::VertexBufferLayout {
                    array_stride: size_of::<Instance>() as u64,
                    step_mode: wgpu::VertexStepMode::Instance,
                    attributes: &Instance::ATTRIBUTES,
                })],
                topology: wgpu::PrimitiveTopology::TriangleStrip,
                format: FORMAT,
                blend: Some(wgpu::BlendState::ALPHA_BLENDING),
            },
        );

        let white = RgbaImage::from_pixel(1, 1, Rgba(Color::WHITE.to_array()));
        let white = upload(&device, &queue, &texture_layout, &white);
        let instances = create_instance_buffer(&device, FIRST_CAPACITY);
        Ok(Self {
            device,
            queue,
            target,
            size,
            pipeline,
            screen,
            texture_layout,
            white,
            textures: Vec::new(),
            instances,
        })
    }

    /// Draws everything in the queue. Get the result with
    /// [`read_image`](Self::read_image).
    pub fn render(&mut self, draws: &DrawQueue, textures: &Textures) {
        for image in &textures.images()[self.textures.len()..] {
            log::trace!("Uploading texture {}", self.textures.len());
            let texture = upload(&self.device, &self.queue, &self.texture_layout, image);
            self.textures.push(texture);
        }

        let quads = draws.sorted();
        let instances: Vec<_> = quads.iter().map(Instance::new).collect();
        let needed = size_of_val(instances.as_slice()) as u64;
        if needed > self.instances.size() {
            let capacity = instances.len().next_power_of_two();
            log::debug!("Growing the instance buffer to {capacity} quads");
            self.instances = create_instance_buffer(&self.device, capacity);
        }
        self.queue
            .write_buffer(&self.instances, 0, bytemuck::cast_slice(&instances));

        let batches = batch(&quads);
        log::trace!("Drawing {} quads in {} batches", quads.len(), batches.len());

        let view = self.target.create_view(&Default::default());
        let mut encoder = self.device.create_command_encoder(&Default::default());
        let mut pass = begin_pass(&mut encoder, "sprites", &view, draws.clear_color());
        pass.set_pipeline(&self.pipeline);
        pass.set_bind_group(0, &self.screen, &[]);
        pass.set_vertex_buffer(0, self.instances.slice(..));
        for batch in batches {
            let texture = match batch.texture {
                Some(id) => &self.textures[id],
                None => &self.white,
            };
            pass.set_bind_group(1, texture, &[]);
            pass.draw(0..4, batch.quads);
        }
        drop(pass);
        self.queue.submit([encoder.finish()]);
    }

    /// Reads back what was last rendered. Slow, since it waits for the GPU.
    pub fn read_image(&self) -> Result<RgbaImage, Error> {
        let row = self.size.x * 4;
        let padded_row = row.next_multiple_of(wgpu::COPY_BYTES_PER_ROW_ALIGNMENT);
        let buffer = self.device.create_buffer(&wgpu::BufferDescriptor {
            label: Some("readback"),
            size: u64::from(padded_row * self.size.y),
            usage: wgpu::BufferUsages::COPY_DST | wgpu::BufferUsages::MAP_READ,
            mapped_at_creation: false,
        });

        let mut encoder = self.device.create_command_encoder(&Default::default());
        encoder.copy_texture_to_buffer(
            self.target.as_image_copy(),
            wgpu::TexelCopyBufferInfo {
                buffer: &buffer,
                layout: wgpu::TexelCopyBufferLayout {
                    offset: 0,
                    bytes_per_row: Some(padded_row),
                    rows_per_image: None,
                },
            },
            extent(self.size),
        );
        self.queue.submit([encoder.finish()]);

        let slice = buffer.slice(..);
        slice.map_async(wgpu::MapMode::Read, |_| {});
        self.device
            .poll(wgpu::PollType::wait_indefinitely())
            .map_err(|error| Error::Readback(error.to_string()))?;
        let mapped = slice
            .get_mapped_range()
            .map_err(|error| Error::Readback(error.to_string()))?;

        let pixels = mapped
            .chunks(padded_row as usize)
            .flat_map(|padded| &padded[..row as usize])
            .copied()
            .collect();
        let image = RgbaImage::from_raw(self.size.x, self.size.y, pixels);
        Ok(image.expect("the buffer is sized after the image"))
    }
}

pub(super) struct PipelineOptions<'a> {
    pub label: &'a str,
    pub shader: wgpu::ShaderModuleDescriptor<'a>,
    pub layouts: &'a [Option<&'a wgpu::BindGroupLayout>],
    pub buffers: &'a [Option<wgpu::VertexBufferLayout<'a>>],
    pub topology: wgpu::PrimitiveTopology,
    pub format: wgpu::TextureFormat,
    pub blend: Option<wgpu::BlendState>,
}

pub(super) fn create_pipeline(
    device: &wgpu::Device,
    options: &PipelineOptions,
) -> wgpu::RenderPipeline {
    let shader = device.create_shader_module(options.shader.clone());
    let layout = device.create_pipeline_layout(&wgpu::PipelineLayoutDescriptor {
        label: Some(options.label),
        bind_group_layouts: options.layouts,
        ..Default::default()
    });
    device.create_render_pipeline(&wgpu::RenderPipelineDescriptor {
        label: Some(options.label),
        layout: Some(&layout),
        vertex: wgpu::VertexState {
            module: &shader,
            entry_point: Some("vertex"),
            compilation_options: Default::default(),
            buffers: options.buffers,
        },
        primitive: wgpu::PrimitiveState {
            topology: options.topology,
            ..Default::default()
        },
        depth_stencil: None,
        multisample: Default::default(),
        fragment: Some(wgpu::FragmentState {
            module: &shader,
            entry_point: Some("fragment"),
            compilation_options: Default::default(),
            targets: &[Some(wgpu::ColorTargetState {
                format: options.format,
                blend: options.blend,
                write_mask: wgpu::ColorWrites::ALL,
            })],
        }),
        multiview_mask: None,
        cache: None,
    })
}

pub(super) fn begin_pass<'a>(
    encoder: &'a mut wgpu::CommandEncoder,
    label: &str,
    view: &wgpu::TextureView,
    clear: Color,
) -> wgpu::RenderPass<'a> {
    let channel = |value: u8| f64::from(value) / 255.0;
    encoder.begin_render_pass(&wgpu::RenderPassDescriptor {
        label: Some(label),
        color_attachments: &[Some(wgpu::RenderPassColorAttachment {
            view,
            depth_slice: None,
            resolve_target: None,
            ops: wgpu::Operations {
                load: wgpu::LoadOp::Clear(wgpu::Color {
                    r: channel(clear.r),
                    g: channel(clear.g),
                    b: channel(clear.b),
                    a: channel(clear.a),
                }),
                store: wgpu::StoreOp::Store,
            },
        })],
        ..Default::default()
    })
}

pub(super) fn create_texture_layout(device: &wgpu::Device) -> wgpu::BindGroupLayout {
    device.create_bind_group_layout(&wgpu::BindGroupLayoutDescriptor {
        label: Some("texture"),
        entries: &[wgpu::BindGroupLayoutEntry {
            binding: 0,
            visibility: wgpu::ShaderStages::FRAGMENT,
            ty: wgpu::BindingType::Texture {
                sample_type: wgpu::TextureSampleType::Float { filterable: false },
                view_dimension: wgpu::TextureViewDimension::D2,
                multisampled: false,
            },
            count: None,
        }],
    })
}

pub(super) fn bind_texture(
    device: &wgpu::Device,
    layout: &wgpu::BindGroupLayout,
    texture: &wgpu::Texture,
) -> wgpu::BindGroup {
    let view = texture.create_view(&Default::default());
    device.create_bind_group(&wgpu::BindGroupDescriptor {
        label: Some("texture"),
        layout,
        entries: &[wgpu::BindGroupEntry {
            binding: 0,
            resource: wgpu::BindingResource::TextureView(&view),
        }],
    })
}

fn upload(
    device: &wgpu::Device,
    queue: &wgpu::Queue,
    layout: &wgpu::BindGroupLayout,
    image: &RgbaImage,
) -> wgpu::BindGroup {
    let texture = device.create_texture_with_data(
        queue,
        &wgpu::TextureDescriptor {
            label: Some("texture"),
            size: extent(image.dimensions().into()),
            mip_level_count: 1,
            sample_count: 1,
            dimension: wgpu::TextureDimension::D2,
            format: FORMAT,
            usage: wgpu::TextureUsages::TEXTURE_BINDING,
            view_formats: &[],
            texture_binding_view_dimension: None,
        },
        wgpu::util::TextureDataOrder::LayerMajor,
        image,
    );
    bind_texture(device, layout, &texture)
}

fn create_instance_buffer(device: &wgpu::Device, capacity: usize) -> wgpu::Buffer {
    device.create_buffer(&wgpu::BufferDescriptor {
        label: Some("instances"),
        size: (capacity * size_of::<Instance>()) as u64,
        usage: wgpu::BufferUsages::VERTEX | wgpu::BufferUsages::COPY_DST,
        mapped_at_creation: false,
    })
}

fn extent(size: UVec2) -> wgpu::Extent3d {
    wgpu::Extent3d {
        width: size.x,
        height: size.y,
        depth_or_array_layers: 1,
    }
}

#[cfg(test)]
mod tests {
    use super::*;
    use glam::{IVec2, uvec2};

    #[test]
    fn only_neighbours_with_the_same_texture_share_a_batch() {
        let mut textures = Textures::default();
        let a = textures.add(RgbaImage::new(1, 1));
        let b = textures.add(RgbaImage::new(1, 1));

        let mut queue = DrawQueue::default();
        queue.texture(0, IVec2::ZERO, a, false);
        queue.texture(0, IVec2::ZERO, a, true);
        queue.texture(0, IVec2::ZERO, b, false);
        queue.rectangle_filled(0, IVec2::ZERO, uvec2(1, 1), Color::WHITE);
        queue.texture(0, IVec2::ZERO, a, false);

        let batches = batch(&queue.sorted());
        let expected = [
            (Some(0), 0..2),
            (Some(1), 2..3),
            (None, 3..4),
            (Some(0), 4..5),
        ];
        let expected = expected.map(|(texture, quads)| Batch { texture, quads });
        assert_eq!(batches, expected);
    }
}
