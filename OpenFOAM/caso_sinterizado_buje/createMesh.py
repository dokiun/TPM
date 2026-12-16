#!/usr/bin/env python3
"""Adapt the existing annular blockMesh topology to the green compact."""

from pathlib import Path
import re


CASE_DIR = Path(__file__).resolve().parent
SOURCE = CASE_DIR.parent / "caso_llenado_buje" / "system" / "blockMeshDict"
TARGET = CASE_DIR / "system" / "blockMeshDict"

GREEN_OUTER_RADIUS = 0.015 / (1.0 - 0.018)
SOURCE_OUTER_RADIUS = 0.015272285
GREEN_HEIGHT = 0.020 / (1.0 - 0.018)
SOURCE_HEIGHT = 0.043263
RADIAL_CELLS = 15
TANGENTIAL_CELLS = 6
AXIAL_CELLS = 52

NUMBER = r"[-+]?(?:\d+(?:\.\d*)?|\.\d+)(?:[eE][-+]?\d+)?"
TRIPLE = re.compile(
    rf"\(\s*({NUMBER})\s+({NUMBER})\s+({NUMBER})\s*\)"
)


def adapt_points(match, radial_scale):
    def replace_point(point):
        x, y, z = (float(value) for value in point.groups())
        if abs(z) < 1e-12:
            z = 0.0
        elif abs(z - SOURCE_HEIGHT) < 1e-9:
            z = GREEN_HEIGHT
        else:
            raise ValueError(f"Unexpected axial coordinate in source mesh: {z}")
        return f"({x * radial_scale:.12g} {y * radial_scale:.12g} {z:.12g})"

    body = TRIPLE.sub(replace_point, match.group("body"))
    return match.group("head") + body + match.group("tail")


def main() -> None:
    if not SOURCE.is_file():
        raise FileNotFoundError(f"Could not find source mesh dictionary: {SOURCE}")

    text = SOURCE.read_text(encoding="utf-8")
    radial_scale = GREEN_OUTER_RADIUS / SOURCE_OUTER_RADIUS

    for section in ("vertices", "edges"):
        pattern = re.compile(
            rf"(?P<head>\b{section}\s*\()"
            rf"(?P<body>.*?)"
            rf"(?P<tail>\)\s*;)",
            re.DOTALL,
        )
        text, count = pattern.subn(
            lambda match: adapt_points(match, radial_scale),
            text,
            count=1,
        )
        if count != 1:
            raise ValueError(f"Could not transform the {section} section")

    text, block_count = re.subn(
        r"(\bhex\s+\([^)]*\)\s*\(\s*)\d+\s+\d+\s+\d+"
        r"(\s*\)\s*simpleGrading)",
        rf"\g<1>{RADIAL_CELLS} {TANGENTIAL_CELLS} {AXIAL_CELLS}\g<2>",
        text,
    )
    if block_count != 32:
        raise ValueError(f"Expected 32 annular blocks, found {block_count}")

    text, patch_count = re.subn(r"\bpatch\s+inlet\b", "patch topSurface", text)
    if patch_count != 1:
        raise ValueError("Could not rename the top inlet patch")

    TARGET.parent.mkdir(parents=True, exist_ok=True)
    TARGET.write_text(text, encoding="utf-8")
    print(
        "Generated thermal mesh dictionary: "
        f"Rout={GREEN_OUTER_RADIUS * 1000:.5f} mm, "
        f"height={GREEN_HEIGHT * 1000:.5f} mm, "
        f"axial cells/block={AXIAL_CELLS}"
    )


if __name__ == "__main__":
    main()
