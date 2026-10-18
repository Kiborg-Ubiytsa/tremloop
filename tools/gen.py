#!/usr/bin/env python3
"""Генератор TREMOLOOP: design/ → код.

Источник правды — design/tokens.json и пиксельные карты design/pixel/*.json.
Из них собираются:
  app/Source/Generated/Tokens.h           цвета обеих тем и размеры для JUCE
  app/Source/Generated/Sprites.h          знак, вордмарк, иконки, кадры Джанго, спрайты мини-игры
  design/brandbook/components/bundle.js   веб-компоненты брендбука с теми же картами

Запуск:   python3 tools/gen.py           — перегенерировать
          python3 tools/gen.py --check   — только проверить, что всё актуально (для CI)
"""
import json
import re
import sys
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


# ---------- запуск ----------

def main():
    check = "--check" in sys.argv
    tokens = load(DESIGN / "tokens.json")
    logo = load(DESIGN / "pixel" / "logo.json")
    icons = load(DESIGN / "pixel" / "icons.json")
    django = load(DESIGN / "pixel" / "django.json")
    game = load(DESIGN / "pixel" / "game.json")
    targets = {
        GENERATED / "Tokens.h": gen_tokens_h(tokens),
        GENERATED / "Sprites.h": gen_sprites_h(logo, icons, django, game),
        DESIGN / "brandbook" / "components" / "bundle.js": gen_bundle_js(logo, icons, django),
    }
    stale = []
    for path, text in targets.items():
        old = path.read_text(encoding="utf-8") if path.exists() else None
        if old != text:
            stale.append(path.relative_to(ROOT))
            if not check:
                path.parent.mkdir(parents=True, exist_ok=True)
                path.write_text(text, encoding="utf-8")
    if check and stale:
        print("Устарели, запусти python3 tools/gen.py:\n  " + "\n  ".join(map(str, stale)))
        sys.exit(1)
    print("Обновлено: " + ", ".join(map(str, stale)) if stale else "Всё актуально.")


if __name__ == "__main__":
    main()
