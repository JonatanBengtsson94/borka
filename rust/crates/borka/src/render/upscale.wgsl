@group(0) @binding(0) var game: texture_2d<f32>;

struct Varyings {
    @builtin(position) position: vec4<f32>,
    @location(0) uv: vec2<f32>,
}

// A single triangle that covers the whole viewport.
@vertex
fn vertex(@builtin(vertex_index) index: u32) -> Varyings {
    let uv = vec2<f32>(f32((index << 1u) & 2u), f32(index & 2u));

    var out: Varyings;
    out.position = vec4<f32>(uv.x * 2.0 - 1.0, 1.0 - uv.y * 2.0, 0.0, 1.0);
    out.uv = uv;
    return out;
}

@fragment
fn fragment(in: Varyings) -> @location(0) vec4<f32> {
    let size = vec2<f32>(textureDimensions(game));
    let color = textureLoad(game, vec2<i32>(in.uv * size), 0);
    return vec4<f32>(color.rgb, 1.0);
}
