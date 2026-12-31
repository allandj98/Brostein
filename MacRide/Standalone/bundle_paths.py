"""Remove build-machine search paths from the staged UE executable before signing."""
from pathlib import Path
import re
import subprocess
import sys


def inspect(binary):
    output = subprocess.check_output(["otool", "-arch", "arm64", "-l", binary], text=True)
    paths = re.findall(r"cmd LC_RPATH\s+cmdsize \d+\s+path (.*?) \(offset", output)
    links = re.findall(r"cmd LC_(?:LOAD|LOAD_WEAK|REEXPORT)_DYLIB\s+cmdsize \d+\s+name (.*?) \(offset", output)
    if not paths or not links:
        raise ValueError("Missing UE search paths or libraries")
    return paths, links


def local_dirs(binary, paths):
    dirs, remove = [], []
    # Keep only loader-relative directories within DrivOslo.app.
    bundle = binary.parents[2]
    for path in paths:
        token, _, suffix = path.partition("/")
        directory = (binary.parent / suffix).resolve()
        if token in ("@loader_path", "@executable_path") and directory.is_relative_to(bundle):
            dirs.append(directory)
        else:
            remove.append(path)
    return dirs, remove


def changes(binary):
    paths, links = inspect(binary)
    dirs, remove = local_dirs(binary, paths)
    args = [arg for path in remove for arg in ("-delete_rpath", path)]
    for link in links:
        if link.startswith(("/System/Library/", "/usr/lib/")):
            continue
        if not link.startswith("@rpath/"):
            raise ValueError(f"Unexpected library reference: {link}")
        name = link.removeprefix("@rpath/")
        if Path(name).name != name:
            raise ValueError("Expected a library basename")
        def present(leaf):
            return any((d / leaf).is_file() and (d / leaf).resolve().is_relative_to(binary.parents[2])
                       for d in dirs)
        if present(name):
            continue
        # UE 5.9 stages the minor-version alias, while linking the patch version.
        alias = "libonnxruntime.1.24.dylib"
        if name == "libonnxruntime.1.24.3.dylib" and present(alias):
            identity = subprocess.check_output(["otool", "-arch", "arm64", "-D",
                                                next(d / alias for d in dirs if (d / alias).is_file())], text=True)
            if identity.splitlines()[-1].strip() == link:
                args.extend(["-change", link, "@rpath/" + alias])
                continue
        raise ValueError(f"Missing bundled dependency: {name}")
    return args


if __name__ == "__main__":
    game = Path(sys.argv[1]).resolve(strict=True)
    if game.parts[-4:] != ("DrivOslo.app", "Contents", "MacOS", "DrivOslo"):
        raise SystemExit("Expected staged DrivOslo.app executable")
    edits = changes(game)
    if edits:
        subprocess.run(["install_name_tool", *edits, game], check=True)
        if changes(game):
            raise SystemExit("Unresolved UE library paths after staging")
    print("Verified direct UE library references inside the staged app and macOS")
