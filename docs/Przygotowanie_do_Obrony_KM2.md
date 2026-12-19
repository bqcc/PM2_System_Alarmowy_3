# Przewodnik Przygotowania do Obrony KM2

Niniejszy dokument zawiera kompletny plan obrony drugiego kamienia milowego (**KM2**) przed prowadzącym zajęcia: scenariusz demonstracji na żywo w SimulIDE, podział wypowiedzi na 3 osoby (Jakub Banasiewicz, Łukasz Bera, Kacper Bednarz) oraz zestaw pytań obronnych wraz z gotowymi, wzorcowymi odpowiedziami inżynierskimi.

---

## 1. Scenariusz Demonstracji na Żywo (Live Demo w SimulIDE)

Czas trwania prezentacji: **ok. 3–5 minut**. Jedna osoba operuje myszką w SimulIDE, a pozostałe komentują kolejne kroki.

### Krok 0: Przygotowanie (Przed wejściem prowadzącego)
1. Otwórz SimulIDE z wczytanym schematem: `simulation/system_alarmowy.sim1`.
2. Kliknij prawym przyciskiem myszy na Arduino $\rightarrow$ **Open Serial Monitor** (ustaw `9600 baud`), aby obok schematu było widać logi maszyny stanów.

### Krok 1: Włączenie zasilania i Stan CZUWANIE
- **Akcja**: Kliknij czerwony przycisk zasilania (**Power Circuit** / `F5`).
- **Co mówicie**: 
  > *"System uruchamia się ekranem powitalnym, po czym przechodzi w stan początkowy CZUWANIE. Zielona dioda świeci, sygnalizując stan rozbrojenia. Na wyświetlaczu LCD mamy informację 'STAN: CZUWANIE / System rozbroj.'."*
- **Akcja testowa**: Kliknij przycisk `PIR Ruch`.
- **Komentarz**:
  > *"W stanie czuwania sygnał z czujnika PIR jest ignorowany. Nawet jeśli czujnik wykryje ruch, alarm nie zostanie wywołany."*

### Krok 2: Procedura Uzbrajania (Exit Delay) i Anulowanie
- **Akcja**: Kliknij raz `Przycisk Uzbrojenia`.
- **Komentarz**:
  > *"Po wciśnięciu przycisku system przechodzi w stan UZBRAJANIE. Rozpoczyna się bezblokowe odliczanie 5 sekund czasu na wyjście z pomieszczenia. Dioda zielona pulsuje, a buzzer wydaje impuls dźwiękowy co 1 sekundę."*
- **Akcja testowa**: Wciśnij przycisk ponownie w 3. sekundzie.
- **Komentarz**:
  > *"Jeśli użytkownik zapomniał czegoś z pokoju, ponowne wciśnięcie przycisku natychmiast anuluje procedurę i cofa nas bezpiecznie do stanu CZUWANIE."*

### Krok 3: Prawidłowe Uzbrojenie (Stan UZBROJONY)
- **Akcja**: Wciśnij przycisk uzbrojenia ponownie i odczekaj 5 sekund.
- **Komentarz**:
  > *"Po upływie czasu wyjścia zielona dioda gaśnie, zapala się czerwona dioda LED, a na LCD pojawia się komunikat 'STAN: UZBROJONY / Monitorowanie...'. W tym stanie strefa jest pod pełnym nadzorem, a wejście czujnika PIR staje się aktywne."*

### Krok 4: Naruszenie Strefy i Wywołanie Alarmu (Stan ALARM)
- **Akcja**: Kliknij przycisk `PIR Ruch`.
- **Komentarz**:
  > *"W momencie pojawienia się sygnału HIGH z czujnika PIR system natychmiast wyzwala stan ALARM. Czerwona dioda LED miga z częstotliwością 5 Hz (co 200 ms), buzzer generuje dwutonową syrenę modulowaną naprzemiennie częstotliwościami 900 Hz i 1400 Hz, a LCD wyświetla ostrzeżenie o intruzie. W oknie Serial Monitora pojawia się wpis z logiem zdarzenia."*

### Krok 5: Skasowanie Alarmu i Rozbrojenie
- **Akcja**: Kliknij `Przycisk Uzbrojenia`.
- **Komentarz**:
  > *"Wciśnięcie przycisku autoryzowanego rozbrojenia natychmiast wycisza syrenę, gasi czerwoną diodę, zapala zieloną i przywraca układ do stanu CZUWANIE."*

