// Only xy is used, but WebGL needs uniforms to be a multiple of 16 bytes.
@group(0) @binding(0) var<uniform> screen_size: vec4<f32>;
@group(1) @binding(0) var atlas: texture_2d<f32>;

struct Quad {
    @location(0) position: vec2<f32>,
    @location(1) size: vec2<f32>,
    // In pixels of the atlas. The size is negative for a flipped quad.
    @location(2) source: vec2<f32>,
    @location(3) source_size: vec2<f32>,
    @location(4) color: vec4<f32>,
}

struct Varyings {
    @builtin(position) position: vec4<f32>,
    @location(0) source: vec2<f32>,
    @location(1) color: vec4<f32>,
}

@vertex
fn vertex(@builtin(vertex_index) index: u32, quad: Quad) -> Varyings {
    let corner = vec2<f32>(f32(index & 1u), f32(index >> 1u));
    let pixel = quad.position + corner * quad.size;
    let clip = pixel / screen_size.xy * 2.0 - 1.0;

    var out: Varyings;
    out.position = vec4<f32>(clip.x, -clip.y, 0.0, 1.0);
    out.source = quad.source + corner * quad.source_size;
    out.color = quad.color;
    return out;
}

@fragment
fn fragment(in: Varyings) -> @location(0) vec4<f32> {
    // Interpolated to the middle of an atlas pixel, so there is nothing to
    // filter.
    return textureLoad(atlas, vec2<i32>(floor(in.source)), 0) * in.color;
}
