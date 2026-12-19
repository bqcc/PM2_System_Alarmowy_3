<div class="strona-tytulowa">

# System alarmowy z czujnikiem ruchu PIR

<div class="podtytul">Dokumentacja techniczna – Kamień Milowy 3 (KM3)<br>logika czujnika PIR · procedura testowa · instrukcja odtworzenia</div>

| | |
|:---|:---|
| Przedmiot | Podstawy Mechatroniki / Systemy Mikroprocesorowe |
| Platforma | Arduino UNO (ATmega328P, 16 MHz) |
| Środowisko | SimulIDE, Arduino IDE 2.x / arduino-cli |
| Wersja firmware | KM3 – wersja finalna |
| Zespół | Jakub Banasiewicz, Łukasz Bera, Kacper Bednarz |
| Grupa | 3IZ11A |
| Repozytorium | github.com/Jacobinoo/PM2_System_Alarmowy |
| Data | grudzień 2026 |

</div>

<div class="spis">


## Spis treści

1. Cel i zakres dokumentu
2. Opis systemu i warstwa sprzętowa
3. Zmiany względem KM2 i poprawki wersji KM3
4. Architektura oprogramowania i maszyna stanów
5. Logika działania czujnika PIR
6. Sygnalizacja i interfejs użytkownika
7. Procedura testowa
8. Instrukcja odtworzenia projektu
9. Ograniczenia i kierunki rozwoju
10. Załączniki: parametry konfiguracyjne, struktura repozytorium

</div>

# 1. Cel i zakres dokumentu

Dokument opisuje finalną wersję (KM3) autonomicznego systemu alarmowego zbudowanego na Arduino UNO z cyfrowym czujnikiem ruchu PIR, wyświetlaczem LCD 16×2, dwiema diodami LED, buzzerem i przyciskiem funkcyjnym. Projekt jest uruchamiany i weryfikowany w symulatorze SimulIDE. Firmware działa też bez zmian na fizycznej płytce.

Wymagania kamienia milowego KM3 i miejsca, w których je zrealizowano:

| Wymaganie KM3 | Realizacja |
|:---|:---|
| Finalny kod źródłowy | `src/system_alarmowy_km3/system_alarmowy_km3.ino` + wsad `simulation/firmware_km3.hex` |
| Dokumentacja techniczna PDF | niniejszy dokument (`docs/KM3_Dokumentacja_Techniczna.pdf`, źródło `.md`) |
| Opisana logika działania czujnika PIR | rozdział 5 (zasada fizyczna, interfejs elektryczny, przetwarzanie programowe, przebiegi czasowe) |
| Procedura testowa | rozdział 7: 17 testów automatycznych (`tests/`) + ręczna procedura w SimulIDE z protokołem |
| Instrukcja odtworzenia projektu | rozdział 8 + skrypt `scripts/odtworz_projekt.sh` |

Podział pracy w zespole (zgodnie z Kartą Projektu):

| Członek zespołu | Zakres odpowiedzialności |
|:---|:---|
| Jakub Banasiewicz | schemat elektroniczny w SimulIDE (Arduino, PIR, przyciski, diody, buzzer, LCD), mapa pinów, weryfikacja połączeń, instrukcja uruchomienia KM2 |
| Łukasz Bera | architektura oprogramowania – maszyna stanów, obsługa wejść (czujnik PIR, przycisk), opóźnienia czasowe (czas na wyjście) |
| Kacper Bednarz | obsługa wyjść (LED, buzzer, LCD), procedura testowa, dokumentacja techniczna PDF i instrukcja odtworzenia projektu |

# 2. Opis systemu i warstwa sprzętowa

## 2.1. Funkcja systemu

System nadzoruje strefę za pomocą czujnika PIR. Użytkownik uzbraja go przyciskiem. Po upływie czasu na wyjście (*exit delay*) każdy wykryty ruch wywołuje alarm optyczny i akustyczny. Tym samym przyciskiem użytkownik anuluje uzbrajanie, rozbraja system i kasuje alarm. Stan pracy jest na bieżąco pokazywany na LCD oraz wysyłany do monitora portu szeregowego (UART 9600 bd).

## 2.2. Komponenty

| Komponent | Model / wartość | Rola |
|:---|:---|:---|
| Mikrokontroler | Arduino UNO (ATmega328P, 5 V, 16 MHz) | logika systemu |
| Czujnik ruchu | PIR HC-SR501 (w SimulIDE: przycisk + rezystor 10 kΩ) | detekcja intruza |
| Wyświetlacz | LCD 16×2, sterownik HD44780, tryb 4-bitowy | komunikaty, odliczanie, ikony |
| Przycisk | monostabilny, zwierany do GND (`INPUT_PULLUP`) | uzbrój / anuluj / rozbrój / kasuj |
| Diody LED | zielona i czerwona, rezystory 220 Ω | sygnalizacja stanu |
| Buzzer | piezo / AudioOut (SimulIDE) | tykanie, potwierdzenia, syrena |

## 2.3. Przypisanie pinów

| Pin | Element | Kierunek | Logika |
|:---:|:---|:---:|:---|
| D2–D5 | LCD D7, D6, D5, D4 | wyjście | magistrala 4-bitowa |
| D6 | buzzer | wyjście | `tone()` – Timer2 |
| D7 | PIR OUT | wejście | HIGH = ruch, pull-down 10 kΩ |
| D8 | przycisk | wejście | `INPUT_PULLUP`, LOW = wciśnięty |
| D9 | LED zielona | wyjście | HIGH = świeci |
| D10 | LED czerwona | wyjście | HIGH = świeci |
| D11 | LCD E | wyjście | strob |
| D12 | LCD RS | wyjście | wybór rejestru |
| D0/D1 | UART | – | monitor szeregowy 9600 bd |

Pełna specyfikacja elektryczna (obliczenia prądów LED, połączenia LCD) znajduje się w `docs/Mapa_Polaczen.md`. Schemat w SimulIDE jest identyczny dla KM2 i KM3. Pliki `.sim1` różnią się tylko nazwą wsadu (`firmware.hex` / `firmware_km3.hex`).

# 3. Zmiany względem KM2 i poprawki wersji KM3

## 3.1. Porównanie KM2 → KM3

