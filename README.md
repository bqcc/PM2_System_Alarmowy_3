# System Alarmowy Arduino UNO (SimulIDE)

Autonomiczny mikroprocesorowy system alarmowy oparty na **Arduino UNO** oraz cyfrowym czujniku ruchu **PIR**, zrealizowany w środowisku symulacyjnym **SimulIDE** w języku C++.

Projekt opracowany na przedmiot **Podstawy Mechatroniki / Systemy Mikroprocesorowe**.

**Zespół (grupa 3IZ11A):** Jakub Banasiewicz, Łukasz Bera, Kacper Bednarz.

---

## 📌 Główne Funkcjonalności

- **Maszyna stanów (FSM)** – wersja finalna KM3 ma 6 stanów:
  - `KALIBRACJA` (3 s rozgrzewki czujnika PIR z paskiem postępu na LCD – wejście PIR ignorowane).
  - `CZUWANIE` (rozbrojony – zielona dioda LED świeci, czujnik PIR nie wywołuje alarmu).
  - `UZBRAJANIE` (odliczanie 5 sekund na opuszczenie strefy, pulsowanie zielonej LED, sygnały dźwiękowe co 1s).
  - `UZBROJONY` (aktywne monitorowanie ruchu – czerwona dioda LED świeci).
  - `ALARM` (reakcja na ruch w ok. 30 ms – gwałtowne miganie czerwonej LED, dwutonowa syrena piezo 900/1400 Hz, komunikat na LCD).
  - `PAMIEC_ALARMU` (syrena wyciszana automatycznie po 30 s, na LCD pozostaje informacja i licznik alarmów).
- **Logika czujnika PIR**: faza rozgrzewki, cyfrowy filtr zakłóceń 30 ms, aktywny tylko w stanie `UZBROJONY`, zatrzask alarmu.
- **Interfejs użytkownika**:
  - Wyświetlacz LCD 16x2 w trybie 4-bitowym (sterownik HD44780) z własnymi ikonami CGRAM (kłódki, dzwonek).
  - Bezblokowe potwierdzenia dźwiękowe każdej operacji (sekwencer tonów).
  - Przycisk funkcyjny (uzbrajanie / rozbrajanie / kasowanie alarmu z programowym debouncingiem).
- **Pełna bezblokowość**:
  - Cała logika oparta o licznik czasu `millis()` (brak blokujących `delay()` w pętli głównej).

---

## 📄 Dokumentacja KM3

- **[`docs/KM3_Dokumentacja_Techniczna.pdf`](docs/KM3_Dokumentacja_Techniczna.pdf)** – dokumentacja techniczna: zmiany KM2 → KM3, architektura i maszyna stanów, **logika działania czujnika PIR**, **procedura testowa** z protokołem, **instrukcja odtworzenia projektu** (źródło: `docs/KM3_Dokumentacja_Techniczna.md`).
- **[`docs/Instrukcja_macOS.md`](docs/Instrukcja_macOS.md)** – krok po kroku na Macu: instalacja arduino-cli i SimulIDE, ponowna kompilacja, uruchomienie i pokaz testów.
- Testy automatyczne (17 przypadków, uruchamiane na PC bez sprzętu):

  ```bash
  make -C tests            # wersja finalna: 17/17 zaliczonych
  make -C tests test-v1    # pierwsza wersja KM3: testy wykrywają 12 błędów
  ```

- Odtworzenie projektu od zera (instalacja rdzenia AVR, kompilacja KM2 i KM3, testy, sumy SHA-256):

  ```bash
  ./scripts/odtworz_projekt.sh
  ```

---

## 🔌 Przypisanie Pinów (Arduino UNO)