---

## 2. Podział Ról na Obronie: Kto o Czym Mówi

### Jakub Banasiewicz (Elektronika, Schemat ideowy, Połączenia)
* **Co prezentuje**:
  - Schemat w SimulIDE, strukturę podłączeń oraz mapę pinów Arduino.
  - Wybór magistrali 4-bitowej dla LCD (D2–D5, D11, D12) w celu zaoszczędzenia pinów mikrokontrolera.
  - Konfigurację pinu przycisku: wykorzystanie wewnętrznego rezystora podciągającego `INPUT_PULLUP` (przycisk zwiera do GND – brak konieczności lutowania/dodawania zewnętrznego rezystora).
  - Obliczenia rezystorów dla diod LED (220 Ω, prąd ok. 13–14 mA, bezpieczny dla portów Atmega328P o limicie 40 mA).
  - Połączenie linii RW wyświetlacza LCD do masy GND (tryb zapisu).

### Łukasz Bera (Architektura Kodu, Maszyna Stanów, Wejścia)
* **Co prezentuje**:
  - Architekturę oprogramowania opartą o Maszynę Stanów (FSM) zrealizowaną w strukturze `switch-case` (`STAN_CZUWANIE`, `STAN_UZBRAJANIE`, `STAN_UZBROJONY`, `STAN_ALARM`).
  - Zastosowanie nieblokującego pomiaru czasu `millis()` zamiast funkcji `delay()`, co gwarantuje natychmiastową reakcję na przycisk i brak zawieszania pętli głównej.
  - Algorytm programowej eliminacji drgań styków (**Debouncing**) z detekcją zbocza opadającego (`HIGH` $\rightarrow$ `LOW`).
  - Logikę obsługi czujnika PIR (odczyt cyfrowy, aktywny tylko w stanie `STAN_UZBROJONY`).

### Kacper Bednarz (Peryferia Wyjściowe, Procedura Testowa, Diagnostyka)
* **Co prezentuje**:
  - Bezblokowe sterowanie wyjściami: modulację częstotliwości syreny na pinie D6 (`tone()`), pulsowanie diod oraz odświeżanie LCD.
  - Rozwiązanie problemu migotania ekranu LCD: ekran jest odświeżany wyłącznie przy zmianie stanu lub przy zmianie wartości sekundowej licznika.
  - Zestawienie macierzy 8 przypadków testowych (od TC-01 do TC-08) opisanych w instrukcji uruchomienia.
  - Komunikację diagnostyczną UART przez port szeregowy (`Serial.begin(9600)`).

---

## 3. Pytania Prowadzącego i Wzorcowe Odpowiedzi

### Pytanie 1: Dlaczego w kodzie nie ma funkcji `delay()`, tylko `millis()`?
> **Odpowiedź**: 
> *"Funkcja `delay()` jest blokująca – całkowicie zatrzymuje procesor na zadany czas. Gdybyśmy użyli `delay(5000)` do odliczenia czasu wyjścia, mikrokontroler nie byłby w stanie zareagować na wciśnięcie przycisku anulowania. Podobnie w stanie alarmu – `delay()` uniemożliwiłby natychmiastowe rozbrojenie syreny. Dzięki `millis()` pętla `loop()` wykonuje się setki razy na sekundę, a odmierzanie interwałów realizujemy przez porównanie różnicy czasu `(teraz - ostatniCzas >= INTERWAŁ)`."*

### Pytanie 2: Czym jest `INPUT_PULLUP` i dlaczego użyliście tego trybu dla przycisku?
> **Odpowiedź**: 
> *"W mikrokontrolerze ATmega328P każdy pin wejściowy posiada wbudowany, programowo dołączany rezystor podciągający do zasilania (o wartości ok. 20–50 kΩ). Dzięki `pinMode(pin, INPUT_PULLUP)` nie musimy montować zewnętrznego rezystora na płytce. W stanie spoczynku na pinie panuje stan wysoki (5V), a naciśnięcie przycisku zwiera pin bezpośrednio do masy (GND), wywołując stan niski (0V). Działa to w logice odwróconej."*