| Obszar | KM2 | KM3 (finalna) |
|:---|:---|:---|
| Stany FSM | 4: CZUWANIE, UZBRAJANIE, UZBROJONY, ALARM | 6: dodane **KALIBRACJA** i **PAMIEC_ALARMU** |
| Start systemu | ekran powitalny z blokującym `delay(1000)` | bezblokowa kalibracja PIR 3 s z paskiem postępu na LCD |
| Wejście PIR | odczyt surowy, każdy impuls HIGH = alarm | **filtr zakłóceń 30 ms**, ignorowanie w fazie rozgrzewki |
| Czas trwania syreny | bez limitu (do ręcznego skasowania) | **limit 30 s**, potem cicha pamięć alarmu |
| Licznik zdarzeń | brak | numer alarmu w logu, licznik `xN` na LCD |
| Ikony LCD | brak | 3 znaki CGRAM: kłódka otwarta, kłódka zamknięta, dzwonek |
| Potwierdzenia dźwiękowe | tylko tykanie odliczania | 7 sekwencji (gotowość, start, anulowanie, uzbrojenie, rozbrojenie, skasowanie) odtwarzanych bezblokowo |
| Typy czasu | `unsigned long` | `uint32_t` (identyczny kod na AVR, jawna szerokość – testowalne na PC) |
| Miganie LED w alarmie | 200 ms | 180 ms; pamięć alarmu: 700 ms |
| Logi UART | „Stan zmieniony na: …” | `[FSM] …` (przyczyna) + `Stan -> …` (każde przejście) |
| Testy | 8 ręcznych scenariuszy (TC-01…TC-08) | **17 testów automatycznych** + ręczna procedura z protokołem |
| Zajętość pamięci | 6264 B Flash / 427 B RAM | 8110 B Flash (25 %) / 526 B RAM (25 %) |

## 3.2. Poprawki wprowadzone przy finalizacji KM3

Pierwsza wersja kodu KM3 (commit `86878a8`) została sprawdzona testami automatycznymi z rozdziału 7. Testy wykryły następujące błędy, które poprawiono w wersji finalnej:

| # | Problem w pierwszej wersji KM3 | Skutek | Poprawka | Test |
|:-:|:---|:---|:---|:---:|
| 1 | Sygnał dźwiękowy wywoływany **przed** `zmienStan()`, które na początku wykonuje `noTone()` | żadne z potwierdzeń dźwiękowych nie było słyszalne (ton kasowany po kilku µs) | najpierw `zmienStan()`, potem `odtworzSygnal()` | TC-01, 04–07, 10, 12 |
| 2 | Podwójny sygnał uzbrojenia realizowany przez `delay(60)` | blokowanie pętli głównej; drugi ton i tak kasowany | bezblokowy sekwencer tonów (`obsluzSygnalizator()`) | TC-06, TC-14 |
| 3 | Napis `[kłódka] STAN: UZBROJONY` ma 17 znaków | ostatnia litera „Y” poza ekranem 16 kolumn | `[kłódka] STAN:UZBROJONY` (16 znaków) | TC-06, TC-15 |
| 4 | Napis `[dzwonek] BYL ALARM! (x1)` ma 17 znaków | nawias zamykający poza ekranem | `[dzwonek] BYL ALARM x1` (≤16 znaków, licznik do 999) | TC-15 |
| 5 | Pasek kalibracji przerysowywany w każdym obiegu pętli | ok. 48 000 znaków wysłanych do LCD w 3 s; napis „Kalibracja PIR..” nadpisany natychmiast i niewidoczny | rysowanie tylko przy wydłużeniu paska (16 aktualizacji), napis w wierszu 0 | TC-01, TC-16 |
| 6 | Brak filtracji wejścia PIR | pojedyncza szpilka zakłócenia wyzwalała alarm | filtr czasowy `PIR_FILTR_MS = 30 ms` | TC-09 |
| 7 | Timery migania nie zerowane przy wejściu w stan | faza migania zależna od historii | zerowanie `ostatniCzasMigania` w `zmienStan()`, syrena startuje od razu | TC-08, TC-11 |

# 4. Architektura oprogramowania i maszyna stanów

## 4.1. Pętla główna

Program jest zbudowany jako **kooperacyjna, bezblokowa pętla** z trzema zadaniami wywoływanymi w każdym obiegu:

```cpp
void loop() {
    obsluzMaszyneStanow();  // wejścia (przycisk, PIR) i przejścia FSM
    zaktualizujWyjscia();   // miganie LED, odliczanie, syrena, pasek
    obsluzSygnalizator();   // krokowe odtwarzanie sekwencji tonów
}
```

Wszystkie odcinki czasu są mierzone jako różnica `teraz - czasStartu >= OKRES` na typach `uint32_t`. Arytmetyka modulo 2³² daje poprawny wynik także po przepełnieniu licznika `millis()` (po ok. 49,7 doby). Jedyne opóźnienie blokujące, `delay(50)`, jest wykonywane raz w `setup()`, żeby ustabilizować zasilanie HD44780.

| Funkcja | Odpowiedzialność |
|:---|:---|
| `setup()` | konfiguracja pinów, UART, LCD, wczytanie ikon CGRAM, wejście w KALIBRACJA |
| `obsluzMaszyneStanow()` | odczyt zdarzeń, warunki przejść, logi `[FSM]` |
| `sprawdzPrzyciskWcisniety()` | debouncing 50 ms, zwraca `true` raz na wciśnięcie (zbocze HIGH→LOW) |
| `wykryjRuchPIR()` | filtr czasowy wejścia PIR (rozdz. 5.5) |
| `zmienStan()` | jedyne miejsce zmiany stanu: akcje wejściowe (LED, LCD, start syreny), wyciszenie buzzera, zerowanie timerów |
| `zaktualizujWyjscia()` | działania ciągłe w stanie: pasek, odliczanie, miganie, modulacja syreny |
| `odtworzSygnal()` / `obsluzSygnalizator()` | bezblokowy sekwencer tonów (tablice `Ton {Hz, ms}`, 0 Hz = pauza) |
| `nazwaStanu()` | nazwy stanów do logów (teksty w pamięci Flash – `F()`) |

Wykorzystane zasoby mikrokontrolera: Timer0 (`millis()`), Timer2 (`tone()` na D6), USART0 (log 9600 bd).

## 4.2. Diagram maszyny stanów

<figure>
<img src="diagramy/maszyna_stanow.svg" alt="Diagram maszyny stanów" style="width:100%;height:auto">
<figcaption>Rys. 1. Maszyna stanów firmware KM3 (♪ – sygnał dźwiękowy odtwarzany po przejściu)</figcaption>
</figure>

