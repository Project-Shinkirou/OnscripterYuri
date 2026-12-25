use std::{env, process::Command};

fn main() {
    for path in [
        "src/onsyuri",
        "src/onsyuri_libretro",
        "shinki",
        ".shinki/runtime.json",
        "LICENSE",
    ] {
        println!("cargo:rerun-if-changed={path}");
    }
    for var in ["SHINKI_COREKIT_ROOT", "SHINKI_PYTHON", "COREKIT_REV"] {
        println!("cargo:rerun-if-env-changed={var}");
    }
    let status = Command::new(env::var_os("SHINKI_PYTHON").expect("use .shinki/core-ci.py"))
        .args(["-B", "shinki/native_build.py"])
        .status()
        .expect("launch native producer");
    assert!(status.success(), "native producer failed");
}
