/**
 * @file system_alarmowy_km3.ino
 * @brief Projekt: System alarmowy z czujnikiem ruchu PIR i wyświetlaczem LCD (KM3 - Wersja Finalna)
 * @details Kompletna implementacja zaawansowanej maszyny stanów:
 *          - STAN_KALIBRACJA: Rozgrzewka i stabilizacja sensora PIR z paskiem postępu na LCD
 *          - STAN_CZUWANIE: System rozbrojony (zielona LED, ikona otwartej kłódki)
 *          - STAN_UZBRAJANIE: Odliczanie czasu wyjścia (Exit Delay) z pulsowaniem i dźwiękiem
 *          - STAN_UZBROJONY: Aktywny nadzór (czerwona LED, ikona zamkniętej kłódki)
 *          - STAN_ALARM: Dwutonowa syrena, migająca czerwona LED, komunikat intruza
 *          - STAN_PAMIEC_ALARMU: Auto-wygaszenie syreny po 30s z zapamiętaniem zdarzenia
 * 
 *          Wszystkie operacje czasowe wykonane są w sposób bezblokowy za pomocą millis().
 *          Projekt przygotowany dla Arduino UNO w środowisku SimulIDE / Arduino IDE.
 */

#include <LiquidCrystal.h>

// ============================================================================
// KONFIGURACJA PINÓW ARDUINO UNO (Zgodna z Mapą Połączeń KM1)
// ============================================================================
const uint8_t PIN_LCD_RS     = 12; // Wyświetlacz LCD - RS
const uint8_t PIN_LCD_EN     = 11; // Wyświetlacz LCD - Enable
const uint8_t PIN_LCD_D4     = 5;  // Wyświetlacz LCD - Data 4
const uint8_t PIN_LCD_D5     = 4;  // Wyświetlacz LCD - Data 5
const uint8_t PIN_LCD_D6     = 3;  // Wyświetlacz LCD - Data 6
const uint8_t PIN_LCD_D7     = 2;  // Wyświetlacz LCD - Data 7

const uint8_t PIN_LED_GREEN  = 9;  // Wskaźnik stanu CZUWANIE (zielona dioda)
const uint8_t PIN_LED_RED    = 10; // Wskaźnik stanu UZBROJONY / ALARM (czerwona dioda)
const uint8_t PIN_BUZZER     = 6;  // Syrena alarmowa / buzzer piezo
const uint8_t PIN_PIR        = 7;  // Wejście czujnika ruchu PIR (HIGH = ruch)
const uint8_t PIN_BUTTON     = 8;  // Przycisk Uzbrój / Rozbrój (INPUT_PULLUP, LOW = wciśnięty)

// ============================================================================
// PARAMETRY I STAŁE CZASOWE (ms)
// ============================================================================
const unsigned long PIR_WARMUP_MS   = 3000;  // Czas kalibracji czujnika PIR przy starcie (3 s)
const unsigned long EXIT_DELAY_MS   = 5000;  // Czas na opuszczenie strefy (5 s)
const unsigned long ALARM_TIMEOUT_MS= 30000; // Limit czasu trwania syreny (30 s)
const unsigned long DEBOUNCE_DELAY  = 50;    // Filtracja drgań styków przycisku (50 ms)
const unsigned long ALARM_BLINK_MS  = 180;   // Szybkie miganie diody w alarmie (180 ms)
const unsigned long ARMING_BLINK_MS = 500;   // Pulsowanie diody podczas uzbrajania (500 ms)

// ============================================================================
// DEFINICJA ZNAKÓW SPECJALNYCH DLA WYŚWIETLACZA HD44780 (CGRAM)
// ============================================================================
const uint8_t CHAR_ID_UNLOCKED = 0;
const uint8_t CHAR_ID_LOCKED   = 1;
const uint8_t CHAR_ID_BELL     = 2;

// Ikona: Kłódka otwarta
const byte iconUnlocked[8] = {
    B01110,
    B00010,
    B00010,
    B11111,
    B11011,
    B11011,
    B11111,
    B00000
};