## 4.3. Tabela przejść

| Stan bieżący | Zdarzenie / warunek | Akcja | Stan następny |
|:---|:---|:---|:---|
| (zasilanie) | `setup()` | konfiguracja, ikony CGRAM | KALIBRACJA |
| KALIBRACJA | czas w stanie ≥ 3000 ms | ♪ 1800 Hz / 100 ms | CZUWANIE |
| CZUWANIE | przycisk | ♪ 1000 Hz / 120 ms | UZBRAJANIE |
| UZBRAJANIE | przycisk | ♪ 400 Hz / 200 ms (anulowanie) | CZUWANIE |
| UZBRAJANIE | czas w stanie ≥ 5000 ms | ♪ 1200 Hz / 80 ms, pauza 60 ms, 1600 Hz / 120 ms | UZBROJONY |
| UZBROJONY | przycisk | ♪ 600 Hz / 150 ms (rozbrojenie) | CZUWANIE |
| UZBROJONY | PIR HIGH nieprzerwanie ≥ 30 ms | licznik zdarzeń +1, log, start syreny | ALARM |
| ALARM | przycisk | ♪ 500 Hz / 250 ms (skasowanie) | CZUWANIE |
| ALARM | czas w stanie ≥ 30 000 ms | syrena wyłączona | PAMIEC_ALARMU |
| PAMIEC_ALARMU | przycisk | ♪ 800 Hz / 100 ms | CZUWANIE |

Zdarzenia nieujęte w tabeli (np. ruch w CZUWANIU, przycisk w KALIBRACJI) są ignorowane. Przycisk ma pierwszeństwo przed PIR i przed upływem czasu, więc użytkownik zawsze może przerwać bieżącą operację.

# 5. Logika działania czujnika PIR

## 5.1. Zasada fizyczna

Czujnik PIR (*Passive InfraRed*) jest **pasywny**: niczego nie emituje, tylko mierzy promieniowanie podczerwone docierające z otoczenia. Ciało człowieka (ok. 37 °C ≈ 310 K) promieniuje najsilniej w okolicy 9–10 µm (prawo Wiena: λ_max ≈ 2898 µm·K / 310 K ≈ 9,4 µm).

- **Element piroelektryczny** wytwarza ładunek tylko przy **zmianie** padającego strumienia ciepła. Stała temperatura tła, nawet wysoka, nie daje sygnału.
- Element jest **podwójny i różnicowy**: dwie połówki są połączone przeciwsobnie. Równomierna zmiana (np. nagrzanie się pokoju) znosi się, a obiekt przechodzący przez pole widzenia oświetla połówki kolejno i daje dodatni, a potem ujemny impuls.
- **Soczewka Fresnela** dzieli pole widzenia na wiele wiązek (stref). Ruch poprzeczny do czujnika przecina kolejne strefy i generuje serię impulsów. Dlatego PIR najlepiej wykrywa ruch w poprzek pola, a najsłabiej ruch prosto na czujnik.
- Układ analogowy modułu (w HC-SR501 sterownik BISS0001) wzmacnia sygnał, porównuje go z progami i wystawia **cyfrowy** poziom na wyjściu OUT. Do mikrokontrolera trafia więc już gotowa informacja „jest ruch / nie ma ruchu”.

## 5.2. Moduł HC-SR501 – parametry istotne dla systemu

| Parametr | Typowa wartość | Znaczenie dla projektu |
|:---|:---|:---|
| Zasilanie | 4,5–20 V DC (zasilany z 5 V Arduino) | wspólna masa z Arduino |
| Wyjście OUT | HIGH ≈ 3,3 V, LOW ≈ 0 V | zgodność poziomów – rozdz. 5.3 |
| Czas podtrzymania Tx | od kilku sekund do kilku minut (potencjometr) | jak długo OUT pozostaje HIGH po wykryciu |
| Czas blokady | ok. 2,5 s | po opadnięciu OUT moduł przez chwilę nie reaguje |
| Tryb wyzwalania | zworka **H** (powtarzalny) / **L** (pojedynczy) | rys. 2 |
| Zasięg / kąt | do ok. 7 m (potencjometr czułości) / ok. 100–120° | ustawienie w pomieszczeniu |
| Czas inicjalizacji | do ok. 1 min po włączeniu zasilania | w tym czasie OUT może się samoczynnie przełączać → stan KALIBRACJA |

Wartości katalogowe różnią się nieznacznie w zależności od producenta modułu. W fizycznej instalacji należy je sprawdzić dla posiadanego egzemplarza.

<figure>
<img src="diagramy/przebiegi_hcsr501.svg" alt="Przebiegi wyjścia HC-SR501 w trybach H i L">
<figcaption>Rys. 2. Wyjście HC-SR501 w trybie H (podtrzymanie liczone od ostatniego ruchu) i L (impuls o stałej długości + blokada) oraz reakcja systemu w stanie UZBROJONY</figcaption>
</figure>

## 5.3. Interfejs elektryczny z Arduino

- **Zgodność poziomów logicznych.** ATmega328P zasilany napięciem 5 V uznaje wejście za wysokie od V_IH = 0,6 · V_CC = 3,0 V. Wyjście HC-SR501 (≈ 3,3 V) mieści się w tym zakresie z marginesem ok. 0,3 V. To wystarcza przy krótkich przewodach i wspólnej masie. Przy długiej linii warto dodać bufor (np. tranzystor lub bramkę 74HCT).
- **Rezystor ściągający 10 kΩ (pull-down)** na linii D7 wymusza stan LOW, gdy wyjście czujnika jest w stanie wysokiej impedancji lub odłączone. Pobiera przy tym tylko 5 V / 10 kΩ = 0,5 mA.
- **Wejście D7 bez przerwania.** Przerwania zewnętrzne INT0/INT1 są dostępne tylko na D2/D3, które zajmuje magistrala LCD. Odpytywanie (*polling*) w każdym obiegu pętli w zupełności wystarcza, bo obieg trwa znacznie krócej niż 30 ms okna filtru, a impulsy PIR trwają co najmniej setki milisekund.

**Model w SimulIDE.** Czujnik jest zastąpiony przyciskiem monostabilnym `PIR Ruch`, który podaje +5 V na węzeł D7 ściągnięty do masy rezystorem 10 kΩ. Wciśnięcie odpowiada wyjściu OUT = HIGH (ruch), zwolnienie odpowiada OUT = LOW. Czas trzymania przycisku odpowiada czasowi podtrzymania Tx.

