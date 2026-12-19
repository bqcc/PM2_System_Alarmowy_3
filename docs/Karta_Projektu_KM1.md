# Karta Projektu (Kamień Milowy 1 - KM1)

---

## 1. Informacje Podstawowe

| Pole | Wartość |
|:---|:---|
| **Tytuł Projektu** | Autonomiczny mikroprocesorowy system alarmowy z czujnikiem PIR i wyświetlaczem LCD |
| **Zespół** | Jakub Banasiewicz, Łukasz Bera, Kacper Bednarz |
| **Grupa** | 3IZ11A |
| **Kierunek / Przedmiot** | Podstawy Mechatroniki / Systemy Mikroprocesorowe |
| **Platforma Sprzętowa** | Arduino UNO (mikrokontroler ATmega328P) |
| **Środowisko Symulacyjne** | SimulIDE |
| **Język Programowania** | C++ (Arduino Core) |
| **Środowisko Programistyczne**| Arduino IDE / arduino-cli |

---

## 2. Opis Problemu i Cel Projektu

Brak stałego monitorowania obecności i zabezpieczenia pomieszczeń przed nieautoryzowanym dostępem rodzi wysokie ryzyko kradzieży, włamania lub dewastacji mienia. 

**Rozwiązanie:**
Celem projektu jest opracowanie, zaimplementowanie i zweryfikowanie w symulatorze autonomicznego systemu alarmowego opartego na mikrokontrolerze **Arduino UNO** oraz cyfrowym czujniku ruchu **PIR**. System umożliwia:
- Wygodne uzbrajanie i rozbrajanie za pomocą dedykowanego przycisku funkcyjnego z uwzględnieniem czasu na opuszczenie strefy (opóźnienie wyjścia / Exit Delay).
- Ciągłe, niezawodne monitorowanie sygnału z czujnika ruchu.
- Natychmiastową, zsynchronizowaną sygnalizację optyczną (diody LED) oraz akustyczną (przetwornik piezo / buzzer) po wykryciu intruza.
- Przekazywanie czytelnych informacji tekstowych o aktualnym stanie pracy na wyświetlaczu ciekłokrystalicznym LCD 16x2 w standardzie HD44780.

---

## 3. Główne Funkcjonalności Systemu

1. **Cztery stany pracy systemu (Maszyna Stanów - FSM)**:
   - **CZUWANIE (Rozbrojony)**: System bezpieczny, brak reakcji na czujnik PIR, zielona dioda LED informuje o gotowości, na LCD widnieje informacja o rozbrojeniu.
   - **UZBRAJANIE (Exit Delay)**: Odliczanie czasu na opuszczenie pomieszczenia (np. 5 s), pulsowanie diody zielonej, rytmiczne pikanie buzzera, możliwość anulowania operacji ponownym wciśnięciem przycisku.
   - **UZBROJONY**: Ciągły nadzór nad strefą, świeci dioda czerwona, aktywne wejście czujnika PIR.
   - **ALARM**: Natychmiastowa reakcja na ruch intruza – głośna dwutonowa syrena alarmowa, gwałtowne miganie czerwonej diody LED, alarmujący komunikat na wyświetlaczu LCD.
2. **Filtracja zakłóceń wejściowych (Debouncing)**:
   - Eliminacja drgań styków przycisku uzbrajania/rozbrajania realizowana algorytmicznie w czasie rzeczywistym.
3. **Architektura bezblokująca**:
   - Brak blokujących wywołań funkcji `delay()` w pętli głównej – koordynacja oparta o licznik czasu systemowego `millis()`. Zapewnia to natychmiastową reakcję na przycisk użytkownika w dowolnym momencie (np. podczas wycia syreny).
4. **Interfejs użytkownika**:
   - Wyświetlacz LCD 16x2 informujący o stanie systemu, pozostałym czasie uzbrajania oraz detekcji włamania.
   - Monitor portu szeregowego (UART, 9600 baud) wysyłający zdarzenia diagnostyczne i logi przejść maszyny stanów.

---

## 4. Harmonogram Realizacji

