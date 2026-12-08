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
"""The frame every screenshot gets: the platform's rounded corners and a soft
shadow on a transparent margin.

Shared by the CI set renderer and the user manual's post-processing, so an
image from either looks alike. Sizes are logical pixels, scaled by the
capture's DPR; all drawing is on integer coordinates, so the result depends
only on the inputs and the Pillow version.
"""

from __future__ import annotations

from PIL import Image, ImageChops, ImageDraw, ImageFilter

SHADOW_OPACITY = 0.30
SHADOW_OFFSET_Y = 4


def apply_frame(image: Image.Image, radius: int, shadow: int, padding: int,
                dpr: int) -> Image.Image:
    """Round the corners by @p radius, then put the image on a transparent
    margin of @p padding with a shadow blurred by @p shadow below it."""
    radius, blur, pad = int(radius) * dpr, int(shadow) * dpr, int(padding) * dpr
    image = image.convert("RGBA")
    w, h = image.size
    if radius:
        mask = Image.new("L", image.size, 0)
        ImageDraw.Draw(mask).rounded_rectangle((0, 0, w - 1, h - 1), radius=radius, fill=255)
        image.putalpha(ImageChops.multiply(image.getchannel("A"), mask))
    canvas = Image.new("RGBA", (w + 2 * pad, h + 2 * pad), (0, 0, 0, 0))
    if blur:
        alpha = image.getchannel("A").point(lambda v: int(v * SHADOW_OPACITY))
        shadow_alpha = Image.new("L", canvas.size, 0)
        shadow_alpha.paste(alpha, (pad, pad + SHADOW_OFFSET_Y * dpr))
        shadow_alpha = shadow_alpha.filter(ImageFilter.GaussianBlur(blur / 2))
        shadow_layer = Image.new("RGBA", canvas.size, (0, 0, 0, 0))
        shadow_layer.putalpha(shadow_alpha)
        canvas = Image.alpha_composite(canvas, shadow_layer)
    layer = Image.new("RGBA", canvas.size, (0, 0, 0, 0))
    layer.paste(image, (pad, pad))
    return Image.alpha_composite(canvas, layer)
