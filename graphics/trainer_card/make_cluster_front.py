#!/usr/bin/env python3
"""Generate the cluster Trainer Card tilemaps from the plain card's.

Two 30x20 16-bit GBA text tilemaps (1200 bytes each) are written next to this
script.  Both are one tile row taller than the plain card, so the card's bottom
edge does not jump when it is flipped.

cluster_front.bin, from front.bin:

  rows  0..3  <- front.bin rows  0..3   (top border + TRAINER CARD / IDNo. header)
  rows  4..12 <- front.bin rows  5..13  (card body; drops the BADGES label row)
  row  13     <- front.bin row  14      (band row; BADGES label cells -> band)
  rows 14..15 <- front.bin rows 15..16  (badge row 1, slots 1..8)
  rows 16..17 <- front.bin rows 15..16  (badge row 2, slots 1..8, 2 tiles below row 1)
  row  18     <- front.bin row  17      (inner bottom frame)
  row  19     <- front.bin row  18      (outer bottom border with its curves)

cluster_back.bin, from back.bin:

  rows  0..16 <- back.bin rows  0..16   (header, stats body, stat icons)
  row  17     <- back.bin row  15       (blank text row: bottom margin, as row 5 at the top,
                                         with the left line marker at col 2 blanked to body)
  row  18     <- back.bin row  17       (inner bottom frame)
  row  19     <- back.bin row  18       (outer bottom border with its curves)
"""

from pathlib import Path
import struct

WIDTH = 30
HEIGHT = 20
ROW_BYTES = WIDTH * 2
EXPECTED_SIZE = WIDTH * HEIGHT * 2

FRONT_ROW_MAP = (
    list(range(0, 4)) + list(range(5, 14)) + [14] + [15, 16] + [15, 16] + [17, 18]
)
# rows 0..16 followed by back.bin's blank text row 15, inner frame 17, border 18.
BACK_ROW_MAP = list(range(0, 17)) + [15, 17, 18]

# front.bin's BADGES label row becomes the cluster card's band-only row.
BAND_ROW = 13  # output row filled from front.bin row 14
BAND_LABEL_FIRST_COL = 3  # "BADGES" occupies cols 3..8 inclusive
BAND_LABEL_COLS = 6
BAND_TILE = 0x0004

# back.bin's blank text row 15 still carries the left line marker (0x004F) at
# col 2; the bottom margin has no ruled line above it, so that one cell becomes
# plain body.  Cols 0, 1 and the right edge (28, 29) are left as back.bin has them.
BACK_MARGIN_ROW = 17  # output row filled from back.bin row 15
BACK_MARGIN_MARKER_COL = 2
BODY_TILE = 0x0001

# First row printed for each card, so the rows that changed are visible.
FRONT_FIRST_PRINT_ROW = 12
BACK_FIRST_PRINT_ROW = 15


def build_tilemap(src: Path, row_map) -> bytearray:
    if len(row_map) != HEIGHT:
        raise ValueError(f"{src} row map has {len(row_map)} rows; expected {HEIGHT}")
    data = src.read_bytes()
    if len(data) != EXPECTED_SIZE:
        raise ValueError(f"{src} is {len(data)} bytes; expected {EXPECTED_SIZE}")

    out = bytearray()
    for src_row in row_map:
        start = src_row * ROW_BYTES
        out.extend(data[start : start + ROW_BYTES])
    return out


def print_rows(dst: Path, out: bytearray, first_row: int) -> None:
    pals = sorted({(entry >> 12) & 0xF for (entry,) in struct.iter_unpack("<H", out)})
    print(f"Wrote {dst} ({len(out)} bytes); palette slots referenced: {pals}")
    for row in range(first_row, HEIGHT):
        entries = struct.unpack_from(f"<{WIDTH}H", out, row * ROW_BYTES)
        print(f"row {row:2}: " + " ".join(f"{entry:04X}" for entry in entries))


def main() -> None:
    here = Path(__file__).resolve().parent

    front_out = build_tilemap(here / "front.bin", FRONT_ROW_MAP)
    # Replace the label cells with plain band cells, keeping their palette bits.
    for col in range(BAND_LABEL_FIRST_COL, BAND_LABEL_FIRST_COL + BAND_LABEL_COLS):
        offset = BAND_ROW * ROW_BYTES + col * 2
        palette = struct.unpack_from("<H", front_out, offset)[0] & 0xF000
        struct.pack_into("<H", front_out, offset, BAND_TILE | palette)

    back_out = build_tilemap(here / "back.bin", BACK_ROW_MAP)
    # Blank the stray line marker in the bottom margin, keeping its palette bits.
    offset = BACK_MARGIN_ROW * ROW_BYTES + BACK_MARGIN_MARKER_COL * 2
    palette = struct.unpack_from("<H", back_out, offset)[0] & 0xF000
    struct.pack_into("<H", back_out, offset, BODY_TILE | palette)

    front_dst = here / "cluster_front.bin"
    back_dst = here / "cluster_back.bin"
    front_dst.write_bytes(front_out)
    back_dst.write_bytes(back_out)

    print_rows(front_dst, front_out, FRONT_FIRST_PRINT_ROW)
    print_rows(back_dst, back_out, BACK_FIRST_PRINT_ROW)


if __name__ == "__main__":
    main()
