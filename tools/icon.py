"""Pack the supplied transparent PNG into a multiresolution Windows ICO."""
from pathlib import Path
from PIL import Image

assets = Path(__file__).resolve().parents[1] / "assets"
with Image.open(assets / "ChatGPT.png") as icon:
    icon.save(assets / "musume.ico", sizes=[(s, s) for s in (16, 20, 24, 32, 40, 48, 64, 128, 256)])
