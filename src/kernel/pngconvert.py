
#!/usr/bin/env python3

import sys
from PIL import Image

if len(sys.argv) != 3:
    print("Usage: png_to_header.py input.png output.h")
    sys.exit(1)

input_file = sys.argv[1]
output_file = sys.argv[2]

image = Image.open(input_file).convert("RGBA")

if image.size != (420, 420):
    raise SystemExit(
        f"Expected 420x420 image, got {image.width}x{image.height}"
    )

# Composite transparency onto the requested background.
background = Image.new("RGBA", (420, 420), (192, 192, 192, 255))
background.alpha_composite(image)
image = background.convert("RGB")

with open(output_file, "w") as f:
    f.write("#ifndef TPNERR_BITMAP_H\n")
    f.write("#define TPNERR_BITMAP_H\n\n")
    f.write("#include <stdint.h>\n\n")
    f.write("#define TPNERR_WIDTH 420\n")
    f.write("#define TPNERR_HEIGHT 420\n\n")
    f.write("static const uint32_t tpnerr_pixels[420 * 420] = {\n")

    pixels = list(image.getdata())

    for i in range(0, len(pixels), 7):
        chunk = pixels[i:i + 7]
        values = [
            f"0x{r:02X}{g:02X}{b:02X}"
            for r, g, b in chunk
        ]
        f.write("    " + ", ".join(values) + ",\n")

    f.write("};\n\n")
    f.write("#endif\n")

print(f"Generated {output_file}")
