/**
 * @file system_alarmowy.ino
 * @brief Projekt: System alarmowy z czujnikiem ruchu PIR i wyświetlaczem LCD
 * @details Realizacja maszyny stanów: CZUWANIE, UZBRAJANIE, UZBROJONY, ALARM.
 *          Projekt przygotowany dla platformy Arduino UNO w środowisku SimulIDE / Arduino IDE.
 */

#include <LiquidCrystal.h>

// ============================================================================
// DEFINICJE PINÓW ARDUINO
// ============================================================================
const uint8_t PIN_LCD_RS     = 12; // Wyświetlacz LCD - RS
const uint8_t PIN_LCD_EN     = 11; // Wyświetlacz LCD - Enable
const uint8_t PIN_LCD_D4     = 5;  // Wyświetlacz LCD - Data 4
const uint8_t PIN_LCD_D5     = 4;  // Wyświetlacz LCD - Data 5
const uint8_t PIN_LCD_D6     = 3;  // Wyświetlacz LCD - Data 6
const uint8_t PIN_LCD_D7     = 2;  // Wyświetlacz LCD - Data 7

const uint8_t PIN_LED_GREEN  = 9;  // Wskaźnik stanu CZUWANIE (zielona dioda)
const uint8_t PIN_LED_RED    = 10; // Wskaźnik stanu UZBROJONY / ALARM (czerwona dioda)
const uint8_t PIN_BUZZER     = 6;  // Syrena alarmowa / sygnalizator dźwiękowy
const uint8_t PIN_PIR        = 7;  // Wejście czujnika ruchu PIR (HIGH = ruch)
const uint8_t PIN_BUTTON     = 8;  // Przycisk Uzbrój / Rozbrój (INPUT_PULLUP, LOW = wciśnięty)

// ============================================================================
// STAŁE KONFIGURACYJNE I CZASOWE
// ============================================================================
const unsigned long EXIT_DELAY_MS   = 5000; // Czas na opuszczenie strefy (5 sekund)
const unsigned long DEBOUNCE_DELAY  = 50;   // Filtracja drgań styków przycisku (50 ms)
const unsigned long ALARM_BLINK_MS  = 200;  // Częstotliwość migania LED w stanie ALARM (200 ms)
const unsigned long ARMING_BLINK_MS = 500;  // Częstotliwość pulsowania LED w stanie UZBRAJANIE (500 ms)

// ============================================================================
// ENUMERACJA STANÓW SYSTEMU (MASZYNA STANÓW)
// ============================================================================
enum SystemState {
    STAN_CZUWANIE,   // System rozbrojony, brak reakcji na czujnik PIR
    STAN_UZBRAJANIE, // Odliczanie czasu na wyjście (Exit Delay)
    STAN_UZBROJONY,  // System uzbrojony, monitorowanie czujnika PIR
    STAN_ALARM       // Wykryto intruza! Sygnalizacja optyczna i akustyczna
};

// ============================================================================
// ZMIENNE GLOBALNE
// ============================================================================
LiquidCrystal lcd(PIN_LCD_RS, PIN_LCD_EN, PIN_LCD_D4, PIN_LCD_D5, PIN_LCD_D6, PIN_LCD_D7);

SystemState stanAktualny = STAN_CZUWANIE;
SystemState stanPoprzedni = STAN_CZUWANIE;

// Pomiar czasu (millis)
unsigned long czasStartuUzbrajania = 0;
unsigned long ostatniCzasMigania   = 0;
unsigned long ostatniCzasBuzzera   = 0;
unsigned long ostatniCzasDebounce  = 0;

// Flagi pomocnicze
bool stanLedAlarm = false;
bool buzzerStan   = false;
int ostatniaWartoscOdliczania = -1;

// Zmienne do obsługi debouncingu przycisku
int stanPrzyciskuOstatni = HIGH;
int stanPrzyciskuFiltrowany = HIGH;

// ============================================================================
// DEKLARACJE FUNKCJI POMOCNICZYCH
// ============================================================================
bool odczytajPrzyciskWcisniety();
void zmienStan(SystemState nowyStan);
void obsluzMaszyneStanow();
void zaktualizujWyjscia();
void wyswietlEkranPowitalny();

