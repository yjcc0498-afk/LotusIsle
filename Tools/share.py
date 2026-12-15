"""Prepare a portable Windows zip. Use --version 36 for the V3.6 release."""
import argparse
from hashlib import sha256
from pathlib import Path
import re
from zipfile import ZipFile, ZIP_DEFLATED


VERSIONS = {"34": "3.4", "35": "3.5", "36": "3.6"}
REQUIRED = (
    "LotusIsle.exe",
    "Engine/Extras/Redist/en-us/vc_redist.x64.exe",
    "LotusIsle/Binaries/Win64/LotusIsle-Win64-Shipping.exe",
    "LotusIsle/Content/Paks/LotusIsle-Windows.pak",
    "LotusIsle/Content/Paks/LotusIsle-Windows.ucas",
    "LotusIsle/Content/Paks/LotusIsle-Windows.utoc",
)


def build_share(project, version="34"):
    if version not in VERSIONS:
        raise ValueError(f"Unsupported release version: {version}")
    display_version = VERSIONS[version]
    release = f"ReleaseV{version}"
    source = project / release / "Windows"
    destination = source.parent / f"LotusIsle-v{display_version}-Win64.zip"
    for relative in REQUIRED:
        path = source / relative
        if not path.is_file() or not path.stat().st_size:
            raise ValueError(f"Missing or empty release file: {path}")
    license_path = project / "Content/Fonts/OFL.txt"
    if not license_path.is_file() or not license_path.stat().st_size:
        raise ValueError(f"Missing or empty font license: {license_path}")
    guide = project / "Docs/Play.md"
    if guide.is_file():
        instructions = guide.read_text(encoding="utf-8")
    else:  # Older releases kept the player guide in README.md.
        instructions = (project / "README.md").read_text(encoding="utf-8").split("## 开发", 1)[0]
    if not re.search(rf"\bV{re.escape(display_version)}\b", instructions, re.IGNORECASE):
        raise ValueError(f"Gameplay instructions must identify V{display_version}")
    launch_path = rf"{release}[\\/]+Windows[\\/]+LotusIsle\.exe"
    if not re.search(launch_path, instructions):
        raise ValueError(f"Player guide must contain the current launch path {release}\\Windows\\LotusIsle.exe")
    stale = set(re.findall(r"ReleaseV\d+", instructions)) - {release}
    if stale:
        raise ValueError(f"Gameplay instructions contain old release paths: {sorted(stale)}")
    instructions = re.sub(launch_path, "LotusIsle.exe", instructions)
    version_note = f"LotusIsle V{display_version}\n"
    temporary = destination.with_suffix(".zip.tmp")
    try:
        with ZipFile(temporary, "w", compression=ZIP_DEFLATED, compresslevel=3) as archive:
            for path in sorted(source.rglob("*")):
                if (not path.is_file() or path.suffix.lower() == ".pdb"
                        or path.name.lower().startswith("manifest_")):
                    continue
                archive.write(path, "LotusIsle/" + path.relative_to(source).as_posix())
            archive.write(license_path, "LotusIsle/OFL.txt")
            archive.writestr("LotusIsle/玩法说明.txt", instructions.encode("utf-8-sig"))
            archive.writestr("LotusIsle/version.txt", version_note)
        with ZipFile(temporary) as archive:
            corrupt = archive.testzip()
            if corrupt:
                raise ValueError(f"ZIP CRC failed: {corrupt}")
            names = set(archive.namelist())
            for relative in (*REQUIRED, "OFL.txt", "玩法说明.txt", "version.txt"):
                name = "LotusIsle/" + relative
                if name not in names or archive.getinfo(name).file_size == 0:
                    raise ValueError(f"Missing or empty ZIP member: {name}")
            if any(name.lower().endswith(".pdb") for name in names):
                raise ValueError("ZIP contains development symbols")
            if archive.read("LotusIsle/version.txt").decode("utf-8") != version_note:
                raise ValueError("ZIP version metadata mismatch")
            if re.search(r"ReleaseV\d+[\\/]+Windows", archive.read("LotusIsle/玩法说明.txt").decode("utf-8-sig")):
                raise ValueError("Portable instructions still contain a workspace launch path")
            count = len(names)
        temporary.replace(destination)
    finally:
        temporary.unlink(missing_ok=True)
    digest = sha256()
    with destination.open("rb") as handle:
        for block in iter(lambda: handle.read(2**20), b""):
            digest.update(block)
    destination.with_suffix(".zip.sha256").write_text(
        f"{digest.hexdigest()}  {destination.name}\n", encoding="ascii")
    print("ZIP OK", count, destination.stat().st_size, destination)
    print("SHA-256", digest.hexdigest())
    return destination


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--version", choices=tuple(VERSIONS), default="34")
    arguments = parser.parse_args()
    build_share(Path(__file__).resolve().parents[1], arguments.version)
