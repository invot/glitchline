"""Generate the code-native stepped-wave logo and multi-resolution Windows icon."""
from pathlib import Path
from PIL import Image, ImageDraw
ROOT = Path(__file__).resolve().parents[1]
SIZE = 1024
im = Image.new("RGBA", (SIZE, SIZE), (0, 0, 0, 0))
d = ImageDraw.Draw(im)
d.rounded_rectangle((24, 24, 1000, 1000), radius=230, fill="#141d20", outline="#56dfce", width=22)
points = [(.19,.59),(.32,.59),(.32,.29),(.46,.29),(.46,.73),(.61,.73),(.61,.43),(.8,.43)]
xy = [(int(x*SIZE),int(y*SIZE)) for x,y in points]
d.line(xy, fill="#56dfce", width=56, joint="curve")
for x,y in xy:
    d.ellipse((x-27,y-27,x+27,y+27), fill="#56dfce")
(ROOT/"Assets").mkdir(exist_ok=True)
im.save(ROOT/"Assets/icon-1024.png")
im.resize((256,256),Image.Resampling.LANCZOS).save(ROOT/"Assets/icon-256.png")
im.save(ROOT/"Source/platform/app.ico", sizes=[(16,16),(20,20),(24,24),(32,32),(48,48),(64,64),(128,128),(256,256)])
