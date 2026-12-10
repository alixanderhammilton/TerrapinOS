import sys
from PIL import Image, ImageSequence

if len(sys.argv) < 4:
    print("Usage: python3 gif2header.py <input.gif> <output.h> <size>")
    sys.exit(1)

gif_path, out_path, size = sys.argv[1], sys.argv[2], int(sys.argv[3])
im = Image.open(gif_path)

frames = []
for frame in ImageSequence.Iterator(im):
    # Convert to RGBA and resize cleanly
    rgba = frame.convert("RGBA").resize((size, size), Image.Resampling.LANCZOS)
    frames.append(list(rgba.getdata()))

with open(out_path, "w") as f:
    f.write("#pragma once\n#include <stdint.h>\n\n")
    f.write(f"#define LOADER_WIDTH  {size}\n")
    f.write(f"#define LOADER_HEIGHT {size}\n")
    f.write(f"#define LOADER_FRAMES {len(frames)}\n\n")
    f.write(f"static const uint8_t loader_frames[LOADER_FRAMES][LOADER_WIDTH * LOADER_HEIGHT * 4] = {{\n")
    for frame in frames:
        f.write("    {")
        f.write(",".join(f"{r},{g},{b},{a}" for (r, g, b, a) in frame))
        f.write("},\n")
    f.write("};\n")
