import sys
import argparse
import json
import struct
from pathlib import Path

filesign = b"WPCK"

def get_list(input_dir: Path) -> list[tuple[str, Path]]:
    webplist = []
    for path in sorted(input_dir.glob("*.webp")):
        webplist.append((path.stem, path))
    return webplist

def build_assets(webplist: list[tuple[str, Path]], output_path: Path) -> None:
    if not webplist:
        raise ValueError("No webp files found")
    with output_path.open("wb") as out:
        out.write(filesign)
        out.write(struct.pack("<I", len(webplist)))
        for name, path in webplist:
            name_utf = name.encode("utf-8")
            if len(name_utf) > 0xFFFF:
                raise ValueError(f"file name too long")
            data = path.read_bytes()
            out.write(struct.pack("<H", len(name_utf)))
            out.write(name_utf)
            out.write(struct.pack("<I", len(data)))
            out.write(data)
    print(f"Wrote {len(webplist)} items to {output_path}")

if __name__ == "__main__":
    parser = argparse.ArgumentParser()
    parser.add_argument("input_dir", nargs="?", type=Path, default=Path("."), help="directory for webp files (default = the current folder)")
    parser.add_argument("output", nargs="?", type=Path, default=Path("assets"), help="output path (default = assets file in the current folder)")
    args = parser.parse_args()
    if not args.input_dir.is_dir():
        sys.exit(f"{args.input_dir} is not a directory")
    webplist = get_list(args.input_dir)
    build_assets(webplist, args.output)