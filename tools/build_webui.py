#!/usr/bin/env python3
"""
PowerMaxEsp8266 Web UI Builder (PROGMEM gzip + modular i18n)
Author: EA4GKQ (ÁNGEL)
Co-author: GROK
Rebuild & adaptation date: 2026-12-20
"""
import argparse
import gzip
import json
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
SRC = ROOT / "web" / "index.html"
I18N_DIR = ROOT / "web" / "i18n"
OUT = ROOT / "include" / "web_ui.h"
PLACEHOLDER = "/*__I18N_BUNDLE__*/{}"


def load_all_i18n() -> dict[str, dict[str, str]]:
    files = sorted(I18N_DIR.glob("*.json"))
    if not files:
        sys.exit(f"ERROR: No translation JSON files found in {I18N_DIR}")

    dicts: dict[str, dict[str, str]] = {}
    for f in files:
        code = f.stem
        try:
            data = json.loads(f.read_text(encoding="utf-8"))
        except Exception as exc:
            sys.exit(f"ERROR: Invalid JSON in {f}: {exc}")
        if not isinstance(data, dict) or not all(isinstance(k, str) and isinstance(v, str) for k, v in data.items()):
            sys.exit(f"ERROR: {f} must be a flat object of string key/value pairs")
        dicts[code] = data

    # Verify every translation file has the exact same set of keys
    ref_lang = "en" if "en" in dicts else next(iter(dicts))
    ref_keys = set(dicts[ref_lang].keys())
    errors = []
    for code, data in dicts.items():
        keys = set(data.keys())
        missing = sorted(ref_keys - keys)
        extra = sorted(keys - ref_keys)
        if missing:
            errors.append(f"  {code}.json missing keys: {', '.join(missing)}")
        if extra:
            errors.append(f"  {code}.json unexpected extra keys: {', '.join(extra)}")
    if errors:
        sys.exit("ERROR: i18n key mismatch detected across web/i18n/*.json:\n" + "\n".join(errors))

    # Stable ordering: es, en first if present, then alphabetical
    preferred = [c for c in ("es", "en") if c in dicts]
    rest = sorted(c for c in dicts if c not in preferred)
    return {c: dicts[c] for c in preferred + rest}


def select_languages(all_dicts: dict[str, dict[str, str]], lang_arg: str) -> dict[str, dict[str, str]]:
    if lang_arg.strip().lower() == "all":
        return all_dicts
    requested = [x.strip() for x in lang_arg.split(",") if x.strip()]
    if not requested:
        sys.exit("ERROR: --lang cannot be empty")
    lower_map = {k.lower(): k for k in all_dicts}
    selected: dict[str, dict[str, str]] = {}
    for req in requested:
        canon = lower_map.get(req.lower())
        if not canon:
            sys.exit(f"ERROR: Unknown language '{req}'. Available: {', '.join(all_dicts.keys())}")
        selected[canon] = all_dicts[canon]
    return selected


def minify_html(html: str) -> str:
    # Remove HTML comments (not inside script)
    html = re.sub(r"<!--(?!\[if).*?-->", "", html, flags=re.S)
    # Collapse leading/trailing whitespace per line while preserving JS newlines safely
    lines = [line.strip() for line in html.splitlines() if line.strip()]
    return "\n".join(lines)


def main():
    parser = argparse.ArgumentParser(description="Build gzipped PROGMEM web_ui.h with modular i18n bundle")
    parser.add_argument("--lang", default="all", help="Languages to embed: 'all' (default) or comma-separated codes (e.g. 'es', 'en,es', 'pt-BR')")
    args = parser.parse_args()

    all_dicts = load_all_i18n()
    bundled = select_languages(all_dicts, args.lang)

    raw = SRC.read_text(encoding="utf-8")
    if PLACEHOLDER not in raw:
        sys.exit(f"ERROR: Placeholder {PLACEHOLDER!r} not found in {SRC}")

    bundle_json = json.dumps(bundled, ensure_ascii=False, separators=(",", ":"))
    injected = raw.replace(PLACEHOLDER, bundle_json, 1)
    minified = minify_html(injected).encode("utf-8")
    gz = gzip.compress(minified, compresslevel=9, mtime=0)

    hex_lines = []
    for i in range(0, len(gz), 16):
        chunk = ", ".join(f"0x{b:02x}" for b in gz[i:i + 16])
        hex_lines.append(f"  {chunk}")

    lang_list = ",".join(bundled.keys())
    header = (
        "/*\n"
        " * PowerMaxEsp8266 (PlatformIO v2.1.0-pio) - Auto-generated Web UI\n"
        " * Author: EA4GKQ (ÁNGEL)\n"
        " * Co-author: GROK\n"
        " * Rebuild & adaptation date: 2026-12-20\n"
        " */\n"
        "#pragma once\n"
        "#include <Arduino.h>\n"
        "#include <pgmspace.h>\n\n"
        f"// Auto-generated from web/index.html + web/i18n ({lang_list}) "
        f"(raw={len(injected)}B, min={len(minified)}B, gz={len(gz)}B)\n"
        f"const size_t WEB_UI_HTML_GZ_LEN = {len(gz)};\n"
        "const uint8_t WEB_UI_HTML_GZ[] PROGMEM = {\n"
        + ",\n".join(hex_lines)
        + "\n};\n"
    )
    OUT.write_text(header, encoding="utf-8")
    print(f"Generated {OUT} [langs={lang_list}] (raw={len(injected)} B -> min={len(minified)} B -> gzip={len(gz)} B)")


if __name__ == "__main__":
    main()
