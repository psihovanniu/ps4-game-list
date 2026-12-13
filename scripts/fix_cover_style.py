
from pathlib import Path
import re

path = Path("scripts/style_covers.py")

code = path.read_text(encoding="utf-8")

pattern = (
    r"def has_ps4_header\(image\):"
    r"[\s\S]*?"
    r"(?=def is_old_fallback)"
)

code, count = re.subn(
    pattern,
    "from cover_header import has_ps4_header\n\n\n",
    code
)

if count != 1:
    raise RuntimeError(
        "Cannot replace header detector"
    )

compile(code, str(path), "exec")

path.write_text(code, encoding="utf-8")

print("OK: Improved PS4 header detection")
