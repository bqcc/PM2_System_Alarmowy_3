# Instrukcja dla macOS: kompilacja, testy i uruchomienie w SimulIDE

Ta instrukcja prowadzi krok po kroku przez pracę z projektem na Macu (Intel lub Apple Silicon M1–M4):

1. instalację narzędzi,
2. ponowną kompilację firmware (`.hex`),
3. uruchomienie testów automatycznych i pokazanie, że wykrywają błędy,
4. uruchomienie układu w SimulIDE.

Wszystkie polecenia wpisuje się w aplikacji **Terminal** (Programy → Narzędzia → Terminal).

---

## 1. Instalacja narzędzi (jednorazowo)

### 1.1. Narzędzia wiersza poleceń Xcode (kompilator C++ i `make` do testów)

```bash
xcode-select --install
```

Pojawi się okno systemowe, kliknij **Zainstaluj**. Jeśli narzędzia już są, polecenie zwróci komunikat „already installed”. Sprawdzenie:

```bash
g++ --version     # Apple clang ...
make --version
git --version
```

### 1.2. Rosetta 2 (tylko Mac z procesorem Apple M1/M2/M3/M4)

Kompilator AVR z rdzenia `arduino:avr@1.8.8` jest zbudowany dla procesorów Intel i na Apple Silicon działa przez Rosettę:

```bash
softwareupdate --install-rosetta --agree-to-license
```

### 1.3. arduino-cli

