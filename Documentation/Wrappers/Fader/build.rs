fn main() {
    let dir = std::env::var("FADER_LIB").expect("Set FADER_LIB to the build directory");
    println!("cargo:rerun-if-env-changed=FADER_LIB");
    println!("cargo:rerun-if-changed={dir}/libdemo.a");
    println!("cargo:rustc-link-search=native={dir}");
    println!("cargo:rustc-link-lib=static=demo");
    println!("cargo:rustc-link-lib=m");
}
