#!/usr/bin/env python3
"""Generate cohesive UNA-style PNG icons for Blaze Sundial."""

from __future__ import annotations

import math
import os
import sys
from pathlib import Path

from PIL import Image

REPO_ROOT = Path(__file__).resolve().parent.parent
KIT_ROOT = Path(os.environ.get("UNA_APP_KIT", REPO_ROOT.parent / "una-app-kit"))
sys.path.insert(0, str(KIT_ROOT / "python"))

from una_kit_icons import (  # noqa: E402
    AMBER,
    CANVAS,
    SILVER,
    TEAL_DEEP,
    TEAL_MAIN,
    draw_capsule,
    paint_layer,
    save_icon_pair,
    xf,
)


def render_sundial(
    canvas: Image.Image,
    scale: float = 1.0,
    ox: float = 300.0,
    oy: float = 300.0,
    stroke_boost: float = 1.0,
) -> None:
    """Composite a bold geometric sundial emblem (teal dial + amber sun & gnomon)."""
    s = scale * stroke_boost
    cx, cy = xf((300, 300), scale, ox, oy)
    r_outer = 212 * scale
    ring_w = max(24 * s, 18)

    # Outer teal dial ring
    ring_layer = paint_layer(
        canvas.width,
        TEAL_MAIN,
        lambda d: d.ellipse(
            (cx - r_outer, cy - r_outer, cx + r_outer, cy + r_outer),
            outline=255,
            width=int(ring_w),
        ),
    )

    # Deep teal base horizon inside dial
    h_left = xf((144, 344), scale, ox, oy)
    h_right = xf((456, 344), scale, ox, oy)
    base_layer = paint_layer(
        canvas.width,
        TEAL_DEEP,
        lambda d: draw_capsule(d, h_left, h_right, 34 * s),
    )

    # Cardinal tick marks in silver
    ticks_layer = paint_layer(
        canvas.width,
        SILVER,
        lambda d: [
            draw_capsule(
                d,
                xf(
                    (
                        300 + 136 * math.cos(a),
                        300 + 136 * math.sin(a),
                    ),
                    scale,
                    ox,
                    oy,
                ),
                xf(
                    (
                        300 + 178 * math.cos(a),
                        300 + 178 * math.sin(a),
                    ),
                    scale,
                    ox,
                    oy,
                ),
                24 * s,
            )
            for a in (0.0, math.pi * 0.5, math.pi, -math.pi * 0.5)
        ],
    )

    # Amber gnomon pointer & rising sun dot
    g_base = xf((300, 344), scale, ox, oy)
    g_tip = xf((386, 188), scale, ox, oy)
    sun_x, sun_y = xf((206, 210), scale, ox, oy)
    sun_r = 44 * s
    hub_r = 30 * s

    amber_layer = paint_layer(
        canvas.width,
        AMBER,
        lambda d: (
            draw_capsule(d, g_base, g_tip, 38 * s),
            d.ellipse((sun_x - sun_r, sun_y - sun_r, sun_x + sun_r, sun_y + sun_r), fill=255),
            d.ellipse((cx - hub_r, 344 * scale + (oy - 300 * scale) - hub_r,
                       cx + hub_r, 344 * scale + (oy - 300 * scale) + hub_r), fill=255),
        ),
    )

    canvas.alpha_composite(ring_layer)
    canvas.alpha_composite(ticks_layer)
    canvas.alpha_composite(base_layer)
    canvas.alpha_composite(amber_layer)


def main() -> None:
    res_dir = REPO_ROOT / "Resources"
    res_dir.mkdir(parents=True, exist_ok=True)

    canvas60 = Image.new("RGBA", (CANVAS, CANVAS), (0, 0, 0, 0))
    render_sundial(canvas60, scale=0.95, ox=300.0, oy=300.0, stroke_boost=1.0)

    canvas30 = Image.new("RGBA", (CANVAS, CANVAS), (0, 0, 0, 0))
    render_sundial(canvas30, scale=0.96, ox=300.0, oy=300.0, stroke_boost=1.12)

    save_icon_pair(canvas60, canvas30, res_dir)
    for name in ("icon_60x60.png", "icon_30x30.png"):
        im = Image.open(res_dir / name)
        print(f"Generated {res_dir / name}: {im.size[0]}x{im.size[1]} {im.mode}")


if __name__ == "__main__":
    main()
