// Batch adapter for the same CodeWarrior demangler as decomp-toolkit.
use std::io::{self, BufRead};

fn main() -> io::Result<()> {
    for line in io::stdin().lock().lines() {
        let name = line?;
        println!("{}", cwdemangle::demangle(&name, &Default::default()).unwrap_or(name));
    }
    Ok(())
}
