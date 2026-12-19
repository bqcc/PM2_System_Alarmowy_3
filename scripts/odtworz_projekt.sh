#!/usr/bin/env bash
# =============================================================================
# Odtworzenie projektu "System alarmowy" od zera (Linux / macOS / WSL / Git Bash)
#
#   1. instaluje rdzeń Arduino AVR i bibliotekę LiquidCrystal (wersje przypięte),
#   2. kompiluje firmware KM2 i KM3 do plików .hex używanych przez SimulIDE,
#   3. uruchamia testy automatyczne (jeśli dostępne są g++ i make),
#   4. wypisuje sumy SHA-256 wsadów do porównania z dokumentacją.
#
# Użycie:   ./scripts/odtworz_projekt.sh
#           ARDUINO_CLI=/sciezka/do/arduino-cli ./scripts/odtworz_projekt.sh
# =============================================================================
set -euo pipefail

cd "$(dirname "$0")/.."

ACLI="${ARDUINO_CLI:-arduino-cli}"
RDZEN="arduino:avr@1.8.8"
BIBLIOTEKA="LiquidCrystal@1.0.7"
FQBN="arduino:avr:uno"

if ! command -v "$ACLI" >/dev/null 2>&1; then
    echo "BLAD: nie znaleziono arduino-cli."
    echo "  Linux/macOS: curl -fsSL https://raw.githubusercontent.com/arduino/arduino-cli/master/install.sh | sh"
    echo "  macOS (Homebrew): brew install arduino-cli"
    echo "  Arduino IDE 2.x zawiera arduino-cli - wskaz go zmienna ARDUINO_CLI."
    exit 1
fi

echo "==> [1/4] Instalacja rdzenia $RDZEN i biblioteki $BIBLIOTEKA"
"$ACLI" core update-index
"$ACLI" core install "$RDZEN"
"$ACLI" lib install "$BIBLIOTEKA"

echo "==> [2/4] Kompilacja firmware"
"$ACLI" compile --fqbn "$FQBN" src/system_alarmowy --output-dir simulation/build
cp simulation/build/system_alarmowy.ino.hex simulation/firmware.hex

"$ACLI" compile --fqbn "$FQBN" --warnings all src/system_alarmowy_km3 --output-dir simulation/build_km3
cp simulation/build_km3/system_alarmowy_km3.ino.hex simulation/firmware_km3.hex

echo "==> [3/4] Testy automatyczne"
if command -v make >/dev/null 2>&1 && command -v g++ >/dev/null 2>&1; then
    make -C tests
else
    echo "Pominieto: brak g++ lub make (testy mozna uruchomic pozniej: make -C tests)."
fi

echo "==> [4/4] Sumy kontrolne SHA-256 wsadow"
if command -v sha256sum >/dev/null 2>&1; then
    sha256sum simulation/firmware.hex simulation/firmware_km3.hex
else
    shasum -a 256 simulation/firmware.hex simulation/firmware_km3.hex
fi

echo
echo "Gotowe. Otworz w SimulIDE: simulation/system_alarmowy_km3.sim1 i wlacz zasilanie (F5)."
if command -v git >/dev/null 2>&1 && git rev-parse --git-dir >/dev/null 2>&1; then
    if git diff --quiet -- simulation/firmware.hex simulation/firmware_km3.hex; then
        echo "Wsady .hex sa identyczne z wersja w repozytorium (kompilacja powtarzalna)."
    else
        echo "UWAGA: wsady .hex roznia sie od wersji w repozytorium (inna wersja kompilatora lub zmiany w kodzie)."
    fi
fi
