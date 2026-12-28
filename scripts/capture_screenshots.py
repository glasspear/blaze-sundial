#!/usr/bin/env python3
"""Capture store preview screenshots from BlazeSundialSimulator."""

from __future__ import annotations

import json
import os
import subprocess
import sys
import tempfile
from pathlib import Path

REPO_ROOT = Path(__file__).resolve().parent.parent
KIT_ROOT = Path(os.environ.get("UNA_APP_KIT", REPO_ROOT.parent / "una-app-kit"))
sys.path.insert(0, str(KIT_ROOT / "python"))

from capture_screenshots import upscale_and_save  # noqa: E402


PRESETS = [
    (
        "01_sundial_dark",
        {
            "schema_version": 1,
            "style": "sundial",
            "light_theme": False,
            "accent": "amber",
            "show_step_arc": True,
            "show_activity_arc": True,
            "hr_enabled": True,
            "cuckoo_chime": False,
            "cuckoo_vibrate": False,
            "cuckoo_start_hour": 8,
            "cuckoo_end_hour": 21,
            "slots": {
                "top": "date",
                "left": "steps",
                "right": "battery",
                "bottom": "hr",
                "sub": "active_min",
            },
        },
    ),
    (
        "02_sundial_light",
        {
            "schema_version": 1,
            "style": "sundial",
            "light_theme": True,
            "accent": "teal",
            "show_step_arc": True,
            "show_activity_arc": True,
            "hr_enabled": True,
            "cuckoo_chime": True,
            "cuckoo_vibrate": False,
            "cuckoo_start_hour": 8,
            "cuckoo_end_hour": 21,
            "slots": {
                "top": "date",
                "left": "steps",
                "right": "battery",
                "bottom": "hr",
                "sub": "active_min",
            },
        },
    ),
    (
        "03_trail_mode",
        {
            "schema_version": 1,
            "style": "trail",
            "light_theme": False,
            "accent": "cyan",
            "show_step_arc": True,
            "show_activity_arc": True,
            "hr_enabled": True,
            "cuckoo_chime": False,
            "cuckoo_vibrate": False,
            "cuckoo_start_hour": 8,
            "cuckoo_end_hour": 21,
            "slots": {
                "top": "date",
                "left": "steps",
                "right": "battery",
                "bottom": "hr",
                "sub": "day_progress",
            },
        },
    ),
    (
        "04_analog_dial",
        {
            "schema_version": 1,
            "style": "analog",
            "light_theme": False,
            "accent": "amber",
            "show_step_arc": True,
            "show_activity_arc": True,
            "hr_enabled": True,
            "cuckoo_chime": False,
            "cuckoo_vibrate": False,
            "cuckoo_start_hour": 8,
            "cuckoo_end_hour": 21,
            "slots": {
                "top": "date",
                "left": "steps",
                "right": "battery",
                "bottom": "hr",
                "sub": "none",
            },
        },
    ),
    (
        "05_peak_stacked",
        {
            "schema_version": 1,
            "style": "peak",
            "light_theme": False,
            "solar_palette": True,
            "auto_theme": False,
            "peak_icons": True,
            "accent": "teal",
            "show_step_arc": True,
            "show_activity_arc": True,
            "hr_enabled": True,
            "cuckoo_chime": False,
            "cuckoo_vibrate": False,
            "cuckoo_start_hour": 8,
            "cuckoo_end_hour": 21,
            "slots": {
                "top": "date",
                "left": "steps",
                "right": "hr",
                "bottom": "active_min",
                "sub": "battery",
            },
        },
    ),
]


def main() -> None:
    app_sim = (
        REPO_ROOT
        / "Software"
        / "Apps"
        / "LVGL-GUI"
        / "simulator"
        / "build"
        / "bin"
        / "BlazeSundialSimulator"
    )
    if not app_sim.is_file():
        raise SystemExit("Simulator not built yet. Run ./scripts/build_simulators.sh first.")

    app_out_dir = REPO_ROOT / "Resources" / "previews" / "app"
    app_out_dir.mkdir(parents=True, exist_ok=True)
    env = os.environ.copy()
    env["SDL_VIDEODRIVER"] = "dummy"

    for stem, cfg in PRESETS:
        with tempfile.TemporaryDirectory(prefix=f"blaze_sundial_{stem}_") as tmp:
            tmp_path = Path(tmp)
            sim_cwd = tmp_path / "a" / "b" / "c" / "d" / "e"
            sim_cwd.mkdir(parents=True, exist_ok=True)
            for shared_dir in (tmp_path / "Output" / "SharedData", tmp_path / "SharedData"):
                shared_dir.mkdir(parents=True, exist_ok=True)
                (shared_dir / "face.json").write_text(
                    json.dumps(cfg, indent=2) + "\n",
                    encoding="utf-8",
                )

            cap_dir = tmp_path / "captures"
            cap_dir.mkdir(parents=True, exist_ok=True)

            subprocess.run(
                [str(app_sim), "--scale", "1", "--capture-dir", str(cap_dir)],
                cwd=sim_cwd,
                env=env,
                check=True,
            )

            src = cap_dir / "face.bmp"
            dst = app_out_dir / f"{stem}.png"
            w, h = upscale_and_save(src, dst, scale=2)
            print(f"Saved {dst} ({w}x{h})")


if __name__ == "__main__":
    main()
