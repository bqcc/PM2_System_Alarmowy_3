# Instrukcja Uruchomienia Systemu Alarmowego

Kompletny przewodnik uruchomienia, kompilacji oraz testowania projektu **Systemu Alarmowego Arduino UNO** w środowisku symulacyjnym **SimulIDE** oraz na platformie fizycznej.

Projekt posiada dwie wersje:
- **KM2 (Wersja bazowa)**: Maszyna stanów (`CZUWANIE`, `UZBRAJANIE`, `UZBROJONY`, `ALARM`), bezblokowa pętla `millis()`, debouncing przycisku, ekran powitalny.
- **KM3 (Wersja finalna)**: Dodatkowa faza kalibracji sensora PIR ze wskaźnikiem postępu, filtr zakłóceń wejścia PIR (30 ms), ikony kłódek (CGRAM) na LCD, bezblokowe potwierdzenia dźwiękowe uzbrojenia/rozbrojenia oraz zabezpieczenie przed hałasem (auto-wygaszenie syreny po 30s z pamięcią zdarzenia).

> [!NOTE]
> Pełna dokumentacja KM3 (logika czujnika PIR, procedura testowa z protokołem, instrukcja odtworzenia projektu) znajduje się w pliku [`KM3_Dokumentacja_Techniczna.pdf`](KM3_Dokumentacja_Techniczna.pdf). Testy automatyczne uruchamia polecenie `make -C tests`.

---

## 1. Wymagania i Środowisko

1. **SimulIDE**: Zainstalowane w systemie (np. `/Applications/simulide.app`).
2. **Arduino IDE**: Wersja 2.x (ze standardową biblioteką `LiquidCrystal`).
3. **Pliki projektowe**:
   - Schematy symulatora: `simulation/system_alarmowy.sim1` (KM2) oraz `simulation/system_alarmowy_km3.sim1` (KM3)
   - Skompilowane wsady binarne: `simulation/firmware.hex` oraz `simulation/firmware_km3.hex`
   - Kody źródłowe: `src/system_alarmowy/system_alarmowy.ino` oraz `src/system_alarmowy_km3/system_alarmowy_km3.ino`

---

## 2. Szybki Start w SimulIDE (Bez kompilacji)

Wszystkie pliki `.sim1` posiadają już powiązany i w pełni przetestowany wsad `.hex`.

1. Uruchom program **SimulIDE** (z folderu `/Applications` lub Launchpada).
2. Wybierz ikonę **Open Circuit** (skrót `Cmd + O` / `Ctrl + O`) na pasku narzędzi.
3. Wskaż plik schematu:
   - Dla wersji **KM2**: `PM2_System_Alarmowy/simulation/system_alarmowy.sim1`
   - Dla wersji **KM3**: `PM2_System_Alarmowy/simulation/system_alarmowy_km3.sim1`
4. **Włączenie zasilania układu**:
   - Kliknij **czerwony przycisk zasilania** (**Power Circuit**, ikona wyłącznika w lewym górnym rogu paska narzędzi lub klawisz `F5`).
   - Układ natychmiast ożyje – zapali się ekran LCD, a procesor rozpocznie wykonywanie programu.

> [!TIP]
> Jeśli po załadowaniu procesor nie pobrał automatycznie programu: kliknij prawym przyciskiem myszy (PPM) na płytkę **Arduino Uno** na schemacie, wybierz **"Load firmware"**, a następnie wskaż plik `firmware.hex` (dla KM2) lub `firmware_km3.hex` (dla KM3).

---

## 3. Kompilacja Kodu Źródłowego (Opcjonalnie)

Gdy wprowadzisz własne zmiany w kodzie C++, możesz go ponownie skompilować jednym z poniższych sposobów (wymagany rdzeń `arduino:avr@1.8.8` – wtedy wsad jest identyczny bajt w bajt z plikiem w repozytorium). Najprościej użyć skryptu `./scripts/odtworz_projekt.sh`, który instaluje zależności, kompiluje obie wersje i uruchamia testy.

### Sposób A: Przez terminal (arduino-cli)
Będąc w głównym katalogu projektu (poniżej ścieżka do arduino-cli z Arduino IDE na macOS – jeśli arduino-cli jest zainstalowane globalnie, wystarczy `arduino-cli`):

**Dla wersji KM2:**
```bash
"/Applications/Arduino IDE.app/Contents/Resources/app/lib/backend/resources/arduino-cli" compile \
  --fqbn arduino:avr:uno \
  src/system_alarmowy \
  --output-dir simulation/build

cp simulation/build/system_alarmowy.ino.hex simulation/firmware.hex
```

