
from PIL import Image
from pathlib import Path

SOURCE = Path("graphics/original/buildings/hub.png")
OUTPUT = Path("source/hub_sprite.h")

SIZE = 64

def rgb15(r, g, b, a):
    if a < 128:
        return 0

    color = (
        (r >> 3)
        | ((g >> 3) << 5)
        | ((b >> 3) << 10)
    )

    return color | 0x8000

def main():
    if not SOURCE.exists():
        raise FileNotFoundError(SOURCE)

    image = Image.open(SOURCE).convert("RGBA")
    image = image.resize(
        (SIZE, SIZE),
        Image.Resampling.LANCZOS
    )

    pixels = []

    for r, g, b, a in image.getdata():
        pixels.append(rgb15(r, g, b, a))

    OUTPUT.parent.mkdir(parents=True, exist_ok=True)

    with OUTPUT.open("w") as file:
        file.write("#ifndef HUB_SPRITE_H\n")
        file.write("#define HUB_SPRITE_H\n\n")
        file.write("#include <nds.h>\n\n")
        file.write("#define HUB_WIDTH 64\n")
        file.write("#define HUB_HEIGHT 64\n\n")
        file.write("static const u16 hubPixels[4096] = {\n")

        for i in range(0, len(pixels), 16):
            line = ", ".join(
                f"0x{p:04X}" for p in pixels[i:i + 16]
            )
            file.write("    " + line + ",\n")

        file.write("};\n\n#endif\n")

    print("Hub sprite converted successfully.")

if __name__ == "__main__":
    main()
