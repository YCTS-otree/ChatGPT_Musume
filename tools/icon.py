"""Draw the app's multiresolution Windows icon from vector primitives."""
from pathlib import Path
from PIL import Image, ImageDraw

icon = Image.new("RGBA", (256, 256))
d = ImageDraw.Draw(icon)
d.rounded_rectangle((3, 3, 252, 252), 62, fill="#26376A")
d.rounded_rectangle((12, 12, 243, 243), 54, outline="#6274AA", width=5)
for left in [True, False]:
    def ear(points, color):
        d.polygon([(x if left else 256-x, y) for x, y in points], fill=color)
    ear([(62, 116), (47, 34), (105, 84)], "#DBCFFF")
    ear([(77, 99), (60, 53), (96, 87)], "#B09DE8")
    ear([(70, 137), (20, 99), (86, 101)], "#EFEAFF")
d.rounded_rectangle((46, 76, 210, 211), 64, fill="#FAF7FF")
d.rounded_rectangle((58, 103, 198, 191), 43, fill="#354276")
for x in (94, 162):
    d.rounded_rectangle((x-9, 126, x+9, 161), 9, fill="#8AF9D9")
d.polygon([(128, 24),(137, 48),(160, 57),(137, 66),(128, 90),(119, 66),(96, 57),(119, 48)],fill="#FFE6A0")
icon.save(Path(__file__).resolve().parents[1] / "assets" / "musume.ico",
          sizes=[(s, s) for s in (16, 20, 24, 32, 40, 48, 64, 128, 256)])