**Wariant A – Homebrew** (zalecany; Homebrew instaluje się poleceniem ze strony https://brew.sh):

```bash
brew install arduino-cli
arduino-cli version
```

**Wariant B – arduino-cli z zainstalowanego Arduino IDE 2.x** (bez Homebrew):

```bash
alias arduino-cli="/Applications/Arduino IDE.app/Contents/Resources/app/lib/backend/resources/arduino-cli"
arduino-cli version
```

Alias działa tylko w bieżącym oknie Terminala. W nowym oknie trzeba go wpisać ponownie.

### 1.4. Rdzeń Arduino AVR i biblioteka LCD (przypięte wersje)

```bash
arduino-cli core update-index
arduino-cli core install arduino:avr@1.8.8
arduino-cli lib install "LiquidCrystal@1.0.7"
```

Te same wersje gwarantują, że skompilowany plik `.hex` będzie identyczny bajt w bajt z plikiem w repozytorium.

### 1.5. SimulIDE

1. Pobierz wersję dla macOS ze strony https://simulide.com (wersja 1.0.0 lub nowsza).
2. Przeciągnij `simulide.app` do folderu **Programy** (`/Applications`).
3. Przy pierwszym uruchomieniu macOS może zablokować aplikację spoza App Store („nie można sprawdzić dewelopera”). Wtedy kliknij ją w Finderze prawym przyciskiem → **Otwórz** → **Otwórz**. Możesz też zdjąć blokadę w Terminalu:

   ```bash
   xattr -dr com.apple.quarantine /Applications/simulide.app
   ```

---

## 2. Pobranie projektu

```bash
cd ~/Desktop
git clone https://github.com/bqcc/PM2_System_Alarmowy_3.git
cd PM2_System_Alarmowy_3
```

Klonuj bez opcji `--depth`. Pełna historia jest potrzebna do pokazu z punktu 4.3.

Wszystkie dalsze polecenia wykonuj **w katalogu głównym projektu** (`PM2_System_Alarmowy_3`).

---

## 3. Ponowna kompilacja firmware

### 3.1. Kompilacja wersji finalnej (KM3)

```bash
arduino-cli compile --fqbn arduino:avr:uno src/system_alarmowy_km3 \
    --output-dir simulation/build_km3
cp simulation/build_km3/system_alarmowy_km3.ino.hex simulation/firmware_km3.hex
```

Oczekiwany wynik:

```text
Sketch uses 8110 bytes (25%) of program storage space. Maximum is 32256 bytes.
Global variables use 526 bytes (25%) of dynamic memory, leaving 1522 bytes for local variables.
```

### 3.2. (Opcjonalnie) Kompilacja wersji KM2

```bash
arduino-cli compile --fqbn arduino:avr:uno src/system_alarmowy \
    --output-dir simulation/build
cp simulation/build/system_alarmowy.ino.hex simulation/firmware.hex
```

### 3.3. Sprawdzenie, że kompilacja jest powtarzalna

```bash
shasum -a 256 simulation/firmware_km3.hex simulation/firmware.hex
git status simulation/
```

Oczekiwane sumy SHA-256:

| Plik | SHA-256 |
|:---|:---|
| `simulation/firmware_km3.hex` | `d7fd2392d752d12ad6806cbc64bd0f1f60808fdf35762cd957636a2faad7ce9c` |
| `simulation/firmware.hex` | `6596178febb6688485f18baa693071306f98538cf6067b0c5e879d3508ccf61b` |

`git status` nie powinien pokazywać zmian w plikach `.hex`. To dowód, że wsad w repozytorium powstał dokładnie z tego kodu źródłowego.

### 3.4. Wszystko jednym poleceniem

Skrypt instaluje rdzeń i bibliotekę, kompiluje KM2 i KM3, uruchamia testy i wypisuje sumy kontrolne:

```bash
./scripts/odtworz_projekt.sh
```

Jeśli używasz arduino-cli z Arduino IDE (wariant B), wskaż go zmienną:

```bash
ARDUINO_CLI="/Applications/Arduino IDE.app/Contents/Resources/app/lib/backend/resources/arduino-cli" ./scripts/odtworz_projekt.sh
```

---

## 4. Testy automatyczne – uruchomienie i pokaz

Testy kompilują ten sam plik `system_alarmowy_km3.ino` zwykłym kompilatorem na Macu, razem z makietą Arduino (wirtualny czas, piny, buzzer, wyświetlacz LCD). Nie potrzebują płytki ani SimulIDE i trwają około sekundy.

### 4.1. Wszystkie testy

```bash
make -C tests
```

Oczekiwany wynik:

```text
Testy firmware: ../src/system_alarmowy_km3/system_alarmowy_km3.ino

  [ OK ] TC-01  Kalibracja PIR po wlaczeniu zasilania
  [ OK ] TC-02  Ruch i przycisk ignorowane w kalibracji
  [ OK ] TC-03  Ruch ignorowany w stanie CZUWANIE
  [ OK ] TC-04  Uzbrajanie: odliczanie, pulsowanie, tykanie
  [ OK ] TC-05  Anulowanie uzbrajania
  [ OK ] TC-06  Przejscie w UZBROJONY + potwierdzenie
  [ OK ] TC-07  Rozbrojenie bez alarmu
  [ OK ] TC-08  Wykrycie ruchu -> ALARM (syrena, LED, LCD)
  [ OK ] TC-09  Filtr zaklocen wejscia PIR
  [ OK ] TC-10  Skasowanie alarmu przyciskiem
  [ OK ] TC-11  Limit syreny 30 s -> PAMIEC_ALARMU
  [ OK ] TC-12  Kasowanie pamieci + licznik zdarzen
  [ OK ] TC-13  Debouncing przycisku
  [ OK ] TC-14  Brak blokujacego delay() w petli
  [ OK ] TC-15  Teksty LCD mieszcza sie w 16 kolumnach
  [ OK ] TC-16  Brak migotania / zbednych zapisow LCD
  [ OK ] TC-17  Odpornosc na przepelnienie millis()

Wynik: 17 zaliczonych, 0 niezaliczonych
```

### 4.2. Pojedynczy test

```bash
make -C tests TC=TC-09
```

### 4.3. Pokaz: testy wykrywają błędy pierwszej wersji KM3

Pierwsza wersja kodu KM3 (commit `86878a8`) zawierała błędy opisane w rozdziale 3.2 dokumentacji PDF. Te same testy uruchomione na tamtej wersji:

```bash
make -C tests test-v1
```

Oczekiwany wynik: `Wynik: 5 zaliczonych, 12 niezaliczonych`. Pod każdym `[FAIL]` widać, które kryterium nie zostało spełnione, na przykład:

```text
  [FAIL] TC-06  Przejscie w UZBROJONY + potwierdzenie
      BLAD: potwierdzenie uzbrojenia: ton 1200 Hz >= 70 ms  (linia 215)
      BLAD: potwierdzenie uzbrojenia: ton 1600 Hz >= 100 ms  (linia 216)
      BLAD: LCD: caly napis UZBROJONY widoczny  (linia 217)
      LCD: |@ STAN: UZBROJON|
           |Monitorowanie...|
```

W ostatnich liniach widać zawartość wyświetlacza: litera „Y” nie mieści się w 16 kolumnach.

### 4.4. Pokaz na żywo: wprowadzenie błędu i jego wykrycie

1. Otwórz `src/system_alarmowy_km3/system_alarmowy_km3.ino` i zmień filtr PIR z 30 ms na 0:

   ```cpp
   const uint32_t PIR_FILTR_MS     = 0;     // było: 30
   ```

2. Uruchom test filtru:

   ```bash
   make -C tests TC=TC-09
   ```

   Wynik: `[FAIL] TC-09 Filtr zaklocen wejscia PIR` – szpilka 5 ms wywołuje teraz fałszywy alarm.

3. Przywróć oryginał i sprawdź ponownie:

   ```bash
   git checkout src/system_alarmowy_km3/system_alarmowy_km3.ino
   make -C tests
   ```

   Wynik: znowu `17 zaliczonych, 0 niezaliczonych`.

### 4.5. Sprzątanie

```bash
make -C tests clean
```

---

## 5. Uruchomienie w SimulIDE

1. Uruchom **SimulIDE** z folderu Programy.
2. **Open Circuit** (`Cmd + O`) → wybierz `simulation/system_alarmowy_km3.sim1`.
   Plik `firmware_km3.hex` musi leżeć w tym samym katalogu co `.sim1` (schemat wskazuje go ścieżką względną).
3. Kliknij prawym przyciskiem na płytkę **Arduino Uno** → **Open Serial Monitor** i ustaw 9600 bd. Logi maszyny stanów będą widoczne obok schematu.
4. Włącz zasilanie: czerwony przycisk **Power Circuit** na pasku narzędzi.
5. Jeśli procesor nie wczytał programu: prawy przycisk na Arduino Uno → **Load firmware** → `simulation/firmware_km3.hex`.

Po ponownej kompilacji (punkt 3) wczytaj nowy plik `.hex` tak samo (Load firmware) albo otwórz schemat od nowa.

### Scenariusz pokazu (ok. 3 minuty)

| Krok | Akcja | Co widać |
|:---:|:---|:---|
| 1 | włącz zasilanie | „Kalibracja PIR..” i rosnący pasek przez 3 s, potem krótki sygnał, zielona LED, „STAN: CZUWANIE” |
| 2 | kliknij `PIR Ruch` | brak reakcji – system rozbrojony |
| 3 | kliknij `Przycisk Uzbrojenia` | „UZBRAJANIE... / Wyjscie: 5s”, odliczanie, pulsuje zielona LED, tykanie |
| 4 | odczekaj 5 s | podwójny sygnał, czerwona LED, „STAN:UZBROJONY” |
| 5 | kliknij `PIR Ruch` | ALARM: syrena 900/1400 Hz, szybkie miganie czerwonej LED, „! ALARM ! / Wykryto intruza!” |
| 6 | kliknij `Przycisk Uzbrojenia` | syrena cichnie, sygnał skasowania, CZUWANIE |
| 7 | (opcjonalnie) uzbrój, wywołaj alarm i odczekaj 30 s | syrena wycisza się sama, „BYL ALARM x2 / Wcisnij przycisk”, wolne miganie LED |

Pełna procedura z protokołem do podpisania: rozdział 7.4 pliku `docs/KM3_Dokumentacja_Techniczna.pdf`.

---

## 6. (Opcjonalnie) Ponowne wygenerowanie dokumentacji PDF

Potrzebne tylko po zmianie pliku `docs/KM3_Dokumentacja_Techniczna.md`:

```bash
brew install pandoc node graphviz
npm install -g playwright && npx playwright install chromium
NODE_PATH="$(npm root -g)" ./scripts/generuj_pdf.sh
```

---

## 7. Rozwiązywanie problemów na macOS

| Objaw | Rozwiązanie |
|:---|:---|
| `xcrun: error: invalid active developer path` | brak narzędzi Xcode – `xcode-select --install` |
| `bad CPU type in executable` przy kompilacji (Mac M1–M4) | zainstaluj Rosettę (punkt 1.2) |
| `arduino-cli: command not found` | zainstaluj przez Homebrew albo ustaw alias z punktu 1.3 (wariant B) |
| `LiquidCrystal.h: No such file or directory` | `arduino-cli lib install "LiquidCrystal@1.0.7"` |
| Inna suma SHA-256 pliku `.hex` | inna wersja rdzenia – `arduino-cli core install arduino:avr@1.8.8` |
| `make test-v1`: `fatal: invalid object name '86878a8'` | repozytorium sklonowane płytko – sklonuj ponownie bez `--depth` |
| „Nie można otworzyć simulide.app” | prawy przycisk → Otwórz albo `xattr -dr com.apple.quarantine /Applications/simulide.app` |
| LCD w SimulIDE pusty | symulacja nie jest włączona (Power Circuit) albo wsad nie został wczytany (Load firmware) |
| Brak dźwięku | element `AudioOut` musi mieć `Buzzer = true`; sprawdź głośność systemu |
