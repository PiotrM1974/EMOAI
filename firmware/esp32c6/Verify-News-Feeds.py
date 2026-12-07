"""Check public feeds against the exact firmware parser; no keys or device access.

Generated fixtures stay in ignored build-native. No article bodies are committed.
Uses Python's standard library and an already installed C++ compiler.
"""
import argparse
import email.utils
import html
from pathlib import Path
import re
import subprocess
import urllib.request
import xml.etree.ElementTree as ET

parser = argparse.ArgumentParser()
parser.add_argument("--compiler", required=True)
args = parser.parse_args()
root = Path(__file__).resolve().parent
feeds = [
    ("PL", "https://www.polsatnews.pl/rss/polska.xml"),
    ("WORLD", "https://www.polsatnews.pl/rss/swiat.xml"),
    ("WARSAW", "https://rss.gazeta.pl/pub/rss/warszawa.xml"),
]


def literal(data):
    if isinstance(data, str):
        data = data.encode("utf-8")
    return '"' + ''.join(f'\\x{b:02x}' for b in data) + '"'


checks = ['#include "../main/news_parser.hpp"', 'using namespace iskra;']
for index, (scope, url) in enumerate(feeds):
    request = urllib.request.Request(url, headers={"User-Agent": "ISKRA-feed-check/1.0"})
    with urllib.request.urlopen(request, timeout=20) as response:
        if response.status != 200 or response.url != url:
            raise RuntimeError(f"{scope}: unexpected status/redirect")
        data = response.read(524289)
    if len(data) > 524288:
        raise RuntimeError(f"{scope}: feed exceeds probe limit")
    xml = ET.fromstring(data)
    first = xml.find("channel/item")
    if first is None:
        raise RuntimeError(f"{scope}: missing item")
    title = html.unescape(re.sub(r'<[^>]*>', '', first.findtext("title", ""))).strip()
    link = first.findtext("link", "").strip()
    date = first.findtext("pubDate", "").strip()
    published = int(email.utils.parsedate_to_datetime(date).timestamp())
    end = data.find(b"</item>") + len(b"</item>")
    if end < len(b"</item>") or end > 98304:
        raise RuntimeError(f"{scope}: first item outside device scan bound")
    fixture = data[:end]
    iso = b"iso-8859-2" in data[:160].lower()
    checks.append(f'''constexpr bool sample_{index}() {{
        RssParser p; bool ready=false;
        for(char c:{literal(fixture)}) {{ if(!c)break; if(p.feed(c)){{ready=true;break;}} }}
        char title[1024]{{}},url[512]{{}};
        news_text(p.item.title,title,sizeof title,{str(iso).lower()});
        news_text(p.item.link,url,sizeof url,{str(iso).lower()});
        return ready && *title && news_prefix({literal(title)},title)
            && news_equal(url,{literal(link)}) && news_date(p.item.date)=={published};
    }}
    static_assert(sample_{index}(),"Live {scope} feed incompatible with firmware parser");''')
    print(f"{scope}: HTTP 200; bytes={len(data)}; first_item_bytes={end}; encoding={'ISO-8859-2' if iso else 'UTF-8'}", flush=True)

target = root / "build-native" / "news-live-parser-test.cpp"
target.parent.mkdir(exist_ok=True)
target.write_text('\n'.join(checks), encoding="utf-8")
subprocess.run([args.compiler, "-std=c++17", "-fsyntax-only", str(target)], check=True)
print("PASS: all three live feed fixtures accepted by the firmware parser")
