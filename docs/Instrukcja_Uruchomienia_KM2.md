# Instrukcja Uruchomienia i Weryfikacji (KM2)

Niniejszy dokument stanowi kompletny przewodnik po kompilacji, wgraniu oraz weryfikacji działania **Systemu Alarmowego** w symulatorze **SimulIDE** oraz na fizycznej płytce **Arduino UNO**.

---

## 1. Wymagania Wstępne i Środowisko

1. **SimulIDE**: Wersja 1.0.0 lub nowsza (np. zainstalowana w `/Applications/simulide.app`).
2. **Arduino IDE**: Wersja 2.x lub CLI (`arduino-cli`).
3. **Biblioteki**: Standardowa biblioteka `LiquidCrystal` (wbudowana w środowisko Arduino).
4. **Pliki projektu**:
   - Kod źródłowy: `src/system_alarmowy/system_alarmowy.ino`
   - Schemat symulacyjny: `simulation/system_alarmowy.sim1`
   - Skompilowany wsad: `simulation/firmware.hex`

---

## 2. Kompilacja Kodu Źródłowego

### Sposób A: Przez wbudowane narzędzie terminalowe (arduino-cli)
Będąc w głównym katalogu projektu, wykonaj polecenie:
```bash
"/Applications/Arduino IDE.app/Contents/Resources/app/lib/backend/resources/arduino-cli" compile \
  --fqbn arduino:avr:uno \
  src/system_alarmowy \
  --output-dir simulation/build

cp simulation/build/system_alarmowy.ino.hex simulation/firmware.hex
```

### Sposób B: Przez środowisko graficzne Arduino IDE
1. Otwórz program **Arduino IDE**.
2. Wybierz z menu: **Plik -> Otwórz...** i wskaż plik `src/system_alarmowy/system_alarmowy.ino`.
3. W menu **Narzędzia -> Płytka** wybierz: `Arduino Uno`.
4. Wybierz z menu: **Szkic -> Eksportuj skompilowany program binarny** (skrót: `Cmd + Alt + S` / `Ctrl + Alt + S`).
5. Plik `.hex` zostanie wygenerowany w katalogu ze szkicem.

---

## 3. Uruchomienie Schematu w SimulIDE

1. Uruchom program **SimulIDE** (np. z katalogu `/Applications/simulide.app`).
2. W oknie symulatora wybierz ikonę folderu **Open Circuit** (lub skrót `Ctrl+O` / `Cmd+O`).
3. Wskaż plik:
   ```
   PM2_System_Alarmowy/simulation/system_alarmowy.sim1
   ```
4. Na schemacie zobaczysz:
   - Płytkę **Arduino Uno** z podłączonym wsadem `firmware.hex`.
   - Wyświetlacz **LCD 16x2 (HD44780)**.
   - Diodę **zieloną** (Czuwanie) oraz **czerwoną** (Alarm).
   - **Buzzer** piezoelektryczny.
   - Przycisk **PIR Sensor (Ruch)** symulujący czujnik ruchu.
   - Przycisk **Przycisk Uzbrojenia** (podłączony do pinu D8 i GND).
5. Kliknij czerwony przycisk zasilania **Power Circuit** (ikona włącznika na górnym pasku narzędzi SimulIDE).
6. **Gotowe!** Układ rozpocznie symulację od ekranu powitalnego.

> [!TIP]
> Jeśli wsad nie załaduje się automatycznie: kliknij prawym przyciskiem myszy (PPM) na płytkę **Arduino Uno** na schemacie, wybierz **"Load firmware"**, a następnie wskaż plik `simulation/firmware.hex`.

---

## 4. Scenariusze Testowe i Weryfikacja Działania

