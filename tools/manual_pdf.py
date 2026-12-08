"""Gera docs/MANUAL.pdf a partir de MANUAL.md (A4, estilo simples).

Uso, na raiz do repositório:
    uv run --with markdown --with weasyprint python3 -I tools/manual_pdf.py

Sem uv: `pip install markdown weasyprint` e `python3 tools/manual_pdf.py`.
"""

from pathlib import Path

import markdown
from markdown.extensions.toc import TocExtension, slugify_unicode
from weasyprint import HTML

RAIZ = Path(__file__).resolve().parent.parent
ORIGEM = RAIZ / "MANUAL.md"
DESTINO = RAIZ / "docs" / "MANUAL.pdf"

CSS = """
@page { size: A4; margin: 18mm 16mm 18mm 16mm;
        @bottom-center { content: counter(page); font-size: 8pt; color: #888; } }
html { font-family: "Helvetica Neue", Helvetica, Arial, "Liberation Sans", sans-serif;
       font-size: 9.5pt; line-height: 1.5; color: #1f2328; }
h1 { font-size: 22pt; margin: 0 0 8pt; }
h2 { font-size: 14pt; border-bottom: 1px solid #d0d7de; padding-bottom: 3pt;
     margin-top: 20pt; break-after: avoid; }
h3 { font-size: 11.5pt; margin-top: 14pt; break-after: avoid; }
h4 { font-size: 10pt; margin-top: 12pt; break-after: avoid; }
hr { border: 0; border-top: 1px solid #d0d7de; margin: 14pt 0; }
a { color: #0969da; }
code { font-family: Menlo, "DejaVu Sans Mono", monospace; font-size: 8.3pt;
       background: #f2f4f6; padding: 0.5pt 2.5pt; border-radius: 3pt; }
pre { background: #f6f8fa; padding: 7pt 9pt; border-radius: 4pt; line-height: 1.35;
      white-space: pre-wrap; break-inside: avoid; }
pre code { background: none; padding: 0; }
table { border-collapse: collapse; width: 100%; margin: 6pt 0 10pt; font-size: 8.5pt;
        break-inside: auto; }
tr { break-inside: avoid; }
th, td { border: 1px solid #d0d7de; padding: 3pt 5pt; vertical-align: top; text-align: left; }
th { background: #f6f8fa; }
img { max-width: 100%; display: block; margin: 6pt auto; break-inside: avoid; }
img[src$=".svg"] { width: 100%; }
"""


def main() -> None:
    texto = ORIGEM.read_text(encoding="utf-8")
    corpo = markdown.markdown(
        texto,
        extensions=["tables", "fenced_code", "sane_lists",
                    TocExtension(slugify=slugify_unicode, toc_depth="2-3")],
    )
    html = (
        '<!DOCTYPE html><html lang="pt-BR"><head><meta charset="utf-8">'
        f"<title>Barbearia do Sono: manual</title><style>{CSS}</style></head>"
        f"<body>{corpo}</body></html>"
    )
    HTML(string=html, base_url=str(RAIZ)).write_pdf(DESTINO)
    print(f"gerado: {DESTINO.relative_to(RAIZ)}")


if __name__ == "__main__":
    main()
