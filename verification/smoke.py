"""Run the four Vulkan apps, capture actual swapchain frames and close their windows."""
from pathlib import Path
import ctypes
import hashlib
import json
import os
import subprocess
import time

import win32con
import win32gui
import win32process
from PIL import Image

ROOT = Path(__file__).resolve().parent.parent
OUTPUT = ROOT / "verification"


def short_path(path):
    buffer = ctypes.create_unicode_buffer(32768)
    length = ctypes.windll.kernel32.GetShortPathNameW(str(path), buffer, len(buffer))
    return buffer.value if length else str(path)


def window_for(pid):
    windows = []

    def collect(hwnd, _):
        if win32gui.IsWindowVisible(hwnd) and win32process.GetWindowThreadProcessId(hwnd)[1] == pid:
            windows.append(hwnd)

    win32gui.EnumWindows(collect, None)
    return windows[0] if windows else None


def run(lab):
    destination = OUTPUT / "screenshots" / f"lab{lab}"
    destination.mkdir(parents=True, exist_ok=True)
    env = os.environ.copy()
    env["VK_INSTANCE_LAYERS"] = "VK_LAYER_LUNARG_screenshot"
    env["VK_SCREENSHOT_FRAMES"] = "10,40"
    env["VK_SCREENSHOT_DIR"] = short_path(destination)
    env["VK_LAYER_ENABLES"] = "VK_VALIDATION_FEATURE_ENABLE_SYNCHRONIZATION_VALIDATION_EXT"
    executable = ROOT / "build" / "bin" / "Release" / f"CG_Lab_{lab}.exe"
    log = OUTPUT / f"lab{lab}.log"
    with log.open("wb") as stream:
        process = subprocess.Popen([str(executable)], cwd=ROOT, env=env, stdout=stream, stderr=stream)
        time.sleep(3)
        hwnd = window_for(process.pid)
        if hwnd:
            # Exercise swapchain recreation without touching the user's mouse.
            win32gui.SetWindowPos(hwnd, None, 30, 30, 1100, 730, win32con.SWP_NOZORDER | win32con.SWP_NOACTIVATE)
            time.sleep(1)
            win32gui.PostMessage(hwnd, win32con.WM_CLOSE, 0, 0)
        try:
            code = process.wait(timeout=15)
        except subprocess.TimeoutExpired:
            process.terminate()
            process.wait(timeout=5)
            raise RuntimeError(f"Lab {lab} did not close normally")
    text = log.read_text(encoding="utf-8", errors="replace")
    captures = list(destination.glob("*.ppm")) + list(destination.glob("*.png"))
    for capture in captures:
        if capture.suffix == ".ppm":
            with Image.open(capture) as image:
                image.save(capture.with_suffix(".png"))
    result = {
        "exit_code": code,
        "window_created": hwnd is not None,
        "validation_errors": text.count("Validation Error") + text.count("[ERROR:"),
        "validation_warnings": text.count("Validation Warning"),
        "captures": [str(p.relative_to(ROOT)) for p in sorted(destination.glob("*.png"))],
    }
    print(f"Lab {lab}: {json.dumps(result, ensure_ascii=False)}", flush=True)
    if code != 0 or not hwnd or result["validation_errors"] or not captures:
        raise RuntimeError(f"Lab {lab} failed. See {log}")
    return result


if __name__ == "__main__":
    results = {f"lab{lab}": run(lab) for lab in range(1, 5)}
    manifest = json.loads((OUTPUT / "original-sources.sha256.json").read_text(encoding="utf-8"))
    source = Path(manifest["source"])
    changed = [name for name, digest in manifest["sha256"].items()
               if not (source / name).is_file() or hashlib.sha256((source / name).read_bytes()).hexdigest() != digest]
    results["original_sources"] = {"checked_files": len(manifest["sha256"]), "changed": changed}
    (OUTPUT / "results.json").write_text(json.dumps(results, ensure_ascii=False, indent=2), encoding="utf-8")
    if changed:
        raise RuntimeError("Original source files were changed: " + ", ".join(changed))
    print("PASS: all four applications; original source files unchanged.")
