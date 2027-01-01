use std::mem::size_of_val;
mod canvas;
use canvas::Canvas;

fn main() {
    if let Some(spine) = Canvas::new(41.0, 540.0, 2.0) {
        println!("{} bytes per row", spine.bytes_per_row());
        println!("{} bytes", size_of_val(spine.pixels()));
    }
}
