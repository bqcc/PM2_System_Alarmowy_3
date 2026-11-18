# System Alarmowy Arduino UNO (SimulIDE)

Autonomiczny mikroprocesorowy system alarmowy oparty na **Arduino UNO** oraz cyfrowym czujniku ruchu **PIR**, zrealizowany w środowisku symulacyjnym **SimulIDE** w języku C++.

Projekt opracowany na przedmiot **Podstawy Mechatroniki / Systemy Mikroprocesorowe**.

---

## 📌 Główne Funkcjonalności

- **Maszyna stanów (FSM)**:
  - `CZUWANIE` (rozbrojony – zielona dioda LED świeci, czujnik PIR nie wywołuje alarmu).
  - `UZBRAJANIE` (odliczanie 5 sekund na opuszczenie strefy, pulsowanie zielonej LED, sygnały dźwiękowe co 1s).
  - `UZBROJONY` (aktywne monitorowanie ruchu – czerwona dioda LED świeci).
  - `ALARM` (natychmiastowa reakcja na ruch – gwałtowne miganie czerwonej LED, dwutonowa syrena piezo 900/1400 Hz, komunikat na LCD).
- **Interfejs użytkownika**:
  - Wyświetlacz LCD 16x2 w trybie 4-bitowym (sterownik HD44780).
  - Przycisk funkcyjny (uzbrajanie / rozbrajanie / kasowanie alarmu z programowym debouncingiem).
- **Pełna bezblokowość**:
  - Cała logika oparta o licznik czasu `millis()` (brak blokujących `delay()` w pętli głównej).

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
│   ├── Karta_Projektu_KM1.md         # Karta Projektu (cele, harmonogram, podział ról A/B/C)
│   ├── Mapa_Polaczen.md              # Kompletny pinout i specyfikacja elektryczna
│   ├── Instrukcja_Uruchomienia_KM2.md # Instrukcja weryfikacji etapu KM2
│   └── Instrukcja_Uruchomienia.md    # Pełny przewodnik i scenariusze testowe
├── simulation/
│   ├── system_alarmowy.sim1          # Schemat obwodu w SimulIDE (KM2)
│   ├── firmware.hex                  # Skompilowany wsad binarny (KM2)
│   ├── system_alarmowy_km3.sim1      # Schemat obwodu w SimulIDE (KM3)
│   └── firmware_km3.hex              # Skompilowany wsad binarny (KM3)
└── src/
    ├── system_alarmowy/
    │   └── system_alarmowy.ino       # Kod źródłowy C++ (KM2)
    └── system_alarmowy_km3/
        └── system_alarmowy_km3.ino   # Kod źródłowy C++ (KM3)
```
