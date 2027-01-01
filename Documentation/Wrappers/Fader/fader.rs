use std::ffi::c_void;
use std::ptr::NonNull;

unsafe extern "C" {
    fn demo_open() -> *mut c_void;
    fn demo_close(handle: *mut c_void);
    fn demo_level(handle: *const c_void) -> f32;
    fn demo_step(handle: *mut c_void, up: bool, seconds: f64) -> bool;
    fn demo_bytes() -> usize;
    fn demo_paint(handle: *const c_void, pixels: *mut u8, capacity: usize) -> bool;
}

pub struct Fader(NonNull<c_void>);

impl Fader {
    pub fn new() -> Option<Self> {
        // SAFETY: The constructor has no preconditions and returns an owned handle.
        NonNull::new(unsafe { demo_open() }).map(Self)
    }

    pub fn level(&self) -> f32 {
        // SAFETY: The handle lives until Drop.
        unsafe { demo_level(self.0.as_ptr()) }
    }

    pub fn step(&mut self, up: bool, seconds: f64) -> bool {
        // SAFETY: The mutable borrow excludes concurrent use.
        unsafe { demo_step(self.0.as_ptr(), up, seconds) }
    }

    pub fn paint(&self) -> Option<Vec<u8>> {
        // SAFETY: The size function has no preconditions.
        let mut frame = vec![0; unsafe { demo_bytes() }];
        // SAFETY: The buffer is writable for its length and C retains no pointer.
        unsafe { demo_paint(self.0.as_ptr(), frame.as_mut_ptr(), frame.len()) }
            .then_some(frame)
    }
}

impl Drop for Fader {
    fn drop(&mut self) {
        // SAFETY: This is the sole owner. The handle is closed exactly once.
        unsafe { demo_close(self.0.as_ptr()) }
    }
}
