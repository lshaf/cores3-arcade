# PlatformIO post-build: merge bootloader + partitions + app into one flat image
# that M5Burner can flash from offset 0. Output: builds/cores3-arcade.bin
Import("env")
import os
import traceback

BUILD_DIR   = env.subst("$BUILD_DIR")
PROJECT_DIR = env.get("PROJECT_DIR")
BUILDS_DIR  = os.path.join(PROJECT_DIR, "builds")
os.makedirs(BUILDS_DIR, exist_ok=True)
OUTPUT_PATH = os.path.join(BUILDS_DIR, "cores3-arcade.bin")

# ESP32-S3 boots from offset 0 (classic ESP32 uses 0x1000).
mcu = env.BoardConfig().get("build.mcu", "")
boot_offset = 0x1000 if mcu == "esp32" else 0

OFFSETS = {"boot": boot_offset, "part": 0x8000, "app": 0x10000}
FILES = {
    "boot": os.path.join(BUILD_DIR, "bootloader.bin"),
    "part": os.path.join(BUILD_DIR, "partitions.bin"),
    "app":  os.path.join(BUILD_DIR, "firmware.bin"),
}


def _merge(source, target, env):
    try:
        items = []
        for name, path in FILES.items():
            if os.path.isfile(path):
                with open(path, "rb") as f:
                    data = f.read()
                items.append((name, OFFSETS[name], data))
                print("[merge] +", name, hex(OFFSETS[name]), hex(len(data)))
            else:
                print("[merge] missing", name, "->", path)
        if not any(n == "app" for n, _, _ in items):
            print("[merge] ERROR: firmware.bin not found; aborting")
            return
        size = max(o + len(d) for _, o, d in items)
        buf = bytearray(size)
        for _, o, d in items:
            buf[o:o + len(d)] = d
        with open(OUTPUT_PATH, "wb") as f:
            f.write(buf)
        print("[merge] wrote", OUTPUT_PATH, hex(len(buf)))
    except Exception:
        traceback.print_exc()


env.AddPostAction(FILES["app"], _merge)
print("[merge] registered post-build merge ->", OUTPUT_PATH)