**Dla wersji KM3:**
```bash
"/Applications/Arduino IDE.app/Contents/Resources/app/lib/backend/resources/arduino-cli" compile \
  --fqbn arduino:avr:uno \
  src/system_alarmowy_km3 \
  --output-dir simulation/build_km3

cp simulation/build_km3/system_alarmowy_km3.ino.hex simulation/firmware_km3.hex
```

### Sposób B: Przez aplikację Arduino IDE (GUI)
1. Otwórz **Arduino IDE**.
2. Otwórz plik `src/system_alarmowy/system_alarmowy.ino` (lub `system_alarmowy_km3.ino`).
3. Wybierz płytkę: **Narzędzia -> Płytka -> Arduino AVR Boards -> Arduino Uno**.
4. W menu wybierz: **Szkic -> Eksportuj skompilowany program binarny** (`Cmd + Alt + S`).
5. Wygenerowany plik `.hex` skopiuj do katalogu `simulation/` jako `firmware.hex` (lub `firmware_km3.hex`).

---

## 4. Przewodnik po Elementach Schematu

Na schemacie w SimulIDE znajdują się następujące elementy:
- **Arduino Uno**: Płytka mikrokontrolera wykonująca logikę alarmu.
- **LCD 16x2 (Hd44780)**: Wyświetlacz informujący o aktualnym stanie pracy, czasie odliczania i alertach.
- **LED Czuwanie (Zielona)**: Świeci w stanie rozbrojenia (`CZUWANIE`), pulsuje podczas uzbrajania.
- **LED Alarm (Czerwona)**: Świeci w stanie czuwania na intruza (`UZBROJONY`), miga gwałtownie w stanie `ALARM`.
- **Buzzer (AudioOut)**: Generuje sygnały dźwiękowe odliczania oraz dwutonową syrenę alarmową.
- **Przycisk Uzbrojenia (`Push-11`)**: Przycisk zwierający do masy GND (obsługiwany przez `INPUT_PULLUP` na pinie D8) – służy do uzbrajania, rozbrajania oraz kasowania alarmu.
- **PIR Ruch (`Push-6`)**: Przycisk symulujący czujnik ruchu PIR – wciśnięcie podaje stan wysoki (5V) na pin D7.

---

## 5. Procedura Testowa Krok po Kroku

Wykonaj poniższe kroki w symulatorze po włączeniu zasilania:

### Test 1: Inicjalizacja i Stan Spoczynkowy (CZUWANIE)
1. **Obserwacja**:
   - W wersji KM2: ekran powitalny "SYSTEM ALARMOWY / Inicjalizacja...", a po 1s stan spoczynkowy:
     ```text
     STAN: CZUWANIE
     System rozbroj.
     ```
   - W wersji KM3: 3-sekundowa faza "Kalibracja PIR.." z animowanym paskiem postępu w dolnym wierszu, krótki sygnał gotowości, po czym:
     ```text
     [Kłódka Otwarta] STAN: CZUWANIE
     System rozbroj.
     ```
2. **Weryfikacja**:
   - Dioda zielona świeci ciągle.
   - Dioda czerwona jest wyłączona.
   - Buzzer milczy.
   - **Kliknij przycisk `PIR Ruch`**: układ nie reaguje (system rozbrojony ignoruje ruch).

### Test 2: Rozpoczęcie Uzbrajania (Exit Delay)
1. **Akcja**: Kliknij raz przycisk **`Przycisk Uzbrojenia`**.
2. **Obserwacja**:
   - Stan przechodzi w `UZBRAJANIE...`.
   - Na wyświetlaczu LCD pojawia się odliczanie czasu na opuszczenie strefy: `Wyjscie: 5s`, `4s`, `3s`...
   - Zielona dioda pulsuje.
   - Buzzer emituje krótki dźwięk (kliknięcie) co każdą sekundę (w KM3 start odliczania potwierdza dodatkowy sygnał 1000 Hz).
3. **Test anulowania (opcjonalny)**:
   - Jeśli wciśniesz przycisk uzbrojenia w trakcie odliczania, procedura zostanie przerwana i system natychmiast wróci do bezpiecznego stanu `CZUWANIE`.

### Test 3: Przejście w Stan Uzbrojenia (UZBROJONY)
1. **Akcja**: Odczekaj pełne 5 sekund bez dotykania przycisków.
2. **Obserwacja**:
   - Po upływie 5s zielona dioda gaśnie, a czerwona dioda zapala się na stałe.
   - W wersji KM3 buzzer emituje podwójny sygnał potwierdzenia.
   - LCD wyświetla:
     ```text
     [Kłódka Zamknięta] STAN:UZBROJONY      (KM2: "STAN: UZBROJONY" bez ikony)
     Monitorowanie...
     ```
