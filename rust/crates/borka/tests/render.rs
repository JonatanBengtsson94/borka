//! These need a GPU, or a software driver such as Mesa's lavapipe. Without one
//! they are skipped, unless `BORKA_REQUIRE_GPU` is set.

use borka::prelude::*;
use borka::{Error, Renderer, RgbaImage, Textures};
use image::Rgba;

const RED: Color = Color::rgb(255, 0, 0);
const GREEN: Color = Color::rgb(0, 255, 0);
const BLUE: Color = Color::rgb(0, 0, 255);

/// Renders a queue, and gives each pixel as a character.
fn render(size: UVec2, queue: &DrawQueue, textures: &Textures) -> Option<Vec<String>> {
    let mut renderer = match Renderer::new(size) {
        Err(Error::NoAdapter(_)) if std::env::var_os("BORKA_REQUIRE_GPU").is_none() => {
            eprintln!("No GPU, skipping");
            return None;
        }
        renderer => renderer.unwrap(),
    };
    renderer.render(queue, textures);
    let image = renderer.read_image().unwrap();
    assert_eq!(image.dimensions(), (size.x, size.y));
    let rows = image.rows().map(|row| {
        row.map(|pixel| match pixel.0 {
            [0, 0, 0, 255] => '.',
            [255, 0, 0, 255] => 'r',
            [0, 255, 0, 255] => 'g',
            [0, 0, 255, 255] => 'b',
            [255, 255, 255, 255] => 'w',
            _ => '?',
        })
        .collect()
    });
    Some(rows.collect())
}

/// Red and green on the first row, transparent and blue on the second.
fn checker() -> RgbaImage {
    let mut image = RgbaImage::new(2, 2);
    image.put_pixel(0, 0, Rgba([255, 0, 0, 255]));
    image.put_pixel(1, 0, Rgba([0, 255, 0, 255]));
    image.put_pixel(1, 1, Rgba([0, 0, 255, 255]));
    image
}

macro_rules! assert_renders {
    ($size:expr, $queue:expr, $textures:expr, $expected:expr) => {
        if let Some(rows) = render($size, $queue, $textures) {
            assert_eq!(rows, $expected);
        }
    };
}

#[test]
fn rectangles_cover_exactly_their_pixels() {
    let mut queue = DrawQueue::default();
    queue.rectangle_filled(0, ivec2(1, 1), uvec2(2, 1), RED);
    queue.rectangle_outlined(0, ivec2(3, 1), uvec2(4, 3), GREEN);
    let expected = ["........", ".rrgggg.", "...g..g.", "...gggg.", "........"];
    assert_renders!(uvec2(8, 5), &queue, &Textures::default(), expected);
}

#[test]
fn textures_keep_what_is_behind_transparent_pixels() {
    let mut textures = Textures::default();
    let checker = textures.add(checker());
    let mut queue = DrawQueue::default();
    queue.rectangle_filled(0, ivec2(0, 0), uvec2(3, 3), Color::WHITE);
    queue.texture(1, ivec2(1, 1), checker, false);
    assert_renders!(
        uvec2(4, 4),
        &queue,
        &textures,
        ["www.", "wrg.", "wwb.", "...."]
    );
}

#[test]
fn flips_and_cuts_out_regions() {
    let mut textures = Textures::default();
    let checker = textures.add(checker());
    let mut queue = DrawQueue::default();
    queue.texture(0, ivec2(0, 0), checker, true);
    queue.texture(
        0,
        ivec2(3, 0),
        checker.region(uvec2(1, 0), uvec2(1, 2)),
        false,
    );
    queue.texture(
        0,
        ivec2(4, 0),
        checker.region(uvec2(1, 0), uvec2(1, 2)),
        true,
    );
    assert_renders!(uvec2(5, 2), &queue, &textures, ["gr.gg", "b..bb"]);
}

#[test]
fn draws_partly_outside_the_screen() {
    let mut textures = Textures::default();
    let checker = textures.add(checker());
    let mut queue = DrawQueue::default();
    queue.texture(0, ivec2(-1, 0), checker, false);
    queue.texture(0, ivec2(2, 1), checker, false);
    queue.rectangle_filled(0, ivec2(-100, -100), uvec2(5, 5), RED);
    assert_renders!(uvec2(3, 2), &queue, &textures, ["g..", "b.r"]);
}

#[test]
fn layers_decide_what_is_in_front() {
    let mut queue = DrawQueue::default();
    queue.rectangle_filled(2, ivec2(0, 0), uvec2(1, 1), RED);
    queue.rectangle_filled(1, ivec2(0, 0), uvec2(2, 1), GREEN);
    queue.rectangle_filled(1, ivec2(1, 0), uvec2(2, 1), BLUE);
    assert_renders!(uvec2(4, 1), &queue, &Textures::default(), ["rbb."]);
}

#[test]
fn transparency_is_blended_without_gamma() {
    let mut queue = DrawQueue::default();
    queue.rectangle_filled(0, IVec2::ZERO, uvec2(1, 1), Color::WHITE);
    queue.rectangle_filled(1, IVec2::ZERO, uvec2(1, 1), Color::rgba(0, 0, 0, 128));
    let mut renderer = match Renderer::new(uvec2(1, 1)) {
        Err(Error::NoAdapter(_)) if std::env::var_os("BORKA_REQUIRE_GPU").is_none() => return,
        renderer => renderer.unwrap(),
    };
    renderer.render(&queue, &Textures::default());
    let gray = renderer.read_image().unwrap().get_pixel(0, 0).0[0];
    assert!((126..=128).contains(&gray), "{gray}");
}

#[test]
fn renders_more_quads_than_fit_at_first() {
    let mut renderer = match Renderer::new(uvec2(64, 64)) {
        Err(Error::NoAdapter(_)) if std::env::var_os("BORKA_REQUIRE_GPU").is_none() => return,
        renderer => renderer.unwrap(),
    };
    let mut queue = DrawQueue::default();
    for y in 0..64 {
        for x in 0..64 {
            queue.rectangle_filled(0, ivec2(x, y), uvec2(1, 1), GREEN);
        }
    }
    renderer.render(&queue, &Textures::default());
    let image = renderer.read_image().unwrap();
    assert!(image.pixels().all(|pixel| pixel.0 == [0, 255, 0, 255]));
}
