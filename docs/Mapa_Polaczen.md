# Mapa Połączeń Elektrycznych i Przypisanie Pinów Arduino UNO

Niniejszy dokument przedstawia szczegółową specyfikację fizycznych połączeń między mikrokontrolerem **Arduino UNO** (ATmega328P) a peryferiami wejściowymi i wyjściowymi.

---

## 1. Tabela Przypisania Pinów (Pinout)

| Pin Arduino | Etykieta komponentu | Typ sygnału | Kierunek | Logika sygnału | Opis funkcjonalny |
|:---:|:---|:---:|:---:|:---|:---|
| **D0** | `RX` | Cyfrowy | Wejście | UART TTL | Wolny pin – magistrala szeregowa UART |
| **D1** | `TX` | Cyfrowy | Wyjście | UART TTL | Wolny pin – monitor szeregowy Serial (9600 baud) |
| **D2** | `LCD D7` | Cyfrowy | Wyjście | 5V CMOS | Linia danych DB7 wyświetlacza HD44780 |
| **D3** | `LCD D6` | Cyfrowy | Wyjście | 5V CMOS | Linia danych DB6 wyświetlacza HD44780 |
| **D4** | `LCD D5` | Cyfrowy | Wyjście | 5V CMOS | Linia danych DB5 wyświetlacza HD44780 |
| **D5** | `LCD D4` | Cyfrowy | Wyjście | 5V CMOS | Linia danych DB4 wyświetlacza HD44780 |
| **D6** | `BUZZER` | Cyfrowy / PWM | Wyjście | HIGH / Tony AC | Sterowanie przetwornikiem piezo / buzzerem |
| **D7** | `PIR_OUT` | Cyfrowy | Wejście | HIGH = ruch (5V), LOW = brak | Cyfrowe wejście sygnału z czujnika ruchu PIR |
| **D8** | `BTN_ARM` | Cyfrowy | Wejście | `INPUT_PULLUP` (LOW = wciśnięty) | Przycisk uzbrajania / rozbrajania / kasowania alarmu |
| **D9** | `LED_GREEN` | Cyfrowy | Wyjście | HIGH = włączona | Dioda LED zielona (stan CZUWANIE / UZBRAJANIE) |
| **D10** | `LED_RED` | Cyfrowy | Wyjście | HIGH = włączona | Dioda LED czerwona (stan UZBROJONY / ALARM) |
| **D11** | `LCD EN` | Cyfrowy | Wyjście | 5V CMOS | Linia strobująca Enable (E) wyświetlacza LCD |
| **D12** | `LCD RS` | Cyfrowy | Wyjście | 5V CMOS | Linia wyboru rejestru Register Select (RS) |
| **D13** | `SCK / LED` | Cyfrowy | Wyjście | Wbudowana LED | Niewykorzystany / rezerwa |
| **5V** | `VCC` | Zasilanie | Wyjście | +5.0 V DC | Zasilanie szyny dodatniej wyświetlacza LCD i PIR |
| **GND** | `GND` | Zasilanie | - | 0.0 V | Wspólna masa układu (katody LED, LCD, przycisk) |

---

## 2. Szczegółowy Opis Połączeń Peryferyjnych

### 2.1. Wyświetlacz alfanumeryczny LCD 16x2 (HD44780)
Wyświetlacz pracuje w trybie 4-bitowym, co pozwala na zaoszczędzenie 4 linii GPIO mikrokontrolera przy zachowaniu pełnej funkcjonalności biblioteki `LiquidCrystal`.

