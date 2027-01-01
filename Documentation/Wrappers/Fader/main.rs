mod fader;
use fader::Fader;
use std::io::{self, Write};

fn main() -> Result<(), Box<dyn std::error::Error>> {
    let mut volume = Fader::new().ok_or("open failed")?;
    let before = volume.paint().ok_or("paint failed")?;
    if !volume.step(true, 0.1) {
        return Err("step failed".into());
    }
    let after = volume.paint().ok_or("repaint failed")?;
    eprintln!("{:.0}%", 100.0 * volume.level());
    let mut output = io::stdout().lock();
    output.write_all(&before)?;
    output.write_all(&after)?;
    Ok(())
}