// Ikona: Kłódka zamknięta
const byte iconLocked[8] = {
    B01110,
    B10001,
    B10001,
    B11111,
    B11011,
    B11011,
    B11111,
    B00000
};

// Ikona: Dzwonek alarmowy
const byte iconBell[8] = {
    B00100,
    B01110,
    B01110,
    B01110,
    B11111,
    B00100,
    B01000,
    B00000
};

// ============================================================================
// MASZYNA STANÓW (FSM)
// ============================================================================
enum SystemState {
    STAN_KALIBRACJA,     // Rozgrzewka czujnika PIR przy włączeniu zasilania
    STAN_CZUWANIE,       // System rozbrojony, czujnik PIR nieaktywny
    STAN_UZBRAJANIE,     // Odliczanie czasu wyjścia (Exit Delay)
    STAN_UZBROJONY,      // System uzbrojony, monitorowanie ruchu
    STAN_ALARM,          // Aktywny alarm (sygnalizacja dźwiękowa i optyczna)
    STAN_PAMIEC_ALARMU   // Syrena wygaszona po 30s, zachowane ostrzeżenie na LCD
};

// ============================================================================
// ZMIENNE GLOBALNE
// ============================================================================
LiquidCrystal lcd(PIN_LCD_RS, PIN_LCD_EN, PIN_LCD_D4, PIN_LCD_D5, PIN_LCD_D6, PIN_LCD_D7);

SystemState stanAktualny = STAN_KALIBRACJA;

// Pomiar czasu (millis)
unsigned long czasStartuStanu    = 0;
unsigned long ostatniCzasMigania  = 0;
unsigned long ostatniCzasBuzzera  = 0;
unsigned long ostatniCzasDebounce = 0;

// Zmienne pomocnicze
bool stanLedAlarm = false;
bool buzzerModulacja = false;
int ostatniaWartoscOdliczania = -1;
unsigned int licznikZdarzenAlarmowych = 0;

// Debouncing przycisku
int stanPrzyciskuOstatni = HIGH;
int stanPrzyciskuFiltrowany = HIGH;

// ============================================================================
// DEKLARACJE FUNKCJI
// ============================================================================
bool sprawdzPrzyciskWcisniety();
void zmienStan(SystemState nowyStan);
void obsluzMaszyneStanow();
void zaktualizujWyjscia();
void emitujSygnalDzwiek(uint16_t freq, uint16_t durationMs);

// ============================================================================
// SETUP
// ============================================================================
void setup() {
    Serial.begin(9600);
    Serial.println(F("=================================================="));
    Serial.println(F(" SYSTEM ALARMOWY ARDUINO UNO - WERSJA FINALNA KM3"));
    Serial.println(F("=================================================="));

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
    lcd.createChar(CHAR_ID_UNLOCKED, (uint8_t*)iconUnlocked);
    lcd.createChar(CHAR_ID_LOCKED,   (uint8_t*)iconLocked);
    lcd.createChar(CHAR_ID_BELL,     (uint8_t*)iconBell);

    zmienStan(STAN_KALIBRACJA);
}

// ============================================================================
// LOOP GŁÓWNY
// ============================================================================
void loop() {
    obsluzMaszyneStanow();
    zaktualizujWyjscia();
}