// ============================================================================
// SETUP
// ============================================================================
void setup() {
    Serial.begin(9600);
    Serial.println(F("========================================"));
    Serial.println(F(" SYSTEM ALARMOWY ARDUINO UNO - START"));
    Serial.println(F("========================================"));

    pinMode(PIN_BUTTON, INPUT_PULLUP);
    pinMode(PIN_PIR, INPUT);

    pinMode(PIN_LED_GREEN, OUTPUT);
    pinMode(PIN_LED_RED, OUTPUT);
    pinMode(PIN_BUZZER, OUTPUT);

    digitalWrite(PIN_LED_GREEN, LOW);
    digitalWrite(PIN_LED_RED, LOW);
    noTone(PIN_BUZZER);
    digitalWrite(PIN_BUZZER, LOW);

    // Czas dla kontrolera HD44780 na ustabilizowanie zasilania
    delay(50);
    lcd.begin(16, 2);
    wyswietlEkranPowitalny();

    zmienStan(STAN_CZUWANIE);
}

// ============================================================================
// LOOP GŁÓWNY
// ============================================================================
void loop() {
    obsluzMaszyneStanow();
    zaktualizujWyjscia();
}

// ============================================================================
// LOGIKA MASZYNY STANÓW
// ============================================================================
void obsluzMaszyneStanow() {
    bool przyciskWcisniety = odczytajPrzyciskWcisniety();
    int odczytPIR = digitalRead(PIN_PIR);
    unsigned long teraz = millis();

    switch (stanAktualny) {
        case STAN_CZUWANIE:
            if (przyciskWcisniety) {
                Serial.println(F("[FSM] Wcisnieto przycisk -> Rozpoczecie uzbrajania"));
                zmienStan(STAN_UZBRAJANIE);
            }
            break;

        case STAN_UZBRAJANIE:
            if (przyciskWcisniety) {
                Serial.println(F("[FSM] Anulowano uzbrajanie przyciskiem -> Powrot do czuwania"));
                zmienStan(STAN_CZUWANIE);
                return;
            }

            if (teraz - czasStartuUzbrajania >= EXIT_DELAY_MS) {
                Serial.println(F("[FSM] Czas wyjscia minal -> System UZBROJONY"));
                zmienStan(STAN_UZBROJONY);
            }
            break;

        case STAN_UZBROJONY:
            if (przyciskWcisniety) {
                Serial.println(F("[FSM] System rozbrojony przyciskiem -> Powrot do czuwania"));
                zmienStan(STAN_CZUWANIE);
                return;
            }

            if (odczytPIR == HIGH) {
                Serial.println(F("[FSM] !!! WYKRYTO RUCH PRZEZ CZUJNIK PIR -> ALARM !!!"));
                zmienStan(STAN_ALARM);
            }
            break;

        case STAN_ALARM:
            if (przyciskWcisniety) {
                Serial.println(F("[FSM] Skasowano alarm przyciskiem -> Powrot do czuwania"));
                zmienStan(STAN_CZUWANIE);
            }
            break;
    }
}

// ============================================================================
// OBSŁUGA WEJŚCIA: PRZYCISK Z DEBOUNCINGIEM
// ============================================================================
bool odczytajPrzyciskWcisniety() {
    int odczytSurowy = digitalRead(PIN_BUTTON);
    bool zdarzenieWcisniecia = false;
    unsigned long teraz = millis();

    if (odczytSurowy != stanPrzyciskuOstatni) {
        ostatniCzasDebounce = teraz;
    }

    if ((teraz - ostatniCzasDebounce) > DEBOUNCE_DELAY) {
        if (odczytSurowy != stanPrzyciskuFiltrowany) {
            stanPrzyciskuFiltrowany = odczytSurowy;
            if (stanPrzyciskuFiltrowany == LOW) {
                zdarzenieWcisniecia = true;
            }
        }
    }

    stanPrzyciskuOstatni = odczytSurowy;
    return zdarzenieWcisniecia;
}