### Pytanie 3: Jak działa Wasz algorytm debouncingu (eliminacji drgań styków)?
> **Odpowiedź**: 
> *"Przycisk mechaniczny podczas zwierania generuje serię mikroskopijnych drgań i przeskoków napięcia trwających kilka milisekund, co mikrokontroler mógłby zinterpretować jako wielokrotne kliknięcie. Nasz algorytm sprawdza surowy stan pinu. Jeśli stan się zmienia, resetujemy licznik czasu. Dopiero gdy stan utrzyma się stabilnie przez czas dłuższy niż 50 ms (`DEBOUNCE_DELAY`), zmiana zostaje zaakceptowana. Dodatkowo rejestrujemy przejście z `HIGH` na `LOW` (zbocze opadające), co gwarantuje, że pojedyncze wciśnięcie generuje dokładnie jedno zdarzenie przełączenia stanu."*

### Pytanie 4: Dlaczego wyświetlacz LCD podłączony jest za pomocą 6 przewodów, a nie 10?
> **Odpowiedź**: 
> *"Sterownik HD44780 obsługuje dwa tryby magistrali danych: 8-bitowy oraz 4-bitowy. Zastosowaliśmy tryb 4-bitowy, w którym każdy bajt komendy lub znaku przesyłany jest jako dwie 4-bitowe połówki (tzw. nible) przez linie D4–D7. Oszczędza to 4 piny mikrokontrolera. Do tego dochodzą linie sterujące RS (Register Select) oraz E (Enable). Linia RW jest na stałe podłączona do masy GND, ponieważ system tylko zapisuje dane do wyświetlacza."*

### Pytanie 5: Co by się stało po 49 dniach ciągłej pracy z licznikiem `millis()` (tzw. overflow)?
> **Odpowiedź**: 
> *"Zmienna `unsigned long` w Arduino przepełnia się po ok. 49,7 dniach i zeruje do 0. Dzięki temu, że w warunkach używamy operacji odejmowania liczb bez znaku: `(unsigned long)(teraz - czasStartu) >= INTERWAŁ`, arytmetyka modulo dla typów bez znaku poprawnie oblicza różnicę czasu nawet w momencie przejścia przez zero, więc kod jest w 100% odporny na przepełnienie licznika `millis()`."*

### Pytanie 6: Jak w symulatorze SimulIDE zasymulowano czujnik PIR?
> **Odpowiedź**: 
> *"Fizyczny czujnik PIR (np. HC-SR501) posiada komparator i stopień wyjściowy wystawiający poziom logiczny 0V przy braku ruchu oraz 3.3V/5V w momencie detekcji podczerwieni. W SimulIDE zasymulowaliśmy to przyciskiem monostabilnym podłączonym do szyny zasilania 5V, z rezystorem ściągającym 10 kΩ (pull-down) do masy GND. W stanie spoczynku na wejściu D7 mamy pewne 0V, a naciśnięcie podaje 5V, co idealnie odwzorowuje wyjście cyfrowe fizycznego czujnika."*

### Pytanie 7: Jak uniknęliście migotania tekstu na wyświetlaczu LCD?
> **Odpowiedź**: 
> *"Częstym błędem jest wywoływanie `lcd.clear()` i `lcd.print()` w każdym obiegu pętli `loop()`. W naszym kodzie zawartość ekranu jest czyszczona i rysowana tylko w momencie fizycznej zmiany stanu w funkcji `zmienStan()`. Dodatkowo, podczas odliczania w stanie `UZBRAJANIE`, aktualizujemy tylko pole z liczbą sekund i robimy to wyłącznie wtedy, gdy wartość ta różni się od poprzedniej (`pozostaloSekund != ostatniaWartoscOdliczania`)."*

---

## 4. Kluczowe Miejsca w Kodzie (Gdzie pokazać palcem)

1. **Maszyna stanów**: funkcja `obsluzMaszyneStanow()` (linie ~130–185 w `src/system_alarmowy/system_alarmowy.ino`) – czysta konstrukcja `switch (stanAktualny)`.
2. **Debouncing**: funkcja `odczytajPrzyciskWcisniety()` (linie ~190–215).
3. **Bezblokowa syrena i odliczanie**: funkcja `zaktualizujWyjscia()` (linie ~265–320).