- **VSS (Pin 1)**: Masa układu (GND)
- **VDD (Pin 2)**: Zasilanie +5V
- **V0 (Pin 3 - Kontrast)**: Połączone bezpośrednio do masy (GND) lub potencjometru montażowego 10 kΩ (w SimulIDE zwarcie do GND zapewnia wyraźny kontrast).
- **RS (Pin 4)**: Połączony z pinem **D12** Arduino.
- **RW (Pin 5 - Odczyt/Zapis)**: Połączony do masy (GND) – tryb tylko do zapisu (Write-only).
- **E (Pin 6 - Strob)**: Połączony z pinem **D11** Arduino.
- **D0 - D3 (Piny 7–10)**: Niepodłączone (wolne w trybie 4-bitowym).
- **D4 (Pin 11)**: Połączony z pinem **D5** Arduino.
- **D5 (Pin 12)**: Połączony z pinem **D4** Arduino.
- **D6 (Pin 13)**: Połączony z pinem **D3** Arduino.
- **D7 (Pin 14)**: Połączony z pinem **D2** Arduino.
- **A / K (Piny 15, 16 - Podświetlenie)**: Zasilanie podświetlenia LED (opcjonalnie: A do 5V przez 220 Ω, K do GND).

### 2.2. Przycisk Funkcyjny (Uzbrajanie / Rozbrajanie)
- Wykorzystuje wewnętrzny rezystor podciągający mikrokontrolera (`pinMode(PIN_BUTTON, INPUT_PULLUP)`):
  - Pierwszy styk przycisku podłączony jest do pinu **D8** Arduino.
  - Drugi styk przycisku podłączony jest bezpośrednio do masy **GND**.
  - W stanie spoczynku na pinie D8 panuje stan wysoki (`HIGH`, 5V).
  - Wciśnięcie przycisku zwiera styk do masy, wymuszając stan niski (`LOW`, 0V).
  - Takie rozwiązanie upraszcza układ, eliminując konieczność stosowania zewnętrznego rezystora podciągającego.

### 2.3. Cyfrowy Czujnik Ruchu PIR (HC-SR501)
- **VCC**: Podłączone do szyny +5V.
- **GND**: Podłączone do masy wspólnej GND.
- **OUT**: Wyjście sygnału cyfrowego połączone z pinem **D7** Arduino.
  - W schemacie symulatora SimulIDE wyjście czujnika podłączone jest do węzła z rezystorem ściągającym **10 kΩ (Pull-down)** do masy, co gwarantuje stabilny stan niski (0V) w spoczynku i 5V w momencie wykrycia ruchu przez naciśnięcie przycisku symulacyjnego PIR.
  - **Poziomy logiczne**: fizyczny HC-SR501 wystawia w stanie wysokim ok. **3,3 V**. ATmega328P przy zasilaniu 5 V uznaje wejście za wysokie od $V_{IH} = 0{,}6 \cdot V_{CC} = 3{,}0\,\text{V}$ – margines ok. 0,3 V jest wystarczający przy krótkich przewodach i wspólnej masie.
  - Szczegółowy opis logiki czujnika (rozgrzewka, filtr 30 ms, tryby H/L, czas podtrzymania Tx) – rozdział 5 dokumentu `KM3_Dokumentacja_Techniczna.pdf`.

### 2.4. Diody Sygnalizacyjne LED
- **Dioda Zielona (Czuwanie / Uzbrajanie)**:
  - Anoda (+) połączona z pinem **D9** Arduino.
  - Katoda (-) połączona szeregowo z rezystorem ograniczającym **220 Ω** do masy GND.
  - Obliczenie prądu diody: $I_F = \frac{V_{CC} - V_F}{R} = \frac{5.0\,\text{V} - 2.1\,\text{V}}{220\,\Omega} \approx 13.2\,\text{mA}$ (bezpieczny prąd dla portu ATmega328P).
- **Dioda Czerwona (Uzbrojony / Alarm)**:
  - Anoda (+) połączona z pinem **D10** Arduino.
  - Katoda (-) połączona szeregowo z rezystorem ograniczającym **220 Ω** do masy GND.
  - Obliczenie prądu diody: $I_F = \frac{V_{CC} - V_F}{R} = \frac{5.0\,\text{V} - 1.9\,\text{V}}{220\,\Omega} \approx 14.1\,\text{mA}$.

### 2.5. Sygnalizator Akustyczny (Buzzer)
- Biegun dodatni połączony z pinem **D6** Arduino.
- Biegun ujemny połączony z masą **GND**.
- Sterowanie programowe realizowane jest za pośrednictwem funkcji `tone(PIN_BUZZER, czestotliwosc)` oraz `noTone(PIN_BUZZER)`.
