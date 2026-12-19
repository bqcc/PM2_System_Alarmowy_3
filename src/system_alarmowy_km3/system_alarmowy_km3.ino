/**
 * @file system_alarmowy_km3.ino
 * @brief Projekt: System alarmowy z czujnikiem ruchu PIR i wyświetlaczem LCD (KM3 - Wersja Finalna)
 * @details Kompletna implementacja maszyny stanów:
 *          - STAN_KALIBRACJA: Rozgrzewka i stabilizacja sensora PIR z paskiem postępu na LCD
 *          - STAN_CZUWANIE: System rozbrojony (zielona LED, ikona otwartej kłódki)
 *          - STAN_UZBRAJANIE: Odliczanie czasu wyjścia (Exit Delay) z pulsowaniem i dźwiękiem
 *          - STAN_UZBROJONY: Aktywny nadzór (czerwona LED, ikona zamkniętej kłódki)
 *          - STAN_ALARM: Dwutonowa syrena, migająca czerwona LED, komunikat intruza
 *          - STAN_PAMIEC_ALARMU: Auto-wygaszenie syreny po 30s z zapamiętaniem zdarzenia
 *
 *          Wszystkie operacje czasowe w pętli głównej wykonane są w sposób bezblokowy
 *          za pomocą millis(), łącznie z sekwencjami dźwiękowymi (sygnalizator).
 *          Wejście czujnika PIR posiada cyfrowy filtr zakłóceń (PIR_FILTR_MS).
 *          Projekt przygotowany dla Arduino UNO w środowisku SimulIDE / Arduino IDE.
 *
 *          Zmiany względem pierwszej wersji KM3 (poprawki po testach automatycznych):
 *          - potwierdzenia dźwiękowe nie są już kasowane przez noTone() w zmienStan(),
 *          - usunięto blokujące delay(60) - sygnały odtwarza bezblokowy sekwencer,
 *          - teksty LCD mieszczą się w 16 kolumnach, pasek kalibracji bez migotania,
 *          - filtr zakłóceń wejścia PIR, jawne typy czasu uint32_t.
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
// Typ uint32_t = dokładnie typ zwracany przez millis() na AVR (unsigned long),
// dzięki czemu odejmowanie (teraz - start) jest odporne na przepełnienie licznika.
// ============================================================================
const uint32_t PIR_WARMUP_MS    = 3000;  // Czas kalibracji czujnika PIR przy starcie (3 s w symulacji)
const uint32_t PIR_FILTR_MS     = 30;    // Minimalny czas trwania stanu HIGH z PIR uznawany za ruch
const uint32_t EXIT_DELAY_MS    = 5000;  // Czas na opuszczenie strefy (5 s)
const uint32_t ALARM_TIMEOUT_MS = 30000; // Limit czasu trwania syreny (30 s)
const uint32_t DEBOUNCE_DELAY   = 50;    // Filtracja drgań styków przycisku (50 ms)
const uint32_t ALARM_BLINK_MS   = 180;   // Szybkie miganie diody w alarmie (180 ms)
const uint32_t ARMING_BLINK_MS  = 500;   // Pulsowanie diody podczas uzbrajania (500 ms)
const uint32_t MEMORY_BLINK_MS  = 700;   // Wolne miganie diody w pamięci alarmu (700 ms)
const uint32_t SIREN_STEP_MS    = 250;   // Okres przełączania tonów syreny (250 ms)

const uint16_t SIREN_TONE_LOW   = 900;   // Niski ton syreny [Hz]
const uint16_t SIREN_TONE_HIGH  = 1400;  // Wysoki ton syreny [Hz]
const uint16_t TICK_TONE        = 1400;  // Tykanie odliczania [Hz]
const uint16_t TICK_TIME_MS     = 70;    // Długość tyknięcia [ms]

const uint8_t  LCD_COLS         = 16;    // Liczba widocznych kolumn wyświetlacza

// ============================================================================
// DEFINICJA ZNAKÓW SPECJALNYCH DLA WYŚWIETLACZA HD44780 (CGRAM)
// ============================================================================
const uint8_t CHAR_ID_UNLOCKED = 0;
const uint8_t CHAR_ID_LOCKED   = 1;
const uint8_t CHAR_ID_BELL     = 2;

// Ikona: Kłódka otwarta
const byte iconUnlocked[8] = {
    0b01110,
    0b00010,
    0b00010,
    0b11111,
    0b11011,
    0b11011,
    0b11111,
    0b00000
};

// Ikona: Kłódka zamknięta
const byte iconLocked[8] = {
    0b01110,
    0b10001,
    0b10001,
    0b11111,
    0b11011,
    0b11011,
    0b11111,
    0b00000
};

// Ikona: Dzwonek alarmowy
const byte iconBell[8] = {
    0b00100,
    0b01110,
    0b01110,
    0b01110,
    0b11111,
    0b00100,
    0b01000,
    0b00000
};

// ============================================================================
// SEKWENCJE DŹWIĘKOWE (odtwarzane bezblokowo przez sygnalizator)
// Ton o częstotliwości 0 Hz oznacza pauzę.
// ============================================================================
struct Ton {
    uint16_t czestotliwosc; // [Hz], 0 = cisza
    uint16_t czasMs;        // czas trwania [ms]
};

const Ton SYG_GOTOWY[]        = { {1800, 100} };                          // koniec kalibracji
const Ton SYG_START_UZBR[]    = { {1000, 120} };                          // start odliczania
const Ton SYG_ANULOWANO[]     = { {400, 200} };                           // anulowanie uzbrajania
const Ton SYG_UZBROJONY[]     = { {1200, 80}, {0, 60}, {1600, 120} };     // podwójne potwierdzenie
const Ton SYG_ROZBROJONY[]    = { {600, 150} };                           // rozbrojenie
const Ton SYG_ALARM_SKASOW[]  = { {500, 250} };                           // skasowanie alarmu
const Ton SYG_PAMIEC_SKASOW[] = { {800, 100} };                           // skasowanie pamięci alarmu

#define DLUGOSC(tablica) ((uint8_t)(sizeof(tablica) / sizeof((tablica)[0])))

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
uint32_t czasStartuStanu     = 0;
uint32_t ostatniCzasMigania  = 0;
uint32_t ostatniCzasBuzzera  = 0;
uint32_t ostatniCzasDebounce = 0;

// Zmienne pomocnicze
bool stanLedAlarm = false;
bool buzzerModulacja = false;
int ostatniaWartoscOdliczania = -1;   // ostatnio wyświetlona liczba sekund (UZBRAJANIE)
int ostatniPostepKalibracji = -1;     // ostatnio narysowana długość paska (KALIBRACJA)
unsigned int licznikZdarzenAlarmowych = 0;

// Debouncing przycisku
int stanPrzyciskuOstatni = HIGH;
int stanPrzyciskuFiltrowany = HIGH;

// Filtr wejścia PIR
bool pirStanWysoki = false;           // czy surowy sygnał PIR jest aktualnie HIGH
uint32_t pirCzasNarastania = 0;       // chwila pojawienia się zbocza narastającego

// Sygnalizator (bezblokowy sekwencer dźwięków)
const Ton* sekwencja = nullptr;
uint8_t sekwencjaDlugosc = 0;
uint8_t sekwencjaIndeks = 0;
uint32_t sekwencjaCzasStartuTonu = 0;

// ============================================================================
// DEKLARACJE FUNKCJI
// ============================================================================
bool sprawdzPrzyciskWcisniety();
bool wykryjRuchPIR();
void zmienStan(SystemState nowyStan);
void obsluzMaszyneStanow();
void zaktualizujWyjscia();
void uruchomTon(const Ton& ton);
void odtworzSygnal(const Ton* ton, uint8_t dlugosc);
void zatrzymajSygnal();
bool sygnalAktywny();
void obsluzSygnalizator();
const __FlashStringHelper* nazwaStanu(SystemState stan);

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
    // (jedyne opóźnienie blokujące - wykonywane raz, przed startem pętli głównej)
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
    obsluzSygnalizator();
}

// ============================================================================
// OBSŁUGA MASZYNY STANÓW
// Zasada: najpierw zmienStan() (który wycisza buzzer), potem odtworzSygnal(),
// aby potwierdzenie dźwiękowe nie zostało natychmiast skasowane.
// ============================================================================
void obsluzMaszyneStanow() {
    bool przyciskWcisniety = sprawdzPrzyciskWcisniety();
    bool ruch = wykryjRuchPIR();
    uint32_t teraz = millis();
    uint32_t czasWStanie = teraz - czasStartuStanu;

    switch (stanAktualny) {
        case STAN_KALIBRACJA:
            // Czujnik PIR i przycisk są ignorowane - wyjście PIR jest niestabilne po włączeniu.
            if (czasWStanie >= PIR_WARMUP_MS) {
                Serial.println(F("[FSM] Kalibracja PIR zakonczona. Gotowy do pracy."));
                zmienStan(STAN_CZUWANIE);
                odtworzSygnal(SYG_GOTOWY, DLUGOSC(SYG_GOTOWY));
            }
            break;

        case STAN_CZUWANIE:
            if (przyciskWcisniety) {
                Serial.println(F("[FSM] Przycisk wcisniety -> Rozpoczecie procedury uzbrajania"));
                zmienStan(STAN_UZBRAJANIE);
                odtworzSygnal(SYG_START_UZBR, DLUGOSC(SYG_START_UZBR));
            }
            break;

        case STAN_UZBRAJANIE:
            if (przyciskWcisniety) {
                Serial.println(F("[FSM] Uzbrajanie anulowane przez uzytkownika -> Powrot do czuwania"));
                zmienStan(STAN_CZUWANIE);
                odtworzSygnal(SYG_ANULOWANO, DLUGOSC(SYG_ANULOWANO));
                return;
            }

            if (czasWStanie >= EXIT_DELAY_MS) {
                Serial.println(F("[FSM] Czas na wyjscie minal -> System UZBROJONY"));
                zmienStan(STAN_UZBROJONY);
                odtworzSygnal(SYG_UZBROJONY, DLUGOSC(SYG_UZBROJONY));
            }
            break;

        case STAN_UZBROJONY:
            if (przyciskWcisniety) {
                Serial.println(F("[FSM] System prawidlowo rozbrojony przyciskiem"));
                zmienStan(STAN_CZUWANIE);
                odtworzSygnal(SYG_ROZBROJONY, DLUGOSC(SYG_ROZBROJONY));
                return;
            }

            if (ruch) {
                licznikZdarzenAlarmowych++;
                Serial.print(F("[FSM] !!! WYKRYTO RUCH! Wzbudzenie alarmu nr: "));
                Serial.println(licznikZdarzenAlarmowych);
                zmienStan(STAN_ALARM);
            }
            break;

        case STAN_ALARM:
            if (przyciskWcisniety) {
                Serial.println(F("[FSM] Alarm skasowany przez uzytkownika -> Reset"));
                zmienStan(STAN_CZUWANIE);
                odtworzSygnal(SYG_ALARM_SKASOW, DLUGOSC(SYG_ALARM_SKASOW));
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
                zmienStan(STAN_CZUWANIE);
                odtworzSygnal(SYG_PAMIEC_SKASOW, DLUGOSC(SYG_PAMIEC_SKASOW));
            }
            break;
    }
}

// ============================================================================
// DEBOUNCING PRZYCISKU
// Zwraca true tylko raz - w chwili zaakceptowania zbocza opadającego (HIGH -> LOW).
// ============================================================================
bool sprawdzPrzyciskWcisniety() {
    int odczytSurowy = digitalRead(PIN_BUTTON);
    bool zdarzenie = false;
    uint32_t teraz = millis();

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
// FILTR WEJŚCIA CZUJNIKA PIR
// Ruch zostaje uznany dopiero, gdy sygnał HIGH utrzymuje się nieprzerwanie
// przez co najmniej PIR_FILTR_MS. Krótsze szpilki (zakłócenia indukowane w
// przewodzie, przepięcia przy przełączaniu obciążeń) są odrzucane.
// Funkcja wywoływana jest w każdym obiegu pętli, niezależnie od stanu FSM,
// więc filtr ma zawsze aktualną historię sygnału.
// ============================================================================
bool wykryjRuchPIR() {
    uint32_t teraz = millis();

    if (digitalRead(PIN_PIR) == HIGH) {
        if (!pirStanWysoki) {
            pirStanWysoki = true;
            pirCzasNarastania = teraz;   // zbocze narastające - start pomiaru
        }
        return (teraz - pirCzasNarastania) >= PIR_FILTR_MS;
    }

    pirStanWysoki = false;
    return false;
}

// ============================================================================
// PRZEŁĄCZANIE STANÓW I AKTUALIZACJA INTERFEJSU LCD
// Każdy tekst ma co najwyżej 16 znaków (LCD_COLS) łącznie z ikoną CGRAM.
// ============================================================================
void zmienStan(SystemState nowyStan) {
    uint32_t teraz = millis();

    stanAktualny = nowyStan;
    czasStartuStanu = teraz;
    ostatniCzasMigania = teraz;
    ostatniaWartoscOdliczania = -1;
    ostatniPostepKalibracji = -1;

    zatrzymajSygnal();

    Serial.print(F("Stan -> "));
    Serial.println(nazwaStanu(nowyStan));

    lcd.clear();

    switch (stanAktualny) {
        case STAN_KALIBRACJA:
            digitalWrite(PIN_LED_GREEN, LOW);
            digitalWrite(PIN_LED_RED, LOW);
            lcd.setCursor(0, 0);
            lcd.print("Kalibracja PIR..");      // 16 znaków; wiersz 1 = pasek postępu
            break;

        case STAN_CZUWANIE:
            digitalWrite(PIN_LED_GREEN, HIGH);
            digitalWrite(PIN_LED_RED, LOW);
            lcd.setCursor(0, 0);
            lcd.write((uint8_t)CHAR_ID_UNLOCKED);
            lcd.print(" STAN: CZUWANIE");       // 1 + 15 = 16 znaków
            lcd.setCursor(0, 1);
            lcd.print("System rozbroj.");
            break;

        case STAN_UZBRAJANIE:
            digitalWrite(PIN_LED_GREEN, HIGH);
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
            lcd.print(" STAN:UZBROJONY");       // 1 + 15 = 16 znaków
            lcd.setCursor(0, 1);
            lcd.print("Monitorowanie...");
            break;

        case STAN_ALARM:
            digitalWrite(PIN_LED_GREEN, LOW);
            digitalWrite(PIN_LED_RED, HIGH);
            stanLedAlarm = true;
            // Syrena startuje natychmiast od niskiego tonu
            buzzerModulacja = true;
            ostatniCzasBuzzera = teraz;
            tone(PIN_BUZZER, SIREN_TONE_LOW);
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
            lcd.print(" BYL ALARM x");          // 1 + 12 = 13 znaków + maks. 3 cyfry
            lcd.print(licznikZdarzenAlarmowych > 999 ? 999u : licznikZdarzenAlarmowych);
            lcd.setCursor(0, 1);
            lcd.print("Wcisnij przycisk");
            break;
    }
}

// ============================================================================
// AKTUALIZACJA WYJŚĆ
// LCD jest aktualizowany wyłącznie przy zmianie wyświetlanej wartości.
// ============================================================================
void zaktualizujWyjscia() {
    uint32_t teraz = millis();
    uint32_t czasWStanie = teraz - czasStartuStanu;

    switch (stanAktualny) {
        case STAN_KALIBRACJA: {
            // Pasek postępu 1..16 kropek, rysowany tylko gdy się wydłuża
            int postep = (int)((czasWStanie * LCD_COLS) / PIR_WARMUP_MS) + 1;
            if (postep > LCD_COLS) postep = LCD_COLS;
            if (postep != ostatniPostepKalibracji) {
                ostatniPostepKalibracji = postep;
                lcd.setCursor(0, 1);
                for (int i = 0; i < LCD_COLS; i++) {
                    lcd.print(i < postep ? '.' : ' ');
                }
            }
            break;
        }

        case STAN_CZUWANIE:
            break;

        case STAN_UZBRAJANIE: {
            int pozostalo = 0;
            if (czasWStanie < EXIT_DELAY_MS) {
                pozostalo = (int)((EXIT_DELAY_MS - czasWStanie + 999) / 1000);
            }

            if (pozostalo != ostatniaWartoscOdliczania) {
                ostatniaWartoscOdliczania = pozostalo;
                lcd.setCursor(9, 1);
                lcd.print(pozostalo);
                lcd.print("s  ");
                // Tyknięcie co sekundę - pomijane, gdy gra sygnał potwierdzenia
                if (!sygnalAktywny()) {
                    tone(PIN_BUZZER, TICK_TONE, TICK_TIME_MS);
                }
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

            if (teraz - ostatniCzasBuzzera >= SIREN_STEP_MS) {
                ostatniCzasBuzzera = teraz;
                buzzerModulacja = !buzzerModulacja;
                tone(PIN_BUZZER, buzzerModulacja ? SIREN_TONE_LOW : SIREN_TONE_HIGH);
            }
            break;

        case STAN_PAMIEC_ALARMU:
            if (teraz - ostatniCzasMigania >= MEMORY_BLINK_MS) {
                ostatniCzasMigania = teraz;
                digitalWrite(PIN_LED_RED, !digitalRead(PIN_LED_RED));
            }
            break;
    }
}

// ============================================================================
// SYGNALIZATOR - BEZBLOKOWY SEKWENCER DŹWIĘKÓW
// Odtwarza tablicę tonów krok po kroku, sprawdzając upływ czasu w każdym
// obiegu pętli (zamiast delay()). Nowy sygnał przerywa poprzedni.
// ============================================================================
void uruchomTon(const Ton& ton) {
    if (ton.czestotliwosc > 0) {
        tone(PIN_BUZZER, ton.czestotliwosc);
    } else {
        noTone(PIN_BUZZER);
    }
}

void odtworzSygnal(const Ton* ton, uint8_t dlugosc) {
    sekwencja = ton;
    sekwencjaDlugosc = dlugosc;
    sekwencjaIndeks = 0;
    sekwencjaCzasStartuTonu = millis();
    uruchomTon(sekwencja[0]);
}

void zatrzymajSygnal() {
    sekwencja = nullptr;
    noTone(PIN_BUZZER);
    digitalWrite(PIN_BUZZER, LOW);
}

bool sygnalAktywny() {
    return sekwencja != nullptr;
}

void obsluzSygnalizator() {
    if (sekwencja == nullptr) return;

    uint32_t teraz = millis();
    if (teraz - sekwencjaCzasStartuTonu < sekwencja[sekwencjaIndeks].czasMs) return;

    sekwencjaIndeks++;
    if (sekwencjaIndeks >= sekwencjaDlugosc) {
        zatrzymajSygnal();               // koniec sekwencji
        return;
    }
    sekwencjaCzasStartuTonu = teraz;
    uruchomTon(sekwencja[sekwencjaIndeks]);
}

// ============================================================================
// NAZWY STANÓW DLA LOGÓW SZEREGOWYCH
// ============================================================================
const __FlashStringHelper* nazwaStanu(SystemState stan) {
    switch (stan) {
        case STAN_KALIBRACJA:    return F("KALIBRACJA");
        case STAN_CZUWANIE:      return F("CZUWANIE");
        case STAN_UZBRAJANIE:    return F("UZBRAJANIE");
        case STAN_UZBROJONY:     return F("UZBROJONY");
        case STAN_ALARM:         return F("ALARM");
        case STAN_PAMIEC_ALARMU: return F("PAMIEC_ALARMU");
    }
    return F("?");
}
