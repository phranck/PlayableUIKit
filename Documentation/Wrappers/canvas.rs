use std::ffi::{c_float, c_int};

unsafe extern "C" {
    fn ui_pixels_of(points: c_float, scale: c_float) -> c_int;
}

pub struct Canvas {
    width: usize,
    pixels: Vec<u32>,
}

impl Canvas {
    pub fn new(width: f32, height: f32, scale: f32) -> Option<Self> {
        // SAFETY: The kit takes scalar values and rejects invalid inputs.
        let (w, h) = unsafe {
            (ui_pixels_of(width, scale), ui_pixels_of(height, scale))
        };
        if w <= 0 || h <= 0 {
            return None;
        }
        let width = w as usize;
        let mut pixels = Vec::new();
        let count = width.checked_mul(h as usize)?;
        pixels.try_reserve_exact(count).ok()?;
        pixels.resize(count, 0);
        Some(Self { width, pixels })
    }

    pub fn bytes_per_row(&self) -> usize {
        self.width * size_of::<u32>()
    }

    pub fn pixels(&self) -> &[u32] {
        &self.pixels
    }
}