// ============================================================================
// OBSŁUGA MASZYNY STANÓW
// ============================================================================
void obsluzMaszyneStanow() {
    bool przyciskWcisniety = sprawdzPrzyciskWcisniety();
    int odczytPIR = digitalRead(PIN_PIR);
    unsigned long teraz = millis();
    unsigned long czasWStanie = teraz - czasStartuStanu;

    switch (stanAktualny) {
        case STAN_KALIBRACJA:
            if (czasWStanie >= PIR_WARMUP_MS) {
                Serial.println(F("[FSM] Kalibracja PIR zakonczona. Gotowy do pracy."));
                emitujSygnalDzwiek(1800, 100);
                zmienStan(STAN_CZUWANIE);
            }
            break;

        case STAN_CZUWANIE:
            if (przyciskWcisniety) {
                Serial.println(F("[FSM] Przycisk wcisniety -> Rozpoczecie procedury uzbrajania"));
                emitujSygnalDzwiek(1000, 120);
                zmienStan(STAN_UZBRAJANIE);
            }
            break;

        case STAN_UZBRAJANIE:
            if (przyciskWcisniety) {
                Serial.println(F("[FSM] Uzbrajanie anulowane przez uzytkownika -> Powrot do czuwania"));
                emitujSygnalDzwiek(400, 200);
                zmienStan(STAN_CZUWANIE);
                return;
            }

            if (czasWStanie >= EXIT_DELAY_MS) {
                Serial.println(F("[FSM] Czas na wyjscie minal -> System UZBROJONY"));
                emitujSygnalDzwiek(1200, 80);
                delay(60);
                emitujSygnalDzwiek(1600, 120);
                zmienStan(STAN_UZBROJONY);
            }
            break;

        case STAN_UZBROJONY:
            if (przyciskWcisniety) {
                Serial.println(F("[FSM] System prawidlowo rozbrojony przyciskiem"));
                emitujSygnalDzwiek(600, 150);
                zmienStan(STAN_CZUWANIE);
                return;
            }

            if (odczytPIR == HIGH) {
                licznikZdarzenAlarmowych++;
                Serial.print(F("[FSM] !!! WYKRYTO RUCH! Wzbudzenie alarmu nr: "));
                Serial.println(licznikZdarzenAlarmowych);
                zmienStan(STAN_ALARM);
            }
            break;

        case STAN_ALARM:
            if (przyciskWcisniety) {
                Serial.println(F("[FSM] Alarm skasowany przez uzytkownika -> Reset"));
                emitujSygnalDzwiek(500, 250);
                zmienStan(STAN_CZUWANIE);
                return;
            }

            if (czasWStanie >= ALARM_TIMEOUT_MS) {
                Serial.println(F("[FSM] Przekroczono limit czasu syreny (30s) -> Wyciszenie do pamieci alarmu"));
                zmienStan(STAN_PAMIEC_ALARMU);
            }
            break;

        case STAN_PAMIEC_ALARMU:
            if (przyciskWcisniety) {
                Serial.println(F("[FSM] Pamiec alarmu skasowana przyciskiem -> Powrot do czuwania"));
                emitujSygnalDzwiek(800, 100);
                zmienStan(STAN_CZUWANIE);
            }
            break;
    }
}

// ============================================================================
// DEBOUNCING PRZYCISKU
// ============================================================================
bool sprawdzPrzyciskWcisniety() {
    int odczytSurowy = digitalRead(PIN_BUTTON);
    bool zdarzenie = false;
    unsigned long teraz = millis();

    if (odczytSurowy != stanPrzyciskuOstatni) {
        ostatniCzasDebounce = teraz;
    }

    if ((teraz - ostatniCzasDebounce) > DEBOUNCE_DELAY) {
        if (odczytSurowy != stanPrzyciskuFiltrowany) {
            stanPrzyciskuFiltrowany = odczytSurowy;
            if (stanPrzyciskuFiltrowany == LOW) {
                zdarzenie = true;
            }
        }
    }

    stanPrzyciskuOstatni = odczytSurowy;
    return zdarzenie;
}

