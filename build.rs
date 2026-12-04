use std::env;
use std::ffi::OsStr;
use std::fs;
use std::path::PathBuf;
use std::process::Command;

fn main() {
    if env::var_os("CARGO_CFG_TARGET_OS").as_deref() != Some(OsStr::new("windows")) {
        return;
    }

    let out = PathBuf::from(env::var_os("OUT_DIR").expect("OUT_DIR"));
    let stage = out.join("icon-stage");
    fs::create_dir_all(&stage).expect("icon stage");
    fs::copy("assets/icon.ico", stage.join("icon.ico")).expect("icon copy");
    let version = env::var("CARGO_PKG_VERSION").expect("CARGO_PKG_VERSION");
    let mut parts = version.split('.').map(|part| part.parse::<u16>().unwrap_or(0));
    let (major, minor, patch) = (
        parts.next().unwrap_or(0),
        parts.next().unwrap_or(0),
        parts.next().unwrap_or(0),
    );
    fs::write(stage.join("icon.rc"), version_resource(major, minor, patch, &version))
        .expect("icon rc");

    let object = out.join("icon.o");
    let status = Command::new("windres")
        .current_dir(&stage)
        .arg("-i")
        .arg("icon.rc")
        .arg("-o")
        .arg(&object)
        .status()
        .expect("windres");

    assert!(status.success(), "windres failed");

    println!("cargo:rustc-link-arg={}", object.display());
    println!("cargo:rerun-if-changed=assets/icon.ico");
    println!("cargo:rerun-if-changed=build.rs");
}

fn version_resource(major: u16, minor: u16, patch: u16, version: &str) -> String {
    format!(
        "#pragma code_page(65001)\n\
1 ICON \"icon.ico\"\n\
\n\
1 VERSIONINFO\n\
FILEVERSION {major},{minor},{patch},0\n\
PRODUCTVERSION {major},{minor},{patch},0\n\
FILEFLAGSMASK 0x3fL\n\
FILEFLAGS 0x0L\n\
FILEOS 0x40004L\n\
FILETYPE 0x1L\n\
FILESUBTYPE 0x0L\n\
BEGIN\n\
    BLOCK \"StringFileInfo\"\n\
    BEGIN\n\
        BLOCK \"080404b0\"\n\
        BEGIN\n\
            VALUE \"FileDescription\", \"素读 · Markdown 阅读与编辑\\0\"\n\
            VALUE \"FileVersion\", \"{version}\\0\"\n\
            VALUE \"InternalName\", \"sudu\\0\"\n\
            VALUE \"LegalCopyright\", \"MIT License\\0\"\n\
            VALUE \"OriginalFilename\", \"sudu.exe\\0\"\n\
            VALUE \"ProductName\", \"素读 sudu\\0\"\n\
            VALUE \"ProductVersion\", \"{version}\\0\"\n\
        END\n\
    END\n\
    BLOCK \"VarFileInfo\"\n\
    BEGIN\n\
        VALUE \"Translation\", 0x804, 1200\n\
    END\n\
END\n"
    )
}
