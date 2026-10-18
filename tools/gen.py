#!/usr/bin/env python3
"""Генератор TREMOLOOP: design/ → код.

Источник правды — design/tokens.json и пиксельные карты design/pixel/*.json.
Из них собираются:
  app/Source/Generated/Tokens.h           цвета обеих тем и размеры для JUCE
  app/Source/Generated/Sprites.h          знак, вордмарк, иконки, кадры Джанго, спрайты мини-игры
  design/brandbook/components/bundle.js   веб-компоненты брендбука с теми же картами
  app/Resources/AppIcon.icns              иконка приложения: все размеры macOS, пиксели без сглаживания
  design/assets/Logos/tremoloop-app-icon-1024.png   та же иконка картинкой

Запуск:   python3 tools/gen.py           — перегенерировать
          python3 tools/gen.py --check   — только проверить, что всё актуально (для CI)
"""
import json
import re
import struct
import sys
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DESIGN = ROOT / "design"
GENERATED = ROOT / "app" / "Source" / "Generated"
HEADER = "// Сгенерировано tools/gen.py из design/. Не править руками — правь design/ и перезапусти генератор.\n"


def load(path):
    with open(path, encoding="utf-8") as f:
        return json.load(f)


# ---------- токены ----------

def camel(name):
    parts = re.split(r"[-.]", name)
    return parts[0] + "".join(p[:1].upper() + p[1:] for p in parts[1:])


def resolve_colors(tokens):
    themes = [t["id"] for t in tokens["color"]["themes"]]
    first = themes[0]
    raw = {t["name"]: t["value"] for t in tokens["color"]["tokens"]}

    def value(name, theme, depth=0):
        if depth > 16:
            raise ValueError(f"цикл алиасов у {name}")
        v = raw[name]
        if isinstance(v, dict):
            v = v.get(theme, v.get(first))
        if v.startswith("{") and v.endswith("}"):
            return value(v[1:-1], theme, depth + 1)
        return v

    out = {}
    for theme in themes:
        out[theme] = {name: value(name, theme) for name in raw}
    return themes, list(raw), out


def hex_to_juce(h):
    h = h.lstrip("#")
    if len(h) == 3:
        h = "".join(c * 2 for c in h)
    if len(h) == 6:
        h = "ff" + h
    elif len(h) == 8:
        h = h[6:] + h[:6]
    return f"juce::Colour (0x{h.lower()}u)"


def px(v):
    return int(round(float(str(v).replace("px", "") or 0)))


def gen_tokens_h(tokens):
    themes, names, colors = resolve_colors(tokens)
    lines = [HEADER, "#pragma once\n", "#include <juce_graphics/juce_graphics.h>\n", "namespace tl::tokens\n{"]
    lines.append("    /** Палитра одной темы. Имена — токены из design/tokens.json в camelCase. */")
    lines.append("    struct Palette\n    {")
    for n in names:
        lines.append(f"        juce::Colour {camel(n)};")
    lines.append("    };\n")
    for theme in themes:
        title = next(t["name"] for t in tokens["color"]["themes"] if t["id"] == theme)
        lines.append(f"    /** Тема «{title}». */")
        lines.append(f"    inline const Palette {camel(theme)} {{")
        body = [f"        {hex_to_juce(colors[theme][n])}" for n in names]
        lines.append(",\n".join(body))
        lines.append("    };\n")
    for fam in ("spacing", "radius", "grid", "notch"):
        if fam not in tokens:
            continue
        for t in tokens[fam]["tokens"]:
            lines.append(f"    constexpr int {camel(t['name'])} = {px(t['value'])};")
    lines.append("")
    for g in tokens["type"]["groups"]:
        for s in g["styles"]:
            lines.append(f"    constexpr float {camel('type-' + s['name'])}Size = {px(s['fontSize'])}.0f;")
    lines.append("}\n")
    return "\n".join(lines)


# ---------- пиксельные карты ----------

def cstr_rows(rows, indent="        "):
    return ",\n".join(f'{indent}"{r}"' for r in rows)