| Pin Arduino | Rola / Komponent | Typ sygnału | Opis |
|:---:|:---|:---:|:---|
| **D2 - D5** | LCD Data (D7..D4) | Cyfrowy (Wyjście) | 4-bitowa magistrala danych wyświetlacza |
| **D6** | Buzzer (AudioOut) | PWM / Cyfrowy (Wyjście) | Syrena alarmowa i sygnały potwierdzenia |
| **D7** | Czujnik ruchu PIR | Cyfrowy (Wejście) | Wejście stanu wysokiego (HIGH = ruch) |
| **D8** | Przycisk funkcyjny | Cyfrowy (Wejście) | `INPUT_PULLUP` (zwarcie do masy GND) |
| **D9** | LED Zielona | Cyfrowy (Wyjście) | Wskaźnik stanu CZUWANIE / UZBRAJANIE |
| **D10** | LED Czerwona | Cyfrowy (Wyjście) | Wskaźnik stanu UZBROJONY / ALARM |
| **D11** | LCD Enable (E) | Cyfrowy (Wyjście) | Linia strobująca LCD |
| **D12** | LCD RS | Cyfrowy (Wyjście) | Linia Register Select LCD |

---

## 🚀 Jak Uruchomić w SimulIDE

1. Pobierz lub sklonuj repozytorium.
2. Otwórz program **SimulIDE** (dostępny na Windows, macOS, Linux na [simulide.com](https://www.simulide.com/)).
3. W SimulIDE kliknij **Open Circuit** (`Ctrl + O` / `Cmd + O`) i wybierz:
   - `simulation/system_alarmowy.sim1` (wersja KM2) lub
   - `simulation/system_alarmowy_km3.sim1` (wersja KM3).
4. Kliknij **czerwony przycisk zasilania** (**Power Circuit** / `F5`) na górnym pasku narzędzi.
5. Układ rozpocznie działanie automatycznie.

---

## 📂 Struktura Projektu

```text
PM2_System_Alarmowy/
├── docs/
│   ├── KM3_Dokumentacja_Techniczna.pdf # Dokumentacja techniczna KM3 (PDF) + źródło .md
│   ├── diagramy/                     # Diagram FSM (.dot) i przebiegi czasowe PIR (.py) + SVG
│   ├── narzedzia/                    # Styl i konwerter HTML -> PDF
│   ├── Instrukcja_macOS.md           # Kompilacja, testy i SimulIDE krok po kroku na macOS
│   ├── Karta_Projektu_KM1.md         # Karta Projektu (cele, harmonogram, podział ról w zespole)
│   ├── Mapa_Polaczen.md              # Kompletny pinout i specyfikacja elektryczna
│   ├── Instrukcja_Uruchomienia_KM2.md # Instrukcja weryfikacji etapu KM2
│   ├── Przygotowanie_do_Obrony_KM2.md # Scenariusz obrony KM2 i pytania
│   └── Instrukcja_Uruchomienia.md    # Pełny przewodnik i scenariusze testowe
├── simulation/
│   ├── system_alarmowy.sim1          # Schemat obwodu w SimulIDE (KM2)
│   ├── firmware.hex                  # Skompilowany wsad binarny (KM2)
│   ├── system_alarmowy_km3.sim1      # Schemat obwodu w SimulIDE (KM3)
│   └── firmware_km3.hex              # Skompilowany wsad binarny (KM3)
├── scripts/
│   ├── odtworz_projekt.sh            # Instalacja zależności, kompilacja, testy, SHA-256
│   └── generuj_pdf.sh                # Generowanie PDF z dokumentacji Markdown
├── tests/
│   ├── test_km3.cpp                  # 17 testów funkcjonalnych firmware KM3
│   ├── mock/                         # Makieta Arduino (czas, piny, tone, LCD HD44780)
│   └── Makefile
└── src/
    ├── system_alarmowy/
    │   └── system_alarmowy.ino       # Kod źródłowy C++ (KM2)
    └── system_alarmowy_km3/
        └── system_alarmowy_km3.ino   # Kod źródłowy C++ (KM3 – wersja finalna)
```
