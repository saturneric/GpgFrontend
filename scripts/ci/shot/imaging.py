# Copyright (C) 2021-2026 Saturneric <eric@bktus.com>
#
# This file is part of GpgFrontend.
#
# GpgFrontend is free software: you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation, either version 3 of the License, or
# (at your option) any later version.
#
# GpgFrontend is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with GpgFrontend. If not, see <https://www.gnu.org/licenses/>.
#
# SPDX-License-Identifier: GPL-3.0-or-later
"""What the CI set renderer does to a raw capture after the screenshot mode
wrote it: the shared frame (scripts/shot/shotframe.py, the one the manual's
pipeline draws too) and, for the stores, the framed window centred on an
opaque canvas of the exact size a store asks for.
"""

from __future__ import annotations

import sys
from dataclasses import dataclass
from pathlib import Path

from PIL import Image

SHOT = Path(__file__).resolve().parents[2] / "shot"
if str(SHOT) not in sys.path:
    sys.path.insert(0, str(SHOT))

import shotframe  # noqa: E402


@dataclass(frozen=True)
class Frame:
    radius: int  # logical pixels
    shadow: int = 12
    padding: int = 24


def apply_frame(image: Image.Image, frame: Frame, dpr: int) -> Image.Image:
    return shotframe.apply_frame(image, frame.radius, frame.shadow, frame.padding, dpr)


# Top and bottom of the store canvas's vertical gradient, per theme.
BACKDROPS = {
    "light": ((0xE9, 0xEE, 0xF5), (0xC9, 0xD6, 0xE8)),
    "dark": ((0x2A, 0x30, 0x3A), (0x12, 0x15, 0x1B)),
}


def backdrop(size: tuple[int, int], theme: str) -> Image.Image:
    top, bottom = BACKDROPS[theme]
    w, h = size
    column = Image.new("RGB", (1, h))
    for y in range(h):
        t = y / max(h - 1, 1)
        column.putpixel((0, y), tuple(round(a + (b - a) * t) for a, b in zip(top, bottom)))
    return column.resize((w, h))


def fit_scale(content: tuple[int, int], canvas: tuple[int, int], margin: float = 0.06) -> float:
    """How much @p content shrinks to sit inside @p canvas with @p margin of
    the canvas free on each side. Never more than 1: a capture is never
    enlarged, which would blur it."""
    room_w = canvas[0] * (1 - 2 * margin)
    room_h = canvas[1] * (1 - 2 * margin)
    return min(1.0, room_w / content[0], room_h / content[1])


def on_canvas(framed: Image.Image, size: tuple[int, int], theme: str) -> Image.Image:
    """The framed window centred on an opaque canvas of exactly @p size. The
    stores refuse transparency, so the result is RGB."""
    scale = fit_scale(framed.size, size)
    if scale < 1.0:
        framed = framed.resize((round(framed.width * scale), round(framed.height * scale)),
                               Image.Resampling.LANCZOS)
    canvas = backdrop(size, theme).convert("RGBA")
    layer = Image.new("RGBA", size, (0, 0, 0, 0))
    layer.paste(framed, ((size[0] - framed.width) // 2, (size[1] - framed.height) // 2))
    return Image.alpha_composite(canvas, layer).convert("RGB")


def save_png(image: Image.Image, path: Path) -> None:
    path.parent.mkdir(parents=True, exist_ok=True)
    image.save(path, format="PNG", optimize=True)


def frame_file(raw: Path, out: Path, frame: Frame, dpr: int) -> Image.Image:
    with Image.open(raw) as opened:
        framed = apply_frame(opened, frame, dpr)
    save_png(framed, out)
    return framed