3. **Test rozbrojenia (opcjonalny)**:
   - Wciśnięcie przycisku uzbrojenia w tym stanie rozbraja układ i przywraca stan `CZUWANIE`.

### Test 4: Wykrycie Intruza i Wzbudzenie Alarmu (ALARM)
1. **Akcja**: Będąc w stanie `UZBROJONY`, kliknij przycisk **`PIR Ruch`** (symulacja ruchu intruza). W KM3 sygnał musi trwać co najmniej 30 ms (filtr zakłóceń) – każde normalne kliknięcie myszą spełnia ten warunek.
2. **Obserwacja**:
   - Natychmiastowa reakcja:
     - LCD wyświetla alarm:
       ```text
       [Dzwonek] ! ALARM ! [Dzwonek]
       Wykryto intruza!
       ```
     - Czerwona dioda LED miga bardzo szybko (co ~180-200 ms).
     - Buzzer generuje modulowany dwutonowy dźwięk syreny (naprzemienne tony 900 Hz i 1400 Hz).

### Test 5: Skasowanie Alarmu i Reset Systemu
1. **Akcja**: Wciśnij przycisk **`Przycisk Uzbrojenia`** podczas trwania alarmu.
2. **Obserwacja**:
   - Syrena alarmowa natychmiast cichnie.
   - Czerwona dioda gaśnie.
   - Zielona dioda zapala się, a układ powraca do stanu `CZUWANIE`.

### Test 6 (Tylko KM3): Limit Czasu Trwania Syreny (Auto-silence)
1. **Akcja**: Wywołaj alarm i pozostaw układ bez wciskania przycisku przez 30 sekund.
2. **Obserwacja**:
   - Po 30 sekundach syrena cichnie (ochrona przetwornika i środowiska przed hałasem).
   - Układ przechodzi do stanu `STAN_PAMIEC_ALARMU`:
     ```text
     [Dzwonek] BYL ALARM x1
     Wcisnij przycisk
     ```
   - Czerwona dioda wolno miga, sygnalizując fakt wystąpienia włamania podczas nieobecności.
   - Wciśnięcie przycisku kasuje pamięć alarmu i przywraca stan `CZUWANIE`.

---

## 6. Podgląd Logów Szeregowych (Serial Monitor)

Układ wysyła pełne komunikaty diagnostyczne z prędkością **9600 baud**.
Aby podejrzeć logi w SimulIDE:
1. Kliknij prawym przyciskiem myszy (PPM) na płytkę **Arduino Uno** na schemacie.
2. Wybierz opcję **"Open Serial Monitor"**.
3. Upewnij się, że prędkość transmisji wynosi `9600`.
4. W oknie tekstowym zobaczysz historię wszystkich zdarzeń maszyny stanów:
   ```text
   ==================================================
    SYSTEM ALARMOWY ARDUINO UNO - WERSJA FINALNA KM3
   ==================================================
   Stan -> KALIBRACJA
   [FSM] Kalibracja PIR zakonczona. Gotowy do pracy.
   Stan -> CZUWANIE
   [FSM] Przycisk wcisniety -> Rozpoczecie procedury uzbrajania
   Stan -> UZBRAJANIE
   [FSM] Czas na wyjscie minal -> System UZBROJONY
   Stan -> UZBROJONY
   [FSM] !!! WYKRYTO RUCH! Wzbudzenie alarmu nr: 1
   Stan -> ALARM
   [FSM] Alarm skasowany przez uzytkownika -> Reset
   Stan -> CZUWANIE
   ```

---

## 7. Rozwiązywanie Problemów (FAQ)

- **Ekran jest ciemny / nic nie wyświetla**:
  - Upewnij się, że kliknąłeś czerwony przycisk zasilania (**Power Circuit** / `F5`) w SimulIDE.
  - Sprawdź, czy dioda RUN na płytce świeci na niebiesko.
  - Upewnij się, że wczytany jest najnowszy plik schematu, w którym pin RW wyświetlacza jest połączony z masą (`Ground-3`).
- **Przycisk nie reaguje**:
  - Klikaj bezpośrednio w symbol przycisku na schemacie lewym przyciskiem myszy.
- **Brak dźwięku w głośnikach komputera**:
  - Sprawdź głośność w systemie oraz upewnij się, że element `AudioOut` ma zaznaczoną właściwość `Buzzer: true`.