## 5.4. Przetwarzanie sygnału PIR w oprogramowaniu – podsumowanie

Sygnał z D7 przechodzi przez cztery etapy:

1. **Faza rozgrzewki (stan KALIBRACJA)**: przez `PIR_WARMUP_MS` od włączenia zasilania wyjście czujnika jest ignorowane, bo może przełączać się samoczynnie. W symulacji jest to 3 s, w fizycznym układzie zalecane 60 s (rozdz. 8.7).
2. **Filtr czasowy** (`wykryjRuchPIR()`): ruch zostaje uznany dopiero wtedy, gdy stan HIGH utrzymuje się nieprzerwanie przez `PIR_FILTR_MS = 30 ms`.
3. **Bramkowanie stanem FSM**: przefiltrowany ruch wywołuje alarm wyłącznie w stanie UZBROJONY.
4. **Zatrzask alarmu**: po wejściu w ALARM stan wejścia PIR nie ma już znaczenia. Alarm trwa do skasowania przyciskiem albo do upływu 30 s (przejście do PAMIEC_ALARMU).

## 5.5. Filtr zakłóceń wejścia PIR

Długi przewód od czujnika działa jak antena. Zakłócenia indukowane przy przełączaniu obciążeń (silniki, przekaźniki, wyładowania) mogą dać na wejściu krótką szpilkę stanu HIGH. Prawdziwa detekcja HC-SR501 trwa co najmniej Tx, czyli sekundy. Filtr odrzuca więc każdy impuls krótszy niż 30 ms i praktycznie nie opóźnia reakcji na rzeczywisty ruch.

```cpp
bool wykryjRuchPIR() {
    uint32_t teraz = millis();
    if (digitalRead(PIN_PIR) == HIGH) {
        if (!pirStanWysoki) {                 // zbocze narastające
            pirStanWysoki = true;
            pirCzasNarastania = teraz;        // start pomiaru czasu trwania
        }
        return (teraz - pirCzasNarastania) >= PIR_FILTR_MS;
    }
    pirStanWysoki = false;                    // każdy powrót do LOW zeruje pomiar
    return false;
}
```

Funkcja jest wywoływana w każdym obiegu pętli, niezależnie od stanu FSM. Dzięki temu filtr ma zawsze aktualną historię sygnału, także w chwili przejścia UZBRAJANIE → UZBROJONY.

<figure>
<img src="diagramy/przebiegi_filtr_pir.svg" alt="Działanie filtru PIR">
<figcaption>Rys. 3. Szpilka 5 ms zostaje odrzucona; impuls trwający ponad 30 ms przełącza FSM w stan ALARM</figcaption>
</figure>

## 5.6. Reakcja na PIR w poszczególnych stanach

| Stan | Reakcja na PIR = HIGH | Uzasadnienie |
|:---|:---|:---|
| KALIBRACJA | ignorowany | wyjście czujnika niestabilne po włączeniu zasilania |
| CZUWANIE | ignorowany | system rozbrojony – domownicy poruszają się swobodnie |
| UZBRAJANIE | ignorowany | czas na opuszczenie strefy (*exit delay*) |
| UZBROJONY | **ALARM** po 30 ms | nadzór strefy |
| ALARM | bez znaczenia (zatrzask) | alarm nie gaśnie, gdy intruz znieruchomieje |
| PAMIEC_ALARMU | ignorowany | wymagane potwierdzenie użytkownika (decyzja projektowa – rozdz. 9) |

## 5.7. Wyzwalanie poziomem a czas wyjścia

Alarm jest wyzwalany **poziomem**, a nie zboczem. Jeśli w chwili zakończenia odliczania wyjście PIR nadal jest HIGH (użytkownik wciąż jest w strefie albo nie minął czas podtrzymania Tx), alarm włączy się po 30 ms od uzbrojenia. To zamierzone: system nie może „przegapić” intruza, który był w strefie już przed uzbrojeniem. Wynika z tego warunek konfiguracji:

> **EXIT_DELAY_MS > czas opuszczenia strefy + Tx czujnika.**
> W symulacji (5 s) należy zwolnić przycisk `PIR Ruch` przed końcem odliczania. W fizycznej instalacji ustaw Tx na minimum, zworkę w tryb H i zwiększ `EXIT_DELAY_MS` do 30–60 s.

## 5.8. Czas reakcji

Opóźnienie od pojawienia się stanu HIGH na D7 do uruchomienia syreny wynosi:

- 30 ms okna filtru,
- maksymalnie jeden obieg pętli: w stanie UZBROJONY bez zapisów do LCD to dziesiątki mikrosekund,
- ok. 2 ms na `lcd.clear()` w `zmienStan()` (syrena startuje przed zapisem tekstu na LCD).

Razem **ok. 32 ms**. Test TC-08 sprawdza kryterium ≤ 50 ms.

# 6. Sygnalizacja i interfejs użytkownika

## 6.1. Wyjścia w poszczególnych stanach

| Stan | LED zielona | LED czerwona | Buzzer | LCD wiersz 0 / wiersz 1 |
|:---|:---:|:---:|:---|:---|
| KALIBRACJA | OFF | OFF | cisza | `Kalibracja PIR..` / pasek `................` |
| CZUWANIE | ON | OFF | cisza | `🔓 STAN: CZUWANIE` / `System rozbroj.` |
| UZBRAJANIE | miga 500 ms | OFF | tyk 1400 Hz / 70 ms co 1 s | `UZBRAJANIE...` / `Wyjscie: 5s` → `1s` |
| UZBROJONY | OFF | ON | cisza | `🔒 STAN:UZBROJONY` / `Monitorowanie...` |
| ALARM | OFF | miga 180 ms | syrena 900 ↔ 1400 Hz co 250 ms | `🔔 ! ALARM ! 🔔` / `Wykryto intruza!` |
| PAMIEC_ALARMU | OFF | miga 700 ms | cisza | `🔔 BYL ALARM x1` / `Wcisnij przycisk` |

Symbole 🔓 🔒 🔔 oznaczają własne znaki zapisane w pamięci CGRAM wyświetlacza (5×8 pikseli). Każdy tekst mieści się w 16 kolumnach (sprawdza to TC-15). Ekran jest czyszczony i rysowany tylko przy zmianie stanu. W trakcie trwania stanu aktualizowane są wyłącznie zmieniające się pola (liczba sekund, długość paska), co eliminuje migotanie (TC-16).

## 6.2. Sekwencje dźwiękowe

Sygnały są zapisane jako tablice `Ton { częstotliwość [Hz], czas [ms] }` i odtwarzane przez bezblokowy sekwencer. Nowy sygnał przerywa poprzedni. `zmienStan()` zawsze wycisza buzzer, więc sygnał potwierdzenia jest uruchamiany **po** zmianie stanu.

| Sygnał | Sekwencja | Zdarzenie |
|:---|:---|:---|
| `SYG_GOTOWY` | 1800 Hz / 100 ms | koniec kalibracji |
| `SYG_START_UZBR` | 1000 Hz / 120 ms | start odliczania |
| `SYG_ANULOWANO` | 400 Hz / 200 ms | anulowanie uzbrajania |
| `SYG_UZBROJONY` | 1200 Hz / 80 ms, pauza 60 ms, 1600 Hz / 120 ms | system uzbrojony |
| `SYG_ROZBROJONY` | 600 Hz / 150 ms | rozbrojenie |
| `SYG_ALARM_SKASOW` | 500 Hz / 250 ms | skasowanie alarmu |
| `SYG_PAMIEC_SKASOW` | 800 Hz / 100 ms | skasowanie pamięci alarmu |

## 6.3. Log diagnostyczny (UART 9600 bd)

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

# 7. Procedura testowa

## 7.1. Strategia

Weryfikacja odbywa się na trzech poziomach:

1. **Testy automatyczne na PC** (`tests/`): ten sam plik `.ino` jest kompilowany kompilatorem g++ razem z makietą (*mock*) rdzenia Arduino. Makieta symuluje upływ czasu (krok 1 ms), poziomy na pinach D7/D8, zapisuje stan diod, każdy wydany dźwięk (częstotliwość, początek, koniec) i zawartość pamięci DDRAM wyświetlacza HD44780. Każdy test działa w osobnym procesie, czyli zaczyna jak po świeżym włączeniu zasilania. 17 przypadków przechodzi w ok. 1 s, więc testy można powtarzać po każdej zmianie kodu.
2. **Test akceptacyjny w SimulIDE**: ręczna procedura z protokołem (rozdz. 7.4), wykonywana na rzeczywistym wsadzie `.hex` i schemacie `.sim1`.
3. **Test dymny wsadu w emulatorze AVR** (opcjonalnie, simavr): potwierdza, że skompilowany plik binarny uruchamia się na modelu ATmega328P i wysyła poprawny log startowy.

## 7.2. Uruchomienie testów automatycznych

Wymagania: system zgodny z POSIX (Linux, macOS lub WSL na Windows), `g++` z obsługą C++17 i `make`.

```bash
make -C tests            # kompilacja i wszystkie testy
make -C tests TC=TC-09   # pojedynczy przypadek
make -C tests test-v1    # te same testy na pierwszej wersji KM3 (oczekiwane 12 FAIL)
```

Oczekiwany wynik:

```text
Testy firmware: ../src/system_alarmowy_km3/system_alarmowy_km3.ino

  [ OK ] TC-01  Kalibracja PIR po wlaczeniu zasilania
  [ OK ] TC-02  Ruch i przycisk ignorowane w kalibracji
  ...
  [ OK ] TC-17  Odpornosc na przepelnienie millis()

Wynik: 17 zaliczonych, 0 niezaliczonych
```

Szczegółowa instrukcja dla macOS (instalacja narzędzi, kompilacja, pokaz testów) znajduje się w pliku `docs/Instrukcja_macOS.md`.

Przy niepowodzeniu program wypisuje niespełnione kryterium, numer linii testu oraz aktualną zawartość LCD i kończy się kodem ≠ 0, więc nadaje się też do automatycznej integracji (CI).

## 7.3. Przypadki testowe i wyniki

Kolumna „KM3 v1” podaje wynik pierwszej wersji kodu KM3 (commit `86878a8`), kolumna „KM3 final” wynik wersji finalnej.

| ID | Cel testu | Wymuszenie | Kryterium akceptacji | KM3 v1 | KM3 final |
|:---|:---|:---|:---|:---:|:---:|
| TC‑01 | Kalibracja PIR | włączenie zasilania | przez 3 s stan KALIBRACJA, LED OFF, napis i pasek na LCD; po 3000–3100 ms CZUWANIE; ton 1800 Hz słyszalny ≥ 90 ms | <span class="fail">FAIL</span> | <span class="ok">OK</span> |
| TC‑02 | Odporność kalibracji | ruch 500 ms + przycisk w trakcie kalibracji | brak reakcji; po kalibracji CZUWANIE | <span class="ok">OK</span> | <span class="ok">OK</span> |
| TC‑03 | PIR w CZUWANIU | ruch 2 s | stan bez zmian, buzzer milczy | <span class="ok">OK</span> | <span class="ok">OK</span> |
| TC‑04 | Uzbrajanie | przycisk | UZBRAJANIE; ton 1000 Hz ≥ 100 ms; LCD odlicza 5…2 s; zielona LED miga co 500 ms; ≥ 3 tyknięcia 1400 Hz | <span class="fail">FAIL</span> | <span class="ok">OK</span> |
| TC‑05 | Anulowanie uzbrajania | przycisk po 1,5 s odliczania | CZUWANIE; ton 400 Hz ≥ 150 ms; brak uzbrojenia w ciągu 6 s | <span class="fail">FAIL</span> | <span class="ok">OK</span> |
| TC‑06 | Uzbrojenie | odczekanie 5 s | UZBROJONY ok. 5 s po wciśnięciu przycisku; tony 1200 i 1600 Hz; czerwona ON; pełny napis UZBROJONY | <span class="fail">FAIL</span> | <span class="ok">OK</span> |
| TC‑07 | Rozbrojenie | przycisk w UZBROJONY | CZUWANIE; ton 600 Hz ≥ 120 ms | <span class="fail">FAIL</span> | <span class="ok">OK</span> |
| TC‑08 | Wykrycie ruchu | PIR = HIGH w UZBROJONY | ALARM w ≤ 50 ms; syrena 900/1400 Hz bez przerw; czerwona LED miga co ~180 ms; LCD „ALARM / Wykryto intruza!”; log „nr: 1” | <span class="ok">OK</span> | <span class="ok">OK</span> |
| TC‑09 | Filtr PIR | impulsy 5 ms, 15 ms, 80 ms | 5 ms i 15 ms – brak alarmu; 80 ms – ALARM | <span class="fail">FAIL</span> | <span class="ok">OK</span> |
| TC‑10 | Skasowanie alarmu | przycisk w ALARM | CZUWANIE; ton 500 Hz ≥ 200 ms; syrena wyłączona | <span class="fail">FAIL</span> | <span class="ok">OK</span> |
| TC‑11 | Limit syreny | brak reakcji przez 30 s | PAMIEC_ALARMU po 29,9–30,1 s; cisza; LCD „BYL ALARM x1”; czerwona miga co ~700 ms | <span class="ok">OK</span> | <span class="ok">OK</span> |
| TC‑12 | Pamięć i licznik | przycisk w PAMIEC_ALARMU, drugi alarm | CZUWANIE; ton 800 Hz; po drugim alarmie „x2” | <span class="fail">FAIL</span> | <span class="ok">OK</span> |
| TC‑13 | Debouncing | 20 ms drgań styków przy wciśnięciu i zwolnieniu | dokładnie jedno zdarzenie (UZBRAJANIE) | <span class="ok">OK</span> | <span class="ok">OK</span> |
| TC‑14 | Bezblokowość | pełny scenariusz | zero wywołań `delay()` po `setup()` | <span class="fail">FAIL</span> | <span class="ok">OK</span> |
| TC‑15 | Teksty LCD | pełny scenariusz do PAMIEC_ALARMU | zero znaków zapisanych za kolumną 16 | <span class="fail">FAIL</span> | <span class="ok">OK</span> |
| TC‑16 | Brak migotania LCD | kalibracja + 5 s CZUWANIA | ≤ 300 znaków w czasie kalibracji; 0 zapisów w spoczynku | <span class="fail">FAIL</span> | <span class="ok">OK</span> |
| TC‑17 | Przepełnienie `millis()` | licznik przekręca się podczas odliczania | uzbrojenie po 5 s; alarm działa | n/d\* | <span class="ok">OK</span> |