def gen_sprites_h(logo, icons, django, game):
    out = [HEADER, "#pragma once\n", "namespace tl::sprites\n{"]
    out.append("    /** Пиксельная карта: строки одинаковой длины, '.' — прозрачный пиксель. */")
    out.append("    struct Bitmap\n    {\n        int w, h;\n        const char* const* rows;\n    };\n")

    def bitmap(name, rows):
        w = len(rows[0])
        assert all(len(r) == w for r in rows), name
        out.append(f"    inline constexpr const char* {name}Rows[] = {{\n{cstr_rows(rows)}\n    }};")
        out.append(f"    inline constexpr Bitmap {name} {{ {w}, {len(rows)}, {name}Rows }};\n")

    bitmap("mark", logo["mark"])
    bitmap("wordmark", logo["wordmark"])
    icon_names = list(icons["icons"])
    for n in icon_names:
        bitmap("icon" + n[:1].upper() + n[1:], icons["icons"][n])
    out.append("    // Джанго: 16×24, лицом вправо, ноги на строке %d." % django["feet_row"])
    out.append("    // Буквы: " + ", ".join(f"{k} — {v}" for k, v in django["_legend"].items()))
    pose_names = list(django["poses"])
    for n in pose_names:
        bitmap("django" + n[:1].upper() + n[1:], django["poses"][n])
    out.append(f"    constexpr int djangoFeetRow = {django['feet_row']};\n")
    out.append("    // Мини-игра «Бегом на джем»: препятствия, пластинки, нота, лампа. Буквы — как у Джанго.")
    for n, rows in game["sprites"].items():
        bitmap("game" + n[:1].upper() + n[1:], rows)
    out.append("}\n")
    return "\n".join(out)


def runs_path(rows, fill="#"):
    d = []
    for y, row in enumerate(rows):
        x = 0
        while x < len(row):
            if row[x] == fill:
                x0 = x
                while x < len(row) and row[x] == fill:
                    x += 1
                w = x - x0
                d.append(f"M{x0} {y}h{w}v1h-{w}z")
            else:
                x += 1
    return "".join(d)


def gen_bundle_js(logo, icons, django):
    src = (DESIGN / "brandbook" / "src" / "bundle.src.js").read_text(encoding="utf-8")
    art = {
        "mark": runs_path(logo["mark"]),
        "wordmark": runs_path(logo["wordmark"]),
        "wordmarkW": len(logo["wordmark"][0]),
        "icons": {k: runs_path(v) for k, v in icons["icons"].items()},
    }
    out = src.replace("/*__ART__*/null", json.dumps(art, ensure_ascii=False))
    out = out.replace("/*__DJ__*/null", json.dumps(django["poses"], ensure_ascii=False))
    assert "</script" not in out.lower() and "<!--" not in out
    return out


# ---------- иконка приложения ----------
#
# По брендбуку: плитка `panel` 24×24 со ступенчатыми углами, уступ `well-ledge` снизу, знак латунью —
# цвета клубной темы. Каждый размер рисуется заново в целом масштабе, поэтому пиксели чёткие и на 32 px.
# Плитка занимает ~80 % стороны, как у иконок macOS. На 16 px плитка не помещается — там знак на `panel`.

ICNS_ENTRIES = [  # тип записи .icns → сторона картинки в пикселях
    ("icp4", 16), ("ic11", 32), ("icp5", 32), ("ic12", 64), ("icp6", 64), ("ic07", 128),
    ("ic13", 256), ("ic08", 256), ("ic14", 512), ("ic09", 512), ("ic10", 1024),
]


def icon_art(logo, colors):
    """Карта 24×24 буквами: P — panel, L — well-ledge, B — brass, '.' — прозрачно."""
    grid = [["."] * 24 for _ in range(24)]

    def span(y, x0, x1, ch):
        for x in range(x0, x1 + 1):
            grid[y][x] = ch

    span(0, 2, 21, "P")
    span(1, 1, 22, "P")
    for y in range(2, 21):
        span(y, 0, 23, "P")
    span(21, 0, 23, "L")
    span(22, 1, 22, "L")
    span(23, 2, 21, "L")
    for y, row in enumerate(logo["mark"]):
        for x, ch in enumerate(row):
            if ch == "#":
                grid[2 + y][4 + x] = "B"
    return ["".join(r) for r in grid]


def icon_small_art(logo):
    """16 px: знак во всю сторону на плитке `panel` с выщербленными углами."""
    mark = logo["mark"]
    n = len(mark)
    rows = []
    for y, row in enumerate(mark):
        line = ""
        for x, ch in enumerate(row):
            corner = (x in (0, n - 1)) and (y in (0, n - 1))
            line += "B" if ch == "#" else ("." if corner else "P")
        rows.append(line)
    return rows


