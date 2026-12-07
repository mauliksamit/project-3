"""Makes the title, game over, win and pause banners in assets/.

The engine only draws sprites and there's no font in assets/, so the screen text is baked
into images. Run from the repo root after changing the text:

    pip install pillow
    python3 tools/make_banners.py

Each banner is 768 x 192 (kBannerWidth / kBannerHeight in platformer/GameContext.h).
"""

from pathlib import Path

from PIL import Image, ImageDraw, ImageFont

WIDTH, HEIGHT = 768, 192
PANEL = (28, 32, 48, 230)      # dark blue, slightly see-through
TITLE_COLOR = (255, 214, 64)   # star yellow
HINT_COLOR = (235, 238, 245)

BANNERS = {
    "ui_title.png": ("STAR DASH", "Enter to start   ·   Esc to quit"),
    "ui_game_over.png": ("GAME OVER", "Enter to go back to the title"),
    "ui_win.png": ("YOU WIN!", "Enter to go back to the title"),
    "ui_paused.png": ("PAUSED", "Esc or P to resume   ·   Q to quit to title"),
}


def make_banner(title: str, hint: str) -> Image.Image:
    image = Image.new("RGBA", (WIDTH, HEIGHT), (0, 0, 0, 0))
    draw = ImageDraw.Draw(image)
    draw.rounded_rectangle((0, 0, WIDTH - 1, HEIGHT - 1), radius=28, fill=PANEL)

    # load_default(size) is Pillow's built-in scalable font (Pillow 10.1+)
    title_font = ImageFont.load_default(size=88)
    hint_font = ImageFont.load_default(size=30)
    draw.text((WIDTH / 2, 78), title, font=title_font, fill=TITLE_COLOR, anchor="mm")
    draw.text((WIDTH / 2, 150), hint, font=hint_font, fill=HINT_COLOR, anchor="mm")
    return image


def main() -> None:
    assets = Path(__file__).resolve().parent.parent / "assets"
    for file_name, (title, hint) in BANNERS.items():
        make_banner(title, hint).save(assets / file_name)
        print("wrote", assets / file_name)


if __name__ == "__main__":
    main()