\* Na mikrokontrolerze AVR `unsigned long` ma 32 bity i pierwsza wersja kodu była odporna na przepełnienie. Na komputerze PC `unsigned long` ma 64 bity, więc testu nie da się wiarygodnie wykonać dla starych typów. Wersja finalna używa `uint32_t`, który ma 32 bity na obu platformach.

## 7.4. Procedura akceptacyjna w SimulIDE (protokół)

Przygotowanie: otwórz `simulation/system_alarmowy_km3.sim1`, kliknij prawym przyciskiem na Arduino Uno → *Open Serial Monitor* (9600 bd), włącz zasilanie (**F5**). „Przycisk” oznacza `Przycisk Uzbrojenia`, „PIR” oznacza przycisk `PIR Ruch`.

| Krok | Akcja | Oczekiwany rezultat | Pow. TC | Wynik |
|:---:|:---|:---|:---:|:---:|
| A-01 | włącz zasilanie (F5) | „Kalibracja PIR..”, pasek kropek rośnie przez 3 s, obie LED zgaszone; potem krótki sygnał, zielona LED, „STAN: CZUWANIE” | TC-01 | ☐ |
| A-02 | wyłącz i ponownie włącz zasilanie (F5), w czasie kalibracji kliknij PIR i przycisk | brak reakcji, po 3 s CZUWANIE | TC-02 | ☐ |
| A-03 | w CZUWANIU kliknij PIR | brak reakcji | TC-03 | ☐ |
| A-04 | kliknij przycisk | sygnał startu, „UZBRAJANIE... / Wyjscie: 5s”, odliczanie, pulsowanie zielonej LED, tykanie | TC-04 | ☐ |
| A-05 | w trakcie odliczania kliknij przycisk | niski sygnał anulowania, powrót do CZUWANIA | TC-05 | ☐ |
| A-06 | kliknij przycisk i odczekaj 5 s | podwójny sygnał, czerwona LED, „STAN:UZBROJONY / Monitorowanie...” | TC-06 | ☐ |
| A-07 | kliknij przycisk | sygnał rozbrojenia, CZUWANIE | TC-07 | ☐ |
| A-08 | uzbrój ponownie (A-06) i kliknij PIR | natychmiast: syrena dwutonowa, szybkie miganie czerwonej LED, „! ALARM ! / Wykryto intruza!”, log „nr: 1” | TC-08 | ☐ |
| A-09 | kliknij przycisk | syrena cichnie, sygnał skasowania, CZUWANIE | TC-10 | ☐ |
| A-10 | uzbrój, wywołaj alarm i odczekaj 30 s | syrena cichnie sama, „BYL ALARM x2 / Wcisnij przycisk”, czerwona LED wolno miga | TC-11, TC-12 | ☐ |
| A-11 | kliknij przycisk | sygnał, CZUWANIE | TC-12 | ☐ |
| A-12 | przez cały test obserwuj LCD | brak migotania, żaden napis nie jest obcięty | TC-15, TC-16 | ☐ |

Test filtru PIR (TC-09) i debouncingu (TC-13) wymaga impulsów krótszych niż czas kliknięcia myszą, dlatego jest weryfikowany wyłącznie automatycznie.

Protokół: data ______ · wersja SimulIDE ______ · wykonał ______ · wynik ogólny: ☐ pozytywny ☐ negatywny

## 7.5. Test dymny wsadu w emulatorze AVR (opcjonalny)

```bash
simavr -m atmega328p -f 16000000 simulation/build_km3/system_alarmowy_km3.ino.elf
```

Oczekiwany log UART: nagłówek „WERSJA FINALNA KM3”, `Stan -> KALIBRACJA`, po ok. 3 s `[FSM] Kalibracja PIR zakonczona...` i `Stan -> CZUWANIE`. Wynik dla wersji finalnej: **pozytywny**.

## 7.6. Testy na fizycznym sprzęcie (zalecane przy budowie układu)

| Test | Sposób | Kryterium |
|:---|:---|:---|
| Rozgrzewka PIR | włącz zasilanie, nie ruszaj się | brak alarmu po uzbrojeniu przez pierwszą minutę (przy `PIR_WARMUP_MS = 60000`) |
| Zasięg i kąt | przejdź w poprzek strefy w odległości 1, 3, 5 m | alarm przy każdym przejściu w zadanym zasięgu |
| Ruch promieniowy | idź wprost na czujnik | wykrycie (zwykle z mniejszej odległości niż ruch poprzeczny) |
| Fałszywe alarmy | system uzbrojony przez 1 h w pustym pomieszczeniu | 0 alarmów |
| Czas wyjścia | uzbrój i wyjdź normalnym krokiem | brak alarmu po uzbrojeniu |

