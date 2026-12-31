#!/usr/bin/env python3
"""Compresses the web page of h5.ino into web_page.h, which saves about 109 KB of firmware.

Run it after changing the page or the version number, and commit web_page.h as well:

    python3 compress_web_page.py           writes web_page.h
    python3 compress_web_page.py --check   only says whether it is up to date
"""
import gzip
from pathlib import Path
import re
import sys

folder = Path(__file__).resolve().parent
source = (folder / "h5.ino").read_text(encoding="utf-8")


def macro(name):
    found = re.search(rf"^#define {name} (\w+)", source, re.M)
    return found.group(1) if found else sys.exit(f"error: no {name} in h5.ino")


# The page is raw strings with the version between them.
end_text = ')rawliteral";\n'
start = source.index("indexhtml[] PROGMEM = ") + len("indexhtml[] PROGMEM = ")
page = source[start:source.index(end_text, start) + len(end_text)]
part = r'R"rawliteral\((.*?)\)rawliteral"|(CONTROLLER_VERSION_TEXT)'
if re.sub(part, "", page, flags=re.S).split() != [";"]:
    sys.exit("error: the web page is not written as expected")
version = f"H{macro('HARDWARE_VERSION')}V{macro('SOFTWARE_VERSION')}"
html = "".join(version if name else text for text, name in re.findall(part, page, re.S)).encode()

# FNV-1a, the same as webPageHash() in h5.ino.
page_hash = 2166136261
for byte in html:
    page_hash = ((page_hash ^ byte) * 16777619) & 0xFFFFFFFF

output = folder / "web_page.h"
hash_line = f"const uint32_t WEB_PAGE_HASH = {page_hash}u;\n"
# Another computer may compress the same page to other bytes, so leave the file alone if it is right.
if output.exists() and hash_line in output.read_text(encoding="utf-8"):
    sys.exit(print("web_page.h is up to date"))
if "--check" in sys.argv[1:]:
    sys.exit("web_page.h is out of date, run compress_web_page.py")

packed = gzip.compress(html, 9, mtime=0)
rows = [",".join(map(str, packed[i:i + 32])) for i in range(0, len(packed), 32)]
text = ("// Made by compress_web_page.py from the web page in h5.ino. Don't edit it.\n#pragma once\n"
        + hash_line + "const uint8_t webPageGz[] PROGMEM = {\n" + ",\n".join(rows) + "};\n")
output.write_bytes(text.encode("utf-8"))
print(f"Web page: {len(html)} bytes, compressed to {len(packed)}")