// ============================================================================
// PRZEŁĄCZANIE STANÓW I AKTUALIZACJA INTERFEJSU LCD
// ============================================================================
void zmienStan(SystemState nowyStan) {
    stanAktualny = nowyStan;
    czasStartuStanu = millis();
    ostatniaWartoscOdliczania = -1;

    noTone(PIN_BUZZER);
    digitalWrite(PIN_BUZZER, LOW);

    lcd.clear();

    switch (stanAktualny) {
        case STAN_KALIBRACJA:
            digitalWrite(PIN_LED_GREEN, LOW);
            digitalWrite(PIN_LED_RED, LOW);
            lcd.setCursor(0, 0);
            lcd.print("SYSTEM ALARMOWY");
            lcd.setCursor(0, 1);
            lcd.print("Kalibracja PIR..");
            break;

        case STAN_CZUWANIE:
            digitalWrite(PIN_LED_GREEN, HIGH);
            digitalWrite(PIN_LED_RED, LOW);
            lcd.setCursor(0, 0);
            lcd.write((uint8_t)CHAR_ID_UNLOCKED);
            lcd.print(" STAN: CZUWANIE");
            lcd.setCursor(0, 1);
            lcd.print("System rozbroj.");
            break;

        case STAN_UZBRAJANIE:
            digitalWrite(PIN_LED_RED, LOW);
            lcd.setCursor(0, 0);
            lcd.print("UZBRAJANIE...");
            lcd.setCursor(0, 1);
            lcd.print("Wyjscie: ");
            break;

        case STAN_UZBROJONY:
            digitalWrite(PIN_LED_GREEN, LOW);
            digitalWrite(PIN_LED_RED, HIGH);
            lcd.setCursor(0, 0);
            lcd.write((uint8_t)CHAR_ID_LOCKED);
            lcd.print(" STAN: UZBROJONY");
            lcd.setCursor(0, 1);
            lcd.print("Monitorowanie...");
            break;

        case STAN_ALARM:
            digitalWrite(PIN_LED_GREEN, LOW);
            digitalWrite(PIN_LED_RED, HIGH);
            stanLedAlarm = true;
            buzzerModulacja = false;
            lcd.setCursor(0, 0);
            lcd.write((uint8_t)CHAR_ID_BELL);
            lcd.print(" ! ALARM ! ");
            lcd.write((uint8_t)CHAR_ID_BELL);
            lcd.setCursor(0, 1);
            lcd.print("Wykryto intruza!");
            break;

        case STAN_PAMIEC_ALARMU:
            digitalWrite(PIN_LED_GREEN, LOW);
            digitalWrite(PIN_LED_RED, HIGH);
            lcd.setCursor(0, 0);
            lcd.write((uint8_t)CHAR_ID_BELL);
            lcd.print(" BYL ALARM! (x");
            lcd.print(licznikZdarzenAlarmowych);
            lcd.print(")");
            lcd.setCursor(0, 1);
            lcd.print("Wcisnij przycisk");
            break;
    }
}

// ============================================================================
// AKTUALIZACJA WYJŚĆ
// ============================================================================
void zaktualizujWyjscia() {
    unsigned long teraz = millis();
    unsigned long czasWStanie = teraz - czasStartuStanu;

    switch (stanAktualny) {
        case STAN_KALIBRACJA: {
            int postep = (czasWStanie * 16) / PIR_WARMUP_MS;
            lcd.setCursor(0, 1);
            for (int i = 0; i < 16; i++) {
                if (i <= postep) lcd.print(".");
                else lcd.print(" ");
            }
            break;
        }

        case STAN_CZUWANIE:
            break;

        case STAN_UZBRAJANIE: {
            int pozostalo = 0;
            if (czasWStanie < EXIT_DELAY_MS) {
                pozostalo = (EXIT_DELAY_MS - czasWStanie + 999) / 1000;
            }

            if (pozostalo != ostatniaWartoscOdliczania) {
                ostatniaWartoscOdliczania = pozostalo;
                lcd.setCursor(9, 1);
                lcd.print(pozostalo);
                lcd.print("s  ");
                tone(PIN_BUZZER, 1400, 70);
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
                buzzerModulacja = !buzzerModulacja;
                tone(PIN_BUZZER, buzzerModulacja ? 900 : 1400);
            }
            break;

        case STAN_PAMIEC_ALARMU:
            if (teraz - ostatniCzasMigania >= 700) {
                ostatniCzasMigania = teraz;
                digitalWrite(PIN_LED_RED, !digitalRead(PIN_LED_RED));
            }
            break;
    }
}

// ============================================================================
// EMISJA SYGNAŁÓW DŹWIĘKOWYCH
// ============================================================================
void emitujSygnalDzwiek(uint16_t freq, uint16_t durationMs) {
    tone(PIN_BUZZER, freq, durationMs);
}
