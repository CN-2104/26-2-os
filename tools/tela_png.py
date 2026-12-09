#!/usr/bin/env python3
"""Renderiza uma tela do pyte em HTML fiel aos atributos e, com Chrome, em PNG."""

from __future__ import annotations

import html
import os
import re
import shutil
import subprocess
import sys
from pathlib import Path
from typing import Any

DEFAULT_FG = "#e6edf3"
DEFAULT_BG = "#161b22"
CELL_WIDTH = 9
CELL_HEIGHT = 18

ANSI_COLORS: dict[str, str] = {
    "black": "#21262d",
    "red": "#f87171",
    "green": "#4ade80",
    "brown": "#facc15",
    "yellow": "#facc15",
    "blue": "#60a5fa",
    "magenta": "#c084fc",
    "cyan": "#22d3ee",
    "white": "#e6edf3",
    "brightblack": "#6e7681",
    "brightred": "#fca5a5",
    "brightgreen": "#86efac",
    "brightbrown": "#fde047",
    "brightyellow": "#fde047",
    "brightblue": "#93c5fd",
    "brightmagenta": "#d8b4fe",
    "brightcyan": "#67e8f9",
    "brightwhite": "#ffffff",
}

CHROME_CANDIDATES = (
    "/Applications/Google Chrome.app/Contents/MacOS/Google Chrome",
    "/Applications/Chromium.app/Contents/MacOS/Chromium",
)

CHROME_NAMES = (
    "google-chrome",
    "google-chrome-stable",
    "chromium",
    "chromium-browser",
)


def resolve_color(value: str | None, default: str) -> str:
    if not value or value == "default":
        return default
    if value in ANSI_COLORS:
        return ANSI_COLORS[value]
    if len(value) == 6 and all(c in "0123456789abcdefABCDEF" for c in value):
        return f"#{value}"
    return default


def cell_style(cell: Any) -> str:
    fg = resolve_color(getattr(cell, "fg", "default"), DEFAULT_FG)
    bg = resolve_color(getattr(cell, "bg", "default"), DEFAULT_BG)
    reverse = bool(getattr(cell, "reverse", False))
    bold = bool(getattr(cell, "bold", False))
    dim = bool(getattr(cell, "dim", False))
    italics = bool(getattr(cell, "italics", False))
    underscore = bool(getattr(cell, "underscore", False))
    strikethrough = bool(getattr(cell, "strikethrough", False))

    if reverse:
        fg, bg = bg, fg

    # O glifo da fonte pode deixar frestas entre células. Pinte cada metade
    # como um retângulo da grade com as cores xterm já decodificadas pelo pyte.
    if cell.data == "▀":
        return f"background:linear-gradient({fg} 50%,{bg} 50%)"
    if cell.data == "▄":
        return f"background:linear-gradient({bg} 50%,{fg} 50%)"
    if cell.data == "█":
        return f"background:{fg}"

    parts: list[str] = []
    if fg != DEFAULT_FG:
        parts.append(f"color:{fg}")
    if bg != DEFAULT_BG:
        parts.append(f"background:{bg}")
    if bold:
        parts.append("font-weight:700")
    if dim:
        parts.append("opacity:0.55")
    if italics:
        parts.append("font-style:italic")

    decorations: list[str] = []
    if underscore:
        decorations.append("underline")
    if strikethrough:
        decorations.append("line-through")
    if decorations:
        parts.append(f"text-decoration:{' '.join(decorations)}")

    return ";".join(parts)


