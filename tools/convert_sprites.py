
from PIL import Image
from pathlib import Path

SOURCE = Path("graphics/original/buildings")
HUB_OUTPUT = Path("source/hub_sprite.h")
MACHINE_OUTPUT = Path("source/machine_sprites.h")
BELT_SOURCE = Path("graphics/original/belt/built")
BELT_OUTPUT = Path("source/belt_sprites.h")


def rgb15(r, g, b, a):
    if a < 128:
        return 0

    return (
        0x8000
        | (r >> 3)
        | ((g >> 3) << 5)
        | ((b >> 3) << 10)
    )


def convert_image(path, width, height):
    image = Image.open(path).convert("RGBA")
    image = image.resize(
        (width, height),
        Image.Resampling.LANCZOS
    )

    return [
        rgb15(r, g, b, a)
        for r, g, b, a in image.getdata()
    ]


def write_array(file, name, pixels):
    file.write(
        f"static const u16 {name}[{len(pixels)}] = {{\n"
    )

    for i in range(0, len(pixels), 12):
        line = ", ".join(
            f"0x{p:04X}" for p in pixels[i:i + 12]
        )
        file.write("    " + line + ",\n")

    file.write("};\n\n")


def main():
    hub = convert_image(SOURCE / "hub.png", 64, 64)

    with HUB_OUTPUT.open("w") as file:
        file.write("#ifndef HUB_SPRITE_H\n")
        file.write("#define HUB_SPRITE_H\n")
        file.write("#include <nds.h>\n\n")
        file.write("#define HUB_WIDTH 64\n")
        file.write("#define HUB_HEIGHT 64\n\n")
        write_array(file, "hubPixels", hub)
        file.write("#endif\n")

    machines = [
        ("extractor", "miner.png", 16, 16),
        ("belt", "belt_top.png", 16, 16),
        ("cutter", "cutter.png", 32, 16),
        ("rotater", "rotater.png", 16, 16),
        ("painter", "painter.png", 32, 16),
        ("mixer", "mixer.png", 32, 16),
        ("stacker", "stacker.png", 32, 16),
        ("balancer", "balancer.png", 32, 16),
    ]

    with MACHINE_OUTPUT.open("w") as file:
        file.write("#ifndef MACHINE_SPRITES_H\n")
        file.write("#define MACHINE_SPRITES_H\n")
        file.write("#include <nds.h>\n\n")

        for name, filename, width, height in machines:
            pixels = convert_image(
                SOURCE / filename,
                width,
                height
            )

            write_array(file, name + "Pixels", pixels)

            file.write(
                f"#define {name.upper()}_WIDTH {width}\n"
            )
            file.write(
                f"#define {name.upper()}_HEIGHT {height}\n\n"
            )

        file.write("#endif\n")

    # Convert all original Shapez straight-belt animation frames and corners.
    with BELT_OUTPUT.open("w") as file:
        file.write("#ifndef BELT_SPRITES_H\n")
        file.write("#define BELT_SPRITES_H\n")
        file.write("#include <nds.h>\n\n")
        file.write("#define BELT_FORWARD_WIDTH 16\n")
        file.write("#define BELT_FORWARD_HEIGHT 16\n")
        file.write("#define BELT_ANIM_FRAME_COUNT 14\n")
        file.write("#define BELT_CORNER_WIDTH 16\n")
        file.write("#define BELT_CORNER_HEIGHT 16\n\n")

        for frame in range(14):
            pixels = convert_image(
                BELT_SOURCE / f"forward_{frame}.png", 16, 16
            )
            write_array(file, f"beltForwardPixels{frame}", pixels)

        file.write("static const u16 *beltForwardFrames[BELT_ANIM_FRAME_COUNT] = {\n")
        for frame in range(14):
            file.write(f"    beltForwardPixels{frame},\n")
        file.write("};\n\n")

        for frame in range(14):
            pixels = convert_image(
                BELT_SOURCE / f"left_{frame}.png", 16, 16
            )
            write_array(file, f"beltLeftPixels{frame}", pixels)

        file.write("static const u16 *beltLeftFrames[BELT_ANIM_FRAME_COUNT] = {\\n")
        for frame in range(14):
            file.write(f"    beltLeftPixels{frame},\\n")
        file.write("};\\n\\n")

        for frame in range(14):
            pixels = convert_image(
                BELT_SOURCE / f"right_{frame}.png", 16, 16
            )
            write_array(file, f"beltRightPixels{frame}", pixels)

        file.write("static const u16 *beltRightFrames[BELT_ANIM_FRAME_COUNT] = {\\n")
        for frame in range(14):
            file.write(f"    beltRightPixels{frame},\\n")
        file.write("};\\n")
        file.write("#endif\n")

    print("Hub, machine, straight-belt and turning-belt animation frames converted successfully.")


if __name__ == "__main__":
    main()