# 8. Instrukcja odtworzenia projektu

## 8.1. Wymagane oprogramowanie

| Narzędzie | Wersja | Zastosowanie |
|:---|:---|:---|
| Git | dowolna | pobranie repozytorium |
| arduino-cli **lub** Arduino IDE 2.x | arduino-cli ≥ 1.0 (IDE 2.x zawiera arduino-cli) | kompilacja |
| Rdzeń Arduino AVR | **arduino:avr 1.8.8** (avr-gcc 7.3.0) | kompilator i biblioteki płytki UNO |
| Biblioteka LiquidCrystal | 1.0.7 | sterownik HD44780 |
| SimulIDE | ≥ 1.0.0 | symulacja układu |
| g++ (C++17) i make | dowolna aktualna | testy automatyczne (Linux, macOS, WSL) |
| simavr | opcjonalnie | test dymny wsadu |
| pandoc, Node.js + Playwright | opcjonalnie | ponowne wygenerowanie tego PDF |

## 8.2. Krok 1 – pobranie projektu

```bash
git clone https://github.com/Jacobinoo/PM2_System_Alarmowy.git
cd PM2_System_Alarmowy
```

## 8.3. Krok 2 – instalacja narzędzi Arduino

```bash
# Linux / macOS (instalator oficjalny) albo: brew install arduino-cli
curl -fsSL https://raw.githubusercontent.com/arduino/arduino-cli/master/install.sh | sh

arduino-cli core update-index
arduino-cli core install arduino:avr@1.8.8
arduino-cli lib install "LiquidCrystal@1.0.7"
```

Na Windows pobierz arduino-cli ze strony projektu (archiwum `.zip`) albo użyj arduino-cli dołączonego do Arduino IDE 2.x. Pozostałe polecenia są takie same (PowerShell). Na macOS arduino-cli z Arduino IDE znajduje się w `/Applications/Arduino IDE.app/Contents/Resources/app/lib/backend/resources/arduino-cli`.

## 8.4. Krok 3 – kompilacja firmware

```bash
arduino-cli compile --fqbn arduino:avr:uno src/system_alarmowy_km3 \
    --output-dir simulation/build_km3
cp simulation/build_km3/system_alarmowy_km3.ino.hex simulation/firmware_km3.hex
```

Oczekiwany komunikat: `Sketch uses 8110 bytes (25%) ... Global variables use 526 bytes (25%)`.

Alternatywnie w Arduino IDE: *Plik → Otwórz* `src/system_alarmowy_km3/system_alarmowy_km3.ino`, *Narzędzia → Płytka → Arduino Uno*, *Szkic → Eksportuj skompilowany program binarny*. Plik `.hex` (bez bootloadera) skopiuj do `simulation/firmware_km3.hex`.

**Weryfikacja powtarzalności.** Ten sam kod skompilowany z rdzeniem arduino:avr 1.8.8 daje plik identyczny bajt w bajt (sprawdzono dla KM2 i KM3):

| Plik | SHA-256 |
|:---|:---|
| `simulation/firmware.hex` (KM2) | `6596178febb6688485f18baa693071306f98538cf6067b0c5e879d3508ccf61b` |
| `simulation/firmware_km3.hex` (KM3 final) | `d7fd2392d752d12ad6806cbc64bd0f1f60808fdf35762cd957636a2faad7ce9c` |

```bash
sha256sum simulation/*.hex          # Linux / WSL
shasum -a 256 simulation/*.hex      # macOS
```

**Wariant automatyczny.** Kroki 2–5 (bez instalacji samego arduino-cli) wykonuje skrypt:

```bash
./scripts/odtworz_projekt.sh
# lub ze wskazaniem arduino-cli z Arduino IDE:
ARDUINO_CLI="/sciezka/do/arduino-cli" ./scripts/odtworz_projekt.sh
```

## 8.5. Krok 4 – testy automatyczne

```bash
make -C tests
```

Wynik musi brzmieć `17 zaliczonych, 0 niezaliczonych` (rozdz. 7.2).

## 8.6. Krok 5 – uruchomienie w SimulIDE

1. Uruchom SimulIDE i otwórz (*Open Circuit*, Ctrl/Cmd + O) plik `simulation/system_alarmowy_km3.sim1`.
2. Schemat wskazuje wsad ścieżką względną (`Program="firmware_km3.hex"`), dlatego plik `.hex` musi leżeć w tym samym katalogu co `.sim1`.
3. Włącz zasilanie (**Power Circuit** / F5). Jeśli wsad nie załadował się automatycznie: prawy przycisk na Arduino Uno → *Load firmware* → `simulation/firmware_km3.hex`.
4. Wykonaj procedurę akceptacyjną z rozdz. 7.4.

Gdyby trzeba było odtworzyć schemat od zera, połączenia są następujące (wartości jak w pliku `.sim1`):

| Element SimulIDE | Właściwości | Połączenia |
|:---|:---|:---|
| Arduino Uno | 16 MHz, Program = `firmware_km3.hex` | – |
| Hd44780 (16×2) | Rows 2, Cols 16 | RS→D12, E→D11, D4→D5, D5→D4, D6→D3, D7→D2, RW→GND |
| AudioOut | Buzzer = true, 16 Ω | + → D6, − → GND |
| Led (zielona) | Grounded, 220 Ω, próg 2,1 V | anoda → D9 |
| Led (czerwona) | Grounded, 220 Ω, próg 1,9 V | anoda → D10 |
| Push `Przycisk Uzbrojenia` | NO | D8 ↔ GND |
| Push `PIR Ruch` + Rail 5 V + Resistor 10 kΩ | NO | 5 V → przycisk → węzeł D7; węzeł D7 → 10 kΩ → GND |

## 8.7. Krok 6 (opcjonalny) – budowa fizyczna

1. Połącz elementy według tabeli z rozdz. 2.3 i `docs/Mapa_Polaczen.md`. Diody przez rezystory 220 Ω do GND. Kontrast LCD (V0) przez potencjometr 10 kΩ. Podświetlenie A przez 220 Ω do 5 V, K do GND. RW do GND.
2. HC-SR501: VCC → 5 V, GND → GND, OUT → D7 (rezystor 10 kΩ do GND może pozostać). Zworka w pozycji **H**, potencjometr czasu Tx na minimum, czułość według pomieszczenia.
3. W kodzie zmień parametry na wartości dla rzeczywistego czujnika:
   ```cpp
   const uint32_t PIR_WARMUP_MS = 60000; // pełna stabilizacja HC-SR501
   const uint32_t EXIT_DELAY_MS = 30000; // realny czas na wyjście (> Tx + przejście)
   ```