// ============================================================================
// ZMIANA STANU I AKTUALIZACJA WYŚWIETLACZA LCD
// ============================================================================
void zmienStan(SystemState nowyStan) {
    stanPoprzedni = stanAktualny;
    stanAktualny = nowyStan;
    ostatniaWartoscOdliczania = -1;

    noTone(PIN_BUZZER);
    digitalWrite(PIN_BUZZER, LOW);

    lcd.clear();

    switch (stanAktualny) {
        case STAN_CZUWANIE:
            digitalWrite(PIN_LED_GREEN, HIGH);
            digitalWrite(PIN_LED_RED, LOW);
            lcd.setCursor(0, 0);
            lcd.print("STAN: CZUWANIE");
            lcd.setCursor(0, 1);
            lcd.print("System rozbroj.");
            Serial.println(F("Stan zmieniony na: CZUWANIE"));
            break;

        case STAN_UZBRAJANIE:
            czasStartuUzbrajania = millis();
            digitalWrite(PIN_LED_RED, LOW);
            lcd.setCursor(0, 0);
            lcd.print("UZBRAJANIE...");
            lcd.setCursor(0, 1);
            lcd.print("Wyjscie: ");
            Serial.println(F("Stan zmieniony na: UZBRAJANIE (odliczanie)"));
            break;

        case STAN_UZBROJONY:
            digitalWrite(PIN_LED_GREEN, LOW);
            digitalWrite(PIN_LED_RED, HIGH);
            lcd.setCursor(0, 0);
            lcd.print("STAN: UZBROJONY");
            lcd.setCursor(0, 1);
            lcd.print("Monitorowanie...");
            Serial.println(F("Stan zmieniony na: UZBROJONY"));
            break;

        case STAN_ALARM:
            digitalWrite(PIN_LED_GREEN, LOW);
            digitalWrite(PIN_LED_RED, HIGH);
            stanLedAlarm = true;
            buzzerStan = false;
            lcd.setCursor(0, 0);
            lcd.print("!!!  ALARM!  !!!");
            lcd.setCursor(0, 1);
            lcd.print("Wykryto intruza!");
            Serial.println(F("Stan zmieniony na: ALARM"));
            break;
    }
}

// ============================================================================
// AKTUALIZACJA ELEMENTÓW WYJŚCIOWYCH
// ============================================================================
void zaktualizujWyjscia() {
    unsigned long teraz = millis();

    switch (stanAktualny) {
        case STAN_CZUWANIE:
            break;

        case STAN_UZBRAJANIE: {
            unsigned long uplynelo = teraz - czasStartuUzbrajania;
            int pozostaloSekund = 0;
            if (uplynelo < EXIT_DELAY_MS) {
                pozostaloSekund = (EXIT_DELAY_MS - uplynelo + 999) / 1000;
            }

            if (pozostaloSekund != ostatniaWartoscOdliczania) {
                ostatniaWartoscOdliczania = pozostaloSekund;
                lcd.setCursor(9, 1);
                lcd.print(pozostaloSekund);
                lcd.print("s   ");
                tone(PIN_BUZZER, 1500, 80);
            }

            if (teraz - ostatniCzasMigania >= ARMING_BLINK_MS) {
                ostatniCzasMigania = teraz;
                digitalWrite(PIN_LED_GREEN, !digitalRead(PIN_LED_GREEN));
            }
            break;
        }

        case STAN_UZBROJONY:
            break;

        case STAN_ALARM:
            if (teraz - ostatniCzasMigania >= ALARM_BLINK_MS) {
                ostatniCzasMigania = teraz;
                stanLedAlarm = !stanLedAlarm;
                digitalWrite(PIN_LED_RED, stanLedAlarm ? HIGH : LOW);
            }

            if (teraz - ostatniCzasBuzzera >= 250) {
                ostatniCzasBuzzera = teraz;
                buzzerStan = !buzzerStan;
                if (buzzerStan) {
                    tone(PIN_BUZZER, 900);
                } else {
                    tone(PIN_BUZZER, 1400);
                }
            }
            break;
    }
}

// ============================================================================
// EKRAN POWITALNY
// ============================================================================
void wyswietlEkranPowitalny() {
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("SYSTEM ALARMOWY");
    lcd.setCursor(0, 1);
    lcd.print("Inicjalizacja...");
    delay(1000);
}
