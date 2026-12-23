"""Capture the production scene with ImGui events supplied by capture_main.cpp."""
from pathlib import Path
import json
import os
import subprocess
import time

import win32con
import win32gui
from PIL import Image, ImageChops

from smoke import ROOT, OUTPUT, short_path, window_for


def wait_capture(path, process):
    deadline = time.monotonic() + 15
    while not path.is_file() and process.poll() is None and time.monotonic() < deadline:
        time.sleep(0.05)
    if not path.is_file():
        raise RuntimeError(f"Screenshot not captured: {path}")
    # The layer writes the capture synchronously during present.
    time.sleep(0.15)


def capture(lab):
    destination = OUTPUT / "interactions" / f"lab{lab}"
    destination.mkdir(parents=True, exist_ok=True)
    env = os.environ.copy()
    env["VK_INSTANCE_LAYERS"] = "VK_LAYER_LUNARG_screenshot"
    env["VK_SCREENSHOT_FRAMES"] = "10,100"
    env["VK_SCREENSHOT_DIR"] = short_path(destination)
    env["VK_LAYER_ENABLES"] = "VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT"
    # Remove only captures produced by this script before a repeated verification run.
    for filename in ("10.ppm", "100.ppm", "500.ppm", "default.png", "changed.png"):
        (destination / filename).unlink(missing_ok=True)
    executable = ROOT / "build" / "verification" / "Release" / f"CG_Verify_{lab}.exe"
    with (destination / "run.log").open("wb") as log:
        process = subprocess.Popen([str(executable)], cwd=ROOT, env=env, stdout=log, stderr=log)
        try:
            wait_capture(destination / "10.ppm", process)
            hwnd = window_for(process.pid)
            if not hwnd:
                raise RuntimeError("Application window was not created")
            wait_capture(destination / "100.ppm", process)
        finally:
            hwnd = window_for(process.pid)
            if hwnd:
                win32gui.PostMessage(hwnd, win32con.WM_CLOSE, 0, 0)
            try:
                code = process.wait(timeout=10)
            except subprocess.TimeoutExpired:
                process.terminate()
                process.wait(timeout=5)
                raise RuntimeError("Application did not close")
    for source, target in (("10.ppm", "default.png"), ("100.ppm", "changed.png")):
        with Image.open(destination / source) as image:
            image.save(destination / target)
    with Image.open(destination / "default.png") as first, Image.open(destination / "changed.png") as last:
        # Compare the scene outside the control panel.
        difference = ImageChops.difference(first, last).crop((400, 0, first.width, first.height))
        changed = difference.getbbox() is not None
    text = (destination / "run.log").read_text(encoding="utf-8", errors="replace")
    result = {"exit_code": code, "scene_changed": changed,
              "validation_errors": text.count("Validation Error") + text.count("[ERROR:")}
    print(f"Lab {lab} interaction: {result}", flush=True)
    if code != 0 or not changed or result["validation_errors"]:
        raise RuntimeError(f"Lab {lab}: interaction verification failed")
    return result


if __name__ == "__main__":
    results = {f"lab{lab}": capture(lab) for lab in range(1, 5)}
    (OUTPUT / "interaction-results.json").write_text(json.dumps(results, indent=2), encoding="utf-8")
