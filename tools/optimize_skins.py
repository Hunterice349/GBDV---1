#!/usr/bin/env python3
"""Create compact, embedded-only skin assets for the GBDV-1 VST3 build.

Original artwork remains untouched in assets/skins. This script writes a build-only
copy with the same stable IDs and catalogue metadata, resized/encoded for the plugin.
"""
from __future__ import annotations

import argparse
import json
import shutil
from pathlib import Path

from PIL import Image, ImageOps

LEGACY_COUNT = 40
CATALOGUE_COUNT = 114
# Each stage is deliberately conservative first; quality/resolution only decrease
# when the complete embedded image set exceeds the configured budget.
ENCODING_STAGES = (
    (640, 62),
    (576, 58),
    (512, 54),
    (512, 50),
    (480, 48),
    (448, 46),
    (448, 42),
    (416, 40),
    (384, 38),
    (352, 36),
)


def has_real_alpha(image: Image.Image) -> bool:
    if "A" not in image.getbands() and "transparency" not in image.info:
        return False
    rgba = image.convert("RGBA")
    extrema = rgba.getchannel("A").getextrema()
    return extrema[0] < 255


def fit_image(image: Image.Image, maximum: int) -> Image.Image:
    image = ImageOps.exif_transpose(image)
    image.thumbnail((maximum, maximum), Image.Resampling.LANCZOS)
    return image


def write_optimized(source: Path, destination: Path, maximum: int, quality: int) -> None:
    destination.parent.mkdir(parents=True, exist_ok=True)
    with Image.open(source) as opened:
        image = fit_image(opened.copy(), maximum)
        if has_real_alpha(image):
            # Keep genuine transparency for artwork that uses it.
            image.convert("RGBA").save(
                destination, format="PNG", optimize=True, compress_level=9
            )
        else:
            # Opaque PNGs are safely stored as JPEG; the catalogue is rewritten
            # to the generated filename, so no decoder relies on the old suffix.
            image.convert("RGB").save(
                destination.with_suffix(".jpg"),
                format="JPEG",
                quality=quality,
                optimize=True,
                progressive=True,
                subsampling=2,
            )


def prepare(source_root: Path, output_root: Path, maximum: int, quality: int) -> tuple[int, int]:
    if output_root.exists():
        shutil.rmtree(output_root)
    output_root.mkdir(parents=True)

    legacy_root = source_root / "legacy"
    legacy_files = sorted(legacy_root.glob("*.jpg"))
    if len(legacy_files) != LEGACY_COUNT:
        raise RuntimeError(f"Expected {LEGACY_COUNT} legacy JPG skins; found {len(legacy_files)}.")

    for source in legacy_files:
        destination = output_root / "legacy" / source.name
        write_optimized(source, destination, maximum, quality)

    catalogue_path = source_root / "skin-library.json"
    catalogue = json.loads(catalogue_path.read_text(encoding="utf-8"))
    entries = catalogue.get("entries", [])
    if catalogue.get("schemaVersion") != 1 or len(entries) != CATALOGUE_COUNT:
        raise RuntimeError("The source catalogue must contain exactly 114 entries (schema 1).")

    ids = sorted(int(entry.get("id", 0)) for entry in entries)
    if ids != list(range(1, CATALOGUE_COUNT + 1)):
        raise RuntimeError("The catalogue must contain each skin ID from 1 through 114 exactly once.")

    seen_sources: set[str] = set()
    for entry in entries:
        skin_id = int(entry["id"])
        relative_source = str(entry.get("source", ""))
        if not relative_source.startswith("inbox/"):
            raise RuntimeError(f"Unsafe catalogue source for skin {skin_id}: {relative_source}")
        source = source_root / relative_source
        if not source.is_file():
            raise RuntimeError(f"Missing original artwork: {relative_source}")
        if relative_source in seen_sources:
            raise RuntimeError(f"Duplicate catalogue source: {relative_source}")
        seen_sources.add(relative_source)

        # The writer may convert opaque PNG to JPEG, while preserving true-alpha PNG.
        with Image.open(source) as opened:
            oriented = ImageOps.exif_transpose(opened.copy())
            output_ext = ".png" if has_real_alpha(oriented) else ".jpg"
        destination = output_root / "inbox" / f"{skin_id}{output_ext}"
        write_optimized(source, destination, maximum, quality)
        entry["source"] = f"inbox/{skin_id}{output_ext}"

    if len(seen_sources) != CATALOGUE_COUNT:
        raise RuntimeError("Not all 114 original artwork files are referenced by the catalogue.")

    (output_root / "skin-library.json").write_text(
        json.dumps(catalogue, ensure_ascii=False, separators=(",", ":")) + "\n",
        encoding="utf-8",
    )
    image_files = [p for p in output_root.rglob("*") if p.is_file() and p.name != "skin-library.json"]
    total = sum(p.stat().st_size for p in image_files)
    return len(image_files), total