def screen_to_html(screen: Any, title: str = "Barbearia do Sono") -> str:
    rows = getattr(screen, "lines", 24)
    cols = getattr(screen, "columns", 80)
    rendered_lines: list[str] = []

    for y in range(rows):
        line_buf = screen.buffer[y]
        chunks: list[str] = []

        for x in range(cols):
            cell = line_buf[x]
            ch = " " if cell.data in ("▀", "▄", "█") else cell.data
            style = cell_style(cell)
            attr = f' style="{style}"' if style else ""
            chunks.append(f'<span{attr}>{html.escape(ch)}</span>')
        rendered_lines.append('<div class="linha">' + "".join(chunks) + "</div>")

    body = "".join(rendered_lines)
    safe_title = html.escape(title)
    return f"""<!DOCTYPE html>
<html lang="pt-BR">
<head>
<meta charset="utf-8">
<title>{safe_title}</title>
<style>
* {{ box-sizing: border-box; }}
html, body {{
  margin: 0;
  padding: 0;
  width: 100%;
  height: 100%;
  background: {DEFAULT_BG};
  color: {DEFAULT_FG};
  overflow: hidden;
}}
body {{
  display: flex;
  align-items: center;
  justify-content: center;
}}
.terminal {{
  margin: 0;
  padding: 16px 20px;
  font-family: "SF Mono", "DejaVu Sans Mono", "Liberation Mono", "Menlo", "Consolas", monospace;
  font-size: 14px;
  line-height: {CELL_HEIGHT}px;
  letter-spacing: 0;
  font-variant-ligatures: none;
  color: {DEFAULT_FG};
  background: {DEFAULT_BG};
}}
.linha {{ display: flex; height: {CELL_HEIGHT}px; }}
.linha span {{ flex: 0 0 {CELL_WIDTH}px; text-align: center; white-space: pre; }}
</style>
</head>
<body><div class="terminal" data-cols="{cols}" data-rows="{rows}">{body}</div></body>
</html>
"""


def find_chrome() -> str | None:
    override = os.environ.get("CHROME")
    if override and os.path.isfile(override) and os.access(override, os.X_OK):
        return override
    for path in CHROME_CANDIDATES:
        if os.path.isfile(path) and os.access(path, os.X_OK):
            return path
    for name in CHROME_NAMES:
        found = shutil.which(name)
        if found:
            return found
    return None


def render_html_to_png(
    html_path: Path,
    png_path: Path,
    chrome_path: str | None = None,
    cols: int | None = None,
    rows: int | None = None,
) -> Path | None:
    chrome = chrome_path or find_chrome()
    if not chrome:
        return None

    if cols is None or rows is None:
        grade = re.search(r'data-cols="(\d+)" data-rows="(\d+)"', html_path.read_text(encoding="utf-8"))
        cols, rows = (int(grade[1]), int(grade[2])) if grade else (80, 24)
    width = max(320, cols * CELL_WIDTH + 44)
    height = max(200, rows * CELL_HEIGHT + 36)

    cmd = [
        chrome,
        "--headless=new",
        "--disable-gpu",
        "--hide-scrollbars",
        "--force-device-scale-factor=2",
        f"--window-size={width},{height}",
        f"--screenshot={png_path.resolve()}",
    ]
    if sys.platform.startswith("linux"):
        cmd.append("--no-sandbox")
    cmd.append(html_path.resolve().as_uri())

    res = subprocess.run(
        cmd,
        stdout=subprocess.DEVNULL,
        stderr=subprocess.PIPE,
        text=True,
        timeout=30,
        check=False,
    )
    if res.returncode != 0 or not png_path.is_file():
        err = res.stderr.strip().splitlines()
        detail = err[-1] if err else f"código {res.returncode}"
        print(f"[tela_png] aviso: falha ao gerar PNG ({detail})", file=sys.stderr)
        return None
    return png_path


def save_screen_png(
    screen: Any,
    out_base: Path | str,
    title: str = "Barbearia do Sono",
) -> tuple[Path, Path | None]:
    base = Path(out_base)
    base.parent.mkdir(parents=True, exist_ok=True)
    html_path = base.with_suffix(".html")
    png_path = base.with_suffix(".png")

    html_path.write_text(screen_to_html(screen, title=title), encoding="utf-8")
    rendered = render_html_to_png(
        html_path,
        png_path,
        cols=getattr(screen, "columns", 80),
        rows=getattr(screen, "lines", 24),
    )
    return html_path, rendered


def main(argv: list[str]) -> int:
    if len(argv) not in (2, 3):
        print(f"uso: {argv[0]} ARQUIVO.html [SAIDA.png]", file=sys.stderr)
        return 2
    html_path = Path(argv[1])
    png_path = Path(argv[2]) if len(argv) == 3 else html_path.with_suffix(".png")
    if not html_path.is_file():
        print(f"erro: arquivo não encontrado: {html_path}", file=sys.stderr)
        return 1
    chrome = find_chrome()
    if not chrome:
        print("erro: Chrome/Chromium não encontrado.", file=sys.stderr)
        return 1
    out = render_html_to_png(html_path, png_path, chrome_path=chrome)
    if not out:
        return 1
    print(out)
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv))
