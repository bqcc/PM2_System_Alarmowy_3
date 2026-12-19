#!/usr/bin/env bash
# =============================================================================
# Generowanie dokumentacji PDF z pliku Markdown (opcjonalne - PDF jest w repo).
#
# Wymagania: pandoc oraz Node.js z pakietem "playwright" (przeglądarka Chromium).
#   ./scripts/generuj_pdf.sh
# =============================================================================
set -euo pipefail

cd "$(dirname "$0")/../docs"

ZRODLO="KM3_Dokumentacja_Techniczna.md"
HTML="KM3_Dokumentacja_Techniczna.html"
PDF="KM3_Dokumentacja_Techniczna.pdf"

# Diagramy (SVG) - odtwarzane z plików źródłowych, jeśli dostępne są narzędzia
if command -v dot >/dev/null 2>&1; then
    dot -Tsvg diagramy/maszyna_stanow.dot -o diagramy/maszyna_stanow.svg
fi
(cd diagramy && python3 generuj_przebiegi.py)

pandoc "$ZRODLO" \
    --from gfm+tex_math_dollars \
    --to html5 --standalone \
    --metadata pagetitle="System alarmowy z czujnikiem PIR - dokumentacja techniczna KM3" \
    --css narzedzia/dokumentacja.css \
    --embed-resources \
    --mathml --no-highlight \
    -o "$HTML"

node narzedzia/html_do_pdf.js "$HTML" "$PDF"
rm -f "$HTML"
echo "Zapisano docs/$PDF"