def optimize_pedal_reference(source: Path, destination: Path) -> tuple[Path, int]:
    """Create a compact pedal image while preserving genuine transparency.

    Opaque artwork is encoded as high-quality JPEG instead of lossless PNG;
    transparent artwork remains PNG so cut-out edges and shadows are retained.
    """
    destination.parent.mkdir(parents=True, exist_ok=True)
    with Image.open(source) as opened:
        image = fit_image(opened.copy(), 512)
        if has_real_alpha(image):
            output = destination.with_suffix(".png")
            image.convert("RGBA").save(
                output, format="PNG", optimize=True, compress_level=9
            )
        else:
            output = destination.with_suffix(".jpg")
            image.convert("RGB").save(
                output, format="JPEG", quality=88, optimize=True,
                progressive=True, subsampling=2
            )
    return output, output.stat().st_size


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--source", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    parser.add_argument("--max-image-bytes", type=int, default=7_000_000)
    parser.add_argument(
        "--pedal-asset", action="append", default=[], metavar="NAME=PATH",
        help="Optimize a pedal artwork image into the embedded pedal asset catalogue."
    )
    # Retain the previous single-image arguments for older workflows.
    parser.add_argument("--pedal-source", type=Path)
    parser.add_argument("--pedal-output", type=Path)
    args = parser.parse_args()

    if (args.pedal_source is None) != (args.pedal_output is None):
        raise SystemExit("--pedal-source and --pedal-output must be supplied together")

    source_root = args.source.resolve()
    output_root = args.output.resolve()
    pedal_source = args.pedal_source.resolve() if args.pedal_source is not None else None
    pedal_output = args.pedal_output.resolve() if args.pedal_output is not None else None
    pedal_assets: list[tuple[str, Path]] = []
    for specification in args.pedal_asset:
        name, separator, raw_path = specification.partition("=")
        if not separator or not name.strip() or not raw_path.strip():
            raise SystemExit(f"Invalid --pedal-asset value: {specification!r}; expected NAME=PATH")
        safe_name = name.strip()
        if not safe_name.replace("_", "").isalnum():
            raise SystemExit(f"Invalid pedal asset name: {safe_name!r}")
        source_path = Path(raw_path).resolve()
        if not source_path.is_file():
            raise SystemExit(f"Pedal reference image is missing: {source_path}")
        if any(existing == safe_name for existing, _ in pedal_assets):
            raise SystemExit(f"Duplicate pedal asset name: {safe_name}")
        pedal_assets.append((safe_name, source_path))
    if pedal_source is not None and not pedal_source.is_file():
        raise SystemExit(f"Pedal reference image is missing: {pedal_source}")
    if args.max_image_bytes <= 0:
        raise SystemExit("--max-image-bytes must be positive")

    last_total = 0
    for maximum, quality in ENCODING_STAGES:
        count, total = prepare(source_root, output_root, maximum, quality)
        last_total = total
        print(
            f"Skin asset pass: {count} images, max dimension {maximum}px, "
            f"JPEG quality {quality}, total {total:,} bytes ({total / 1_000_000:.2f} MB)"
        )
        if total <= args.max_image_bytes:
            print(
                f"Optimized embedded library ready: {count} skins, "
                f"{total:,} image bytes; originals were not modified."
            )
            # Generate pedal assets after prepare(), which recreates the output directory.
            pedal_total = 0
            for asset_name, asset_source in pedal_assets:
                pedal_output_path = output_root / "pedals" / asset_name
                optimized_path, pedal_bytes = optimize_pedal_reference(asset_source, pedal_output_path)
                pedal_total += pedal_bytes
                print(
                    f"Optimized embedded {asset_name} pedal artwork: "
                    f"{optimized_path.suffix} {pedal_bytes:,} bytes"
                )
            if pedal_source is not None and pedal_output is not None:
                _, pedal_bytes = optimize_pedal_reference(pedal_source, pedal_output)
                pedal_total += pedal_bytes
                print(f"Optimized embedded legacy pedal artwork: {pedal_bytes:,} bytes")
            combined_total = total + pedal_total
            print(
                f"Combined embedded artwork budget: {combined_total:,} bytes "
                f"({combined_total / 1_000_000:.2f} MB)"
            )
            if combined_total <= 4_800_000:
                print(
                    f"Combined embedded artwork fits release budget: "
                    f"{combined_total:,} / 4,800,000 bytes."
                )
                return 0

            last_total = combined_total
            print(
                f"Combined artwork is {combined_total:,} bytes; "
                "trying the next smaller skin encoding while retaining all artwork."
            )

    raise SystemExit(
        "Could not fit the complete 154-skin library and all pedal artwork "
        f"within the 4,800,000-byte combined budget. Smallest combined pass: "
        f"{last_total:,} bytes; original artwork was not changed."
    )


if __name__ == "__main__":
    raise SystemExit(main())