def icon_pixels(size, logo, colors):
    """Индексы палитры для иконки стороной size: 0 — прозрачно, 1 — panel, 2 — well-ledge, 3 — brass."""
    index = {".": 0, "P": 1, "L": 2, "B": 3}
    if size < 24:
        art, scale = icon_small_art(logo), size // 16
    else:
        art = icon_art(logo, colors)
        scale = max(1, int(size * 0.8) // len(art))
    side = len(art) * scale
    off = (size - side) // 2
    rows = [[0] * size for _ in range(size)]
    for y, line in enumerate(art):
        for x, ch in enumerate(line):
            v = index[ch]
            if v:
                for yy in range(off + y * scale, off + (y + 1) * scale):
                    rows[yy][off + x * scale:off + (x + 1) * scale] = [v] * scale
    return rows


def icon_palette(colors):
    club = colors["club"]

    def rgba(h):
        h = h.lstrip("#")
        return (int(h[0:2], 16), int(h[2:4], 16), int(h[4:6], 16), 255)

    return [(0, 0, 0, 0), rgba(club["panel"]), rgba(club["well-ledge"]), rgba(club["brass"])]


def png(size, palette, rows):
    """Палитровый PNG без лишних чанков: IHDR, PLTE, tRNS, IDAT, IEND."""
    def chunk(kind, data):
        return struct.pack(">I", len(data)) + kind + data + struct.pack(">I", zlib.crc32(kind + data) & 0xFFFFFFFF)

    raw = b"".join(b"\x00" + bytes(r) for r in rows)
    return (b"\x89PNG\r\n\x1a\n"
            + chunk(b"IHDR", struct.pack(">IIBBBBB", size, size, 8, 3, 0, 0, 0))
            + chunk(b"PLTE", b"".join(bytes(c[:3]) for c in palette))
            + chunk(b"tRNS", bytes(c[3] for c in palette))
            + chunk(b"IDAT", zlib.compress(raw, 9))
            + chunk(b"IEND", b""))


def icns(entries):
    body = b"".join(kind.encode("ascii") + struct.pack(">I", len(data) + 8) + data for kind, data in entries)
    return b"icns" + struct.pack(">I", len(body) + 8) + body


def png_content(data):
    """Что нарисовано в PNG, без учёта сжатия: другая версия zlib сожмёт иначе, а пиксели те же."""
    assert data[:8] == b"\x89PNG\r\n\x1a\n"
    pos, chunks, idat = 8, [], b""
    while pos < len(data):
        n = struct.unpack(">I", data[pos:pos + 4])[0]
        kind, body = data[pos + 4:pos + 8], data[pos + 8:pos + 8 + n]
        if kind == b"IDAT":
            idat += body
        else:
            chunks.append((kind, body))
        pos += 12 + n
    return chunks, zlib.decompress(idat)


def icns_content(data):
    assert data[:4] == b"icns"
    pos, out = 8, []
    while pos < len(data):
        kind = data[pos:pos + 4]
        n = struct.unpack(">I", data[pos + 4:pos + 8])[0]
        out.append((kind, png_content(data[pos + 8:pos + n])))
        pos += n
    return out


def same_binary(path, old, new):
    if old is None:
        return False
    try:
        if path.suffix == ".icns":
            return icns_content(old) == icns_content(new)
        if path.suffix == ".png":
            return png_content(old) == png_content(new)
    except Exception:
        return False
    return old == new


def gen_app_icon(logo, tokens):
    _, _, colors = resolve_colors(tokens)
    palette = icon_palette(colors)
    cache = {}
    for _, size in ICNS_ENTRIES:
        if size not in cache:
            cache[size] = png(size, palette, icon_pixels(size, logo, colors))
    return icns([(kind, cache[size]) for kind, size in ICNS_ENTRIES]), cache[1024]


# ---------- запуск ----------

def main():
    check = "--check" in sys.argv
    tokens = load(DESIGN / "tokens.json")
    logo = load(DESIGN / "pixel" / "logo.json")
    icons = load(DESIGN / "pixel" / "icons.json")
    django = load(DESIGN / "pixel" / "django.json")
    game = load(DESIGN / "pixel" / "game.json")
    app_icon, app_icon_png = gen_app_icon(logo, tokens)
    targets = {
        GENERATED / "Tokens.h": gen_tokens_h(tokens),
        GENERATED / "Sprites.h": gen_sprites_h(logo, icons, django, game),
        DESIGN / "brandbook" / "components" / "bundle.js": gen_bundle_js(logo, icons, django),
        ROOT / "app" / "Resources" / "AppIcon.icns": app_icon,
        DESIGN / "assets" / "Logos" / "tremoloop-app-icon-1024.png": app_icon_png,
    }
    stale = []
    for path, content in targets.items():
        if isinstance(content, bytes):
            old = path.read_bytes() if path.exists() else None
            fresh = same_binary(path, old, content)
        else:
            old = path.read_text(encoding="utf-8") if path.exists() else None
            fresh = old == content
        if not fresh:
            stale.append(path.relative_to(ROOT))
            if not check:
                path.parent.mkdir(parents=True, exist_ok=True)
                if isinstance(content, bytes):
                    path.write_bytes(content)
                else:
                    path.write_text(content, encoding="utf-8")
    if check and stale:
        print("Устарели, запусти python3 tools/gen.py:\n  " + "\n  ".join(map(str, stale)))
        sys.exit(1)
    print("Обновлено: " + ", ".join(map(str, stale)) if stale else "Всё актуально.")


if __name__ == "__main__":
    main()