| Etap | Zakres prac | Status |
|:---|:---|:---:|
| **KM1 – Koncepcja, platforma i schemat wstępny** | Karta Projektu, przypisanie wejść i wyjść mikrokontrolera, opracowanie wstępnego schematu ideowego w SimulIDE (`.sim1`). | **ZREALIZOWANY** |
| **KM2 – Kod źródłowy, schemat i wstępna weryfikacja** | Działająca robocza wersja oprogramowania C++ obsługująca maszynę stanów, powiązanie kodu ze schematem SimulIDE, instrukcja uruchomienia i testów. | **ZREALIZOWANY** |
| **KM3 – Kompletna dokumentacja, testy i odtworzenie** | Finalny kod źródłowy, dokumentacja techniczna PDF z opisem logiki PIR (`docs/KM3_Dokumentacja_Techniczna.pdf`), 17 testów automatycznych + procedura akceptacyjna w SimulIDE, instrukcja replikacji i skrypt `scripts/odtworz_projekt.sh`. | **ZREALIZOWANY** |
| **Finał – Prezentacja i obrona projektu** | Kompletne archiwum projektu, demonstracja symulacji naruszenia strefy w SimulIDE, obrona rozwiązań inżynierskich. | Zaplanowany |

---

## 5. Podział Ról i Zakres Odpowiedzialności w Zespole

### Jakub Banasiewicz: Warstwa Sprzętowa, Schemat Ideowy i Połączenia w SimulIDE
- Opracowanie kompletnego schematu elektronicznego w środowisku SimulIDE (`simulation/system_alarmowy.sim1`).
- Dobór komponentów: mikrokontroler Arduino Uno, wyświetlacz HD44780, buzzer piezo, diody LED, rezystory ograniczające i czujnik PIR.
- Opracowanie mapy pinów i weryfikacja poprawności połączeń elektrycznych w symulatorze.
- Przygotowanie wstępnej instrukcji uruchomienia na KM2.

### Łukasz Bera: Architektura Oprogramowania i Logika Maszyny Stanów
- Projekt architektury FSM (Finite State Machine) opartej o `switch-case` / `if-else` dla stanów: `CZUWANIE`, `UZBRAJANIE`, `UZBROJONY`, `ALARM`.
- Implementacja obsługi sygnałów wejściowych: odczyt czujnika PIR oraz przycisku funkcyjnego z debouncingiem programowym.
- Zaprogramowanie bezblokującego opóźnienia na wyjście (Exit Delay) opartego o `millis()`.
- Obsługa przejść i logiki awaryjnego anulowania uzbrajania oraz kasowania alarmu.

### Kacper Bednarz: Warstwa Sygnalizacji Wyjściowej, Testy i Dokumentacja
- Implementacja sterowników elementów wyjściowych: sygnalizacja świetlna (diody LED zielona/czerwona), akustyczna (generowanie tonów syreny na buzzerze) oraz tekstowa (sterowanie biblioteką `LiquidCrystal`).
- Opracowanie procedury testowej, zestawienie przypadków brzegowych i weryfikacja stabilności.
- Redagowanie dokumentacji technicznej, Karty Projektu oraz instrukcji pozwalającej na bezproblemowe odtworzenie projektu krok po kroku.

---

## 6. Zestawienie Komponentów

| Komponent | Symbol / Model | Ilość | Rola w układzie |
|:---|:---|:---:|:---|
| **Mikrokontroler** | Arduino UNO (ATmega328P) | 1 | Jednostka centralna przetwarzająca logikę alarmu |
| **Czujnik ruchu** | Cyfrowy czujnik PIR (np. HC-SR501) | 1 | Detekcja obecności intruza w chronionej strefie |
| **Przycisk funkcyjny** | Przełącznik monostabilny (Tact Switch) | 1 | Uzbrajanie, rozbrajanie oraz kasowanie alarmu |
| **Sygnalizator akustyczny** | Buzzer piezoelektryczny (AudioOut) | 1 | Dźwięk syreny alarmowej oraz potwierdzenia |
| **Wskaźnik LED zielony** | Dioda elektroluminescencyjna 5mm Zielona | 1 | Optyczna sygnalizacja stanu czuwania / uzbrajania |
| **Wskaźnik LED czerwony** | Dioda elektroluminescencyjna 5mm Czerwona | 1 | Optyczna sygnalizacja stanu uzbrojenia / alarmu |
| **Wyświetlacz alfanumeryczny** | LCD 16x2 (sterownik HD44780) | 1 | Prezentacja komunikatów tekstowych i odliczania |
| **Rezystory ograniczające** | 220 Ω / 0.25 W | 2 | Ograniczenie prądu płynącego przez diody LED |
| **Rezystor pull-down** | 10 kΩ / 0.25 W | 1 | Ustalenie poziomu niskiego (GND) na linii wyjściowej PIR |