4. Wgraj program: `arduino-cli upload -p <port> --fqbn arduino:avr:uno src/system_alarmowy_km3` (port np. `/dev/ttyACM0`, `/dev/cu.usbmodem*`, `COM3`). Możesz też użyć przycisku *Wgraj* w Arduino IDE.
5. Wykonaj testy z rozdz. 7.6.

## 8.8. Lista kontrolna odtworzenia

- ☐ Repozytorium pobrane, `arduino-cli core list` pokazuje `arduino:avr 1.8.8`
- ☐ Kompilacja KM3 bez ostrzeżeń, 8110 B Flash / 526 B RAM
- ☐ Suma SHA-256 `firmware_km3.hex` zgodna z tabelą w rozdz. 8.4
- ☐ `make -C tests` → 17 / 17 zaliczonych
- ☐ SimulIDE: procedura A-01…A-12 wykonana, protokół podpisany

## 8.9. Rozwiązywanie problemów

| Objaw | Przyczyna / rozwiązanie |
|:---|:---|
| LCD pusty w SimulIDE | symulacja nie jest włączona (F5); sprawdź, czy RW jest połączone z GND, a wsad wczytany |
| Brak dźwięku | `AudioOut` musi mieć `Buzzer = true`; sprawdź głośność systemu |
| Inny skrót SHA-256 | inna wersja rdzenia AVR / kompilatora – zainstaluj `arduino:avr@1.8.8` |
| `LiquidCrystal.h: No such file` | `arduino-cli lib install "LiquidCrystal@1.0.7"` |
| Alarm zaraz po uzbrojeniu | wejście PIR było HIGH na końcu odliczania (rozdz. 5.7) – zwolnij PIR / skróć Tx / wydłuż `EXIT_DELAY_MS` |
| Fałszywe alarmy na sprzęcie | za krótka rozgrzewka (ustaw 60 s), źródła ciepła w polu widzenia (grzejnik, słońce), za wysoka czułość |
| Testy nie kompilują się na Windows | uruchom je w WSL (wymagany system POSIX – `fork()`) |

# 9. Ograniczenia i kierunki rozwoju

- **Brak detekcji sabotażu.** Przy rezystorze pull-down przecięcie przewodu PIR daje stan LOW, czyli „brak ruchu”. Profesjonalne centrale stosują linie parametryczne (EOL, np. 2 × rezystor) i rozpoznają przecięcie oraz zwarcie.
- **Jeden przycisk zamiast kodu PIN.** Każdy może rozbroić system. Rozszerzenie: klawiatura matrycowa 4×4 i weryfikacja kodu.
- **Brak opóźnienia wejścia (*entry delay*).** Alarm włącza się natychmiast, więc domownik musi rozbroić system spoza strefy. Rozszerzenie: stan WEJŚCIE z odliczaniem przed alarmem.
- **PAMIEC_ALARMU nie nadzoruje strefy.** Po wyciszeniu syreny system czeka na potwierdzenie użytkownika. Rozszerzenie: automatyczne ponowne uzbrojenie po wyciszeniu.
- **Ustawienia w kodzie.** Czasy są stałymi kompilacji. Rozszerzenie: menu konfiguracji i zapis w EEPROM.
- **Logowanie UART przy 9600 bd** może na kilka milisekund wstrzymać pętlę, gdy jednorazowo trzeba wysłać więcej niż 64 bajty (bufor nadawczy). Dzieje się to tylko przy zmianie stanu i nie wpływa na kryteria testów.

# 10. Załączniki

## 10.1. Parametry konfiguracyjne firmware

| Stała | Wartość | Opis |
|:---|:---:|:---|
| `PIR_WARMUP_MS` | 3000 ms | czas kalibracji PIR (na sprzęcie: 60000) |
| `PIR_FILTR_MS` | 30 ms | minimalny czas HIGH uznawany za ruch |
| `EXIT_DELAY_MS` | 5000 ms | czas na opuszczenie strefy |
| `ALARM_TIMEOUT_MS` | 30000 ms | maksymalny czas pracy syreny |
| `DEBOUNCE_DELAY` | 50 ms | filtr drgań styków przycisku |
| `ALARM_BLINK_MS` | 180 ms | półokres migania LED w ALARM |
| `ARMING_BLINK_MS` | 500 ms | półokres migania LED w UZBRAJANIE |
| `MEMORY_BLINK_MS` | 700 ms | półokres migania LED w PAMIEC_ALARMU |
| `SIREN_STEP_MS` | 250 ms | okres przełączania tonów syreny |
| `SIREN_TONE_LOW/HIGH` | 900 / 1400 Hz | tony syreny |
| `TICK_TONE`, `TICK_TIME_MS` | 1400 Hz, 70 ms | tykanie odliczania |

## 10.2. Struktura repozytorium

```text
PM2_System_Alarmowy/
├── src/
│   ├── system_alarmowy/system_alarmowy.ino          # kod KM2 (archiwalny)
│   └── system_alarmowy_km3/system_alarmowy_km3.ino  # kod KM3 – wersja finalna
├── simulation/
│   ├── system_alarmowy.sim1 / firmware.hex          # schemat + wsad KM2
│   └── system_alarmowy_km3.sim1 / firmware_km3.hex  # schemat + wsad KM3
├── tests/
│   ├── test_km3.cpp                                 # 17 przypadków testowych
│   ├── mock/                                        # makieta Arduino, LCD, tone()
│   └── Makefile
├── scripts/
│   ├── odtworz_projekt.sh                           # instalacja, kompilacja, testy, SHA-256
│   └── generuj_pdf.sh                               # Markdown -> PDF
└── docs/
    ├── KM3_Dokumentacja_Techniczna.pdf / .md        # ten dokument
    ├── diagramy/                                    # źródła rysunków (.dot, .py) i SVG
    ├── Karta_Projektu_KM1.md, Mapa_Polaczen.md
    ├── Instrukcja_Uruchomienia.md, Instrukcja_Uruchomienia_KM2.md
    └── Przygotowanie_do_Obrony_KM2.md
```
