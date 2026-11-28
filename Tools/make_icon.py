"""Regenerate small/Windows icons from the approved high-resolution brand asset.

Assets/icon.svg is the vector master. Re-render icon-1024.png when changing it;
this script preserves that approved geometry instead of redrawing another logo.
"""
from pathlib import Path
from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
with Image.open(ROOT / "Assets/icon-1024.png") as source:
    image = source.convert("RGBA")
image.resize((256, 256), Image.Resampling.LANCZOS).save(ROOT / "Assets/icon-256.png")
image.save(ROOT / "Source/platform/app.ico", sizes=[(16,16),(20,20),(24,24),(32,32),(48,48),(64,64),(128,128),(256,256)])
