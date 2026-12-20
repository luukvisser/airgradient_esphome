"""Turn the raw pixels from render.yaml into the images used in the docs."""

from pathlib import Path
import sys

from PIL import Image, ImageChops, ImageDraw, ImageFilter
import yaml

raw, packages, images = (Path(arg) for arg in sys.argv[1:4])

BEZEL = (16, 18, 22)
OLED_ON = (235, 245, 255)
SCALE = 4
# The room light that an unlit LED reflects, on the same scale as the LED duty.
REFLECTED = (5.0, 5.6, 7.5)


class Loader(yaml.SafeLoader):
    """Reads ESPHome YAML; its own tags are not needed here."""


Loader.add_multi_constructor("!", lambda loader, tag, node: None)


def options(package: str, select_id: str) -> list[str]:
    """Return the options of a select, as file names."""
    config = yaml.load((packages / package).read_text(), Loader)
    select = next(item for item in config["select"] if item["id"] == select_id)
    names = (
        name.replace("$clock_option", config["substitutions"].get("clock_option", ""))
        for name in select["options"]
    )
    table = str.maketrans({"&": "and", "+": "-", " ": "-", "(": "", ")": "", ".": ""})
    return [name.lower().translate(table) for name in names]


def draw_oled(source: Path, target: Path) -> None:
    """Draw the 128x64 display, enlarged, with a dark edge."""
    pixels = Image.open(source)
    size = (128 * SCALE, 64 * SCALE)
    mask = pixels.point(lambda value: 255 if value else 0).resize(size, 0)
    image = Image.new("RGB", (size[0] + 40, size[1] + 40), BEZEL)
    image.paste(OLED_ON, (20, 20), mask)
    image.quantize(16).save(target, optimize=True)


def on_screen(duty: float) -> int:
    """Return the sRGB value that looks like an LED with this duty (0-255).

    The light of an LED follows its duty, but that of a screen does not follow the
    pixel value, so a half-lit LED needs a value far above 127.
    """
    light = min(duty / 255, 1.0)
    if light <= 0.0031308:
        return round(255 * 12.92 * light)
    return round(255 * (1.055 * light ** (1 / 2.4) - 0.055))


def draw_leds(source: Path, target: Path) -> None:
    """Draw the 11 LEDs as lights in a dark, rounded housing."""
    data = Image.open(source).convert("RGB").tobytes()
    colors = [tuple(data[i : i + 3]) for i in range(0, len(data), 3)]
    width, height = len(colors) * 72 + 36, 102

    def lights(radius: int, blur: float, shade) -> Image.Image:
        """Draw every LED as a soft disc in the color that shade() returns."""
        layer = Image.new("RGB", (width, height))
        for index, color in enumerate(colors):
            x, y = 54 + index * 72, height // 2
            box = (x - radius, y - radius, x + radius, y + radius)
            ImageDraw.Draw(layer).ellipse(box, fill=shade(color))
        return layer.filter(ImageFilter.GaussianBlur(blur))

    image = Image.new("RGB", (width, height), (20, 22, 27))
    for radius, blur, strength in ((33, 16, 0.5), (23, 6, 0.6)):
        glow = lights(
            radius, blur, lambda c: tuple(int(on_screen(v) * strength) for v in c)
        )
        image = ImageChops.screen(image, glow)
    # An LED adds its light to what it reflects, so a dim one never looks darker than
    # an unlit one. The glow and the lighter center are only decoration.
    body = lights(24, 0, lambda c: tuple(map(on_screen, map(sum, zip(c, REFLECTED)))))
    image.paste(body, mask=lights(20, 1, lambda c: (255,) * 3).convert("L"))
    center = lights(6, 5, lambda c: (int(on_screen(max(c)) * 0.55),) * 3)
    image = ImageChops.screen(image, center)

    # Rounded corners, drawn four times as large for a smooth edge.
    corners = Image.new("L", (width * 4, height * 4))
    box = (0, 0, width * 4 - 1, height * 4 - 1)
    ImageDraw.Draw(corners).rounded_rectangle(box, height * 2, fill=255)
    image.putalpha(corners.resize(image.size))
    image.save(target, optimize=True)


# Remove the old images first, so none stays of a page or mode that is gone.
for folder in ("display", "led"):
    (images / folder).mkdir(parents=True, exist_ok=True)
    for old in (images / folder).glob("*.png"):
        old.unlink()
for number, name in enumerate(
    options("display_sh1106_multi_page.yaml", "display_page_select")
):
    draw_oled(raw / f"oled_{number}.pgm", images / "display" / f"{name}.png")
for number, name in enumerate(options("led_combo.yaml", "led_mode")):
    draw_leds(raw / f"led_{number}.ppm", images / "led" / f"{name}.png")
for number, level in enumerate((500, 800, 1000, 1200, 1500)):
    draw_leds(raw / f"led_bar{number}.ppm", images / "led" / f"co2-bar-{level}.png")

# One picture with everything, to see the effect of a change at a glance.
if len(sys.argv) > 4:
    rows = [
        (sorted((images / folder).glob("*.png")), height)
        for folder, height in (("display", 330), ("led", 98))
    ]
    total = sum(-(-len(files) // 3) * height for files, height in rows)
    sheet = Image.new("RGB", (3 * 570, total), "white")
    draw = ImageDraw.Draw(sheet)
    top = 0
    for files, row in rows:
        for number, file in enumerate(files):
            x, y = number % 3 * 570, top + number // 3 * row
            draw.text((x + 4, y + 4), file.stem, fill="black", font_size=18)
            image = Image.open(file).convert("RGBA")
            image.thumbnail((552, 304))
            sheet.paste(image, (x, y + 28), image)
        top += -(-len(files) // 3) * row
    sheet.save(images / "overview.png")