| Nr testu | Nazwa testu | Akcja użytkownika | Oczekiwana reakcja układu | Wynik weryfikacji |
|:---:|:---|:---|:---|:---:|
| **TC-01** | **Inicjalizacja i Stan CZUWANIE** | Uruchomienie zasilania symulatora | 1. Na LCD pojawia się na 1s napis "SYSTEM ALARMOWY / Inicjalizacja...".<br>2. Przejście w stan czuwania: LCD pokazuje `STAN: CZUWANIE / System rozbroj.`.<br>3. Zielona dioda LED świeci światłem ciągłym.<br>4. Czerwona dioda LED zgaszona, buzzer milczy. | **POZYTYWNY** |
| **TC-02** | **Brak reakcji na ruch w czuwaniu** | Kliknięcie przycisku `PIR Sensor (Ruch)` | Brak zmiany stanu – czujnik w czuwaniu jest ignorowany, alarm się nie włącza. | **POZYTYWNY** |
| **TC-03** | **Rozpoczęcie uzbrajania (Exit Delay)** | Kliknięcie przycisku `Przycisk Uzbrojenia` | 1. Stan przechodzi w `UZBRAJANIE`.<br>2. LCD wyświetla `UZBRAJANIE... / Wyjscie: 5s` i odlicza w dół co sekundę.<br>3. Zielona dioda pulsuje.<br>4. Buzzer wydaje krótki sygnał dźwiękowy co 1 sekundę. | **POZYTYWNY** |
| **TC-04** | **Anulowanie uzbrajania** | Wciśnięcie przycisku uzbrojenia w trakcie odliczania (np. przy 3s) | 1. Odliczanie zostaje natychmiast przerwane.<br>2. Układ wraca do stanu `CZUWANIE`.<br>3. Zielona dioda świeci ciągle, na LCD powraca `STAN: CZUWANIE`. | **POZYTYWNY** |
| **TC-05** | **Przejście w stan UZBROJONY** | Odczekanie pełnych 5 sekund odliczania | 1. Upływ czasu wyjścia.<br>2. Zielona dioda gaśnie, czerwona dioda zapala się na stałe.<br>3. LCD wyświetla: `STAN: UZBROJONY / Monitorowanie...`.<br>4. Buzzer cichnie. | **POZYTYWNY** |
| **TC-06** | **Rozbrojenie bez wywołania alarmu** | Wciśnięcie przycisku w stanie `UZBROJONY` | System natychmiast przechodzi do `CZUWANIE` (zielona dioda włączona, czerwona zgaszona). | **POZYTYWNY** |
| **TC-07** | **Wykrycie intruza (Stan ALARM)** | Będąc w stanie `UZBROJONY`, kliknięcie przycisku `PIR Sensor (Ruch)` | 1. Błyskawiczne przejście do stanu `ALARM`.<br>2. LCD wyświetla ostrzeżenie: `!!! ALARM! !!! / Wykryto intruza!`.<br>3. Czerwona dioda LED miga szybko (co 200 ms).<br>4. Buzzer generuje modulowany dwutonowy sygnał syreny (900 Hz / 1400 Hz). | **POZYTYWNY** |
| **TC-08** | **Kasowanie alarmu i powrót** | Wciśnięcie przycisku funkcyjnego podczas trwania alarmu | 1. Syrena natychmiast cichnie.<br>2. Czerwona dioda gaśnie.<br>3. Zielona dioda zapala się, a LCD wraca do `STAN: CZUWANIE`. | **POZYTYWNY** |

---

## 5. Diagnostyka przez Monitor Szeregowy (Serial Monitor)

Mikrokontroler wysyła komunikaty diagnostyczne z prędkością **9600 baud**. 

Aby włączyć podgląd w SimulIDE:
1. Kliknij prawym przyciskiem myszy na płytkę **Arduino Uno**.
2. Wybierz opcję **"Open Serial Monitor"**.
3. Ustaw prędkość na `9600`.
4. W oknie pojawią się przejścia maszyny stanów:
   ```text
   ========================================
    SYSTEM ALARMOWY ARDUINO UNO - START
   ========================================
   Stan zmieniony na: CZUWANIE
   [FSM] Wcisnieto przycisk -> Rozpoczecie uzbrajania
   Stan zmieniony na: UZBRAJANIE (odliczanie)
   [FSM] Czas wyjscia minal -> System UZBROJONY
   Stan zmieniony na: UZBROJONY
   [FSM] !!! WYKRYTO RUCH PRZEZ CZUJNIK PIR -> ALARM !!!
   Stan zmieniony na: ALARM
   [FSM] Skasowano alarm przyciskiem -> Powrot do czuwania
   Stan zmieniony na: CZUWANIE
   ```

---

## 6. Rozwiązywanie Problemów (FAQ / Troubleshooting)

- **Problem**: Wyświetlacz LCD jest pusty po uruchomieniu symulacji.
  - *Rozwiązanie*: Upewnij się, że pin RW wyświetlacza jest połączony z masą GND oraz że wsad `.hex` został prawidłowo załadowany do procesora (niebieska dioda RUN na schemacie powinna świecić).
- **Problem**: Przycisk nie reaguje na kliknięcia.
  - *Rozwiązanie*: W SimulIDE klikaj lewym przyciskiem myszy centralnie w symbol przycisku. Kod posiada filtr drgań 50 ms (`DEBOUNCE_DELAY`), więc każde pewne naciśnięcie zostanie zarejestrowane.
- **Problem**: Brak dźwięku buzzera.
  - *Rozwiązanie*: Upewnij się, że element `Audio-1` w SimulIDE ma zaznaczoną właściwość `Buzzer: true` oraz że dźwięk w systemie operacyjnym nie jest wyciszony.
