/**
 * @file test_km3.cpp
 * @brief Automatyczne testy funkcjonalne firmware KM3 uruchamiane na komputerze PC.
 *
 * Szkic .ino jest kompilowany razem z makietą rdzenia Arduino (katalog mock/),
 * dzięki czemu można sterować czasem wirtualnym, symulować przycisk i czujnik PIR
 * oraz sprawdzać stan diod LED, buzzera, wyświetlacza LCD i portu szeregowego.
 *
 * Każdy przypadek testowy uruchamiany jest w osobnym procesie (fork), więc zawsze
 * startuje z czystymi zmiennymi globalnymi szkicu - tak jak po włączeniu zasilania.
 *
 * Identyfikatory TC-xx odpowiadają tabeli procedury testowej w dokumentacji KM3.
 */

#include "Arduino.h"

#ifndef SZKIC
#define SZKIC "../src/system_alarmowy_km3/system_alarmowy_km3.ino"
#endif
#include SZKIC

#include <cstdio>
#include <cstring>
#include <functional>
#include <set>
#include <sys/wait.h>
#include <unistd.h>

// ============================================================================
// MINI-FRAMEWORK TESTOWY
// ============================================================================
static int bledy = 0;

#define SPRAWDZ(warunek, opis)                                                   \
    do {                                                                         \
        if (!(warunek)) {                                                        \
            std::printf("      BLAD: %s  (linia %d)\n", opis, __LINE__);         \
            bledy++;                                                             \
        }                                                                        \
    } while (0)

// Wejścia sterowane z testu
const uint8_t P_PRZYCISK = 8;
const uint8_t P_PIR = 7;
const uint8_t P_LED_Z = 9;
const uint8_t P_LED_C = 10;

static uint64_t teraz() { return mock::teraz_us; }
static unsigned long terazMs() { return (unsigned long)(mock::teraz_us / 1000); }

/// Jedna iteracja pętli głównej + upływ 1 ms czasu wirtualnego.
static void krok() {
    loop();
    mock::teraz_us += 1000;
}

static void czekaj(unsigned long ms) {
    uint64_t cel = mock::teraz_us + ms * 1000ULL;
    while (mock::teraz_us < cel) krok();
}

/// Czeka aż warunek będzie spełniony; zwraca czas oczekiwania w ms lub -1.
static long czekajNa(std::function<bool()> warunek, unsigned long limitMs) {
    uint64_t start = mock::teraz_us;
    while (mock::teraz_us - start <= limitMs * 1000ULL) {
        if (warunek()) return (long)((mock::teraz_us - start) / 1000);
        krok();
    }
    return -1;
}

static void wcisnijPrzycisk(unsigned long trzymajMs = 150) {
    mock::wejscia[P_PRZYCISK] = LOW;
    czekaj(trzymajMs);
    mock::wejscia[P_PRZYCISK] = HIGH;
    czekaj(80);
}

static void ruchPIR(unsigned long trwanieMs) {
    mock::wejscia[P_PIR] = HIGH;
    czekaj(trwanieMs);
    mock::wejscia[P_PIR] = LOW;
}

/// Czy od chwili odUs buzzer zagrał ton f przez co najmniej minMs?
static bool zagral(unsigned f, uint64_t odUs, unsigned minMs) {
    for (const auto& d : mock::dzwieki)
        if (d.czestotliwosc == f && d.startUs >= odUs && mock::czasTrwaniaUs(d) >= minMs * 1000ULL) return true;
    return false;
}

static bool wierszZawiera(int r, const char* fragment) {
    return lcd.tekst(r).find(fragment) != std::string::npos;
}

static void wypiszLcd() {
    std::printf("      LCD: |%s|\n           |%s|\n", lcd.tekst(0).c_str(), lcd.tekst(1).c_str());
}

static void start() {
    mock::reset();
    setup();
}

static void doCzuwania() {
    start();
    czekajNa([] { return stanAktualny == STAN_CZUWANIE; }, 4000);
    czekaj(200);
}

static void doUzbrojenia() {
    doCzuwania();
    wcisnijPrzycisk();
    czekajNa([] { return stanAktualny == STAN_UZBROJONY; }, 6000);
    czekaj(300);
}

static void doAlarmu() {
    doUzbrojenia();
    mock::wejscia[P_PIR] = HIGH;
    czekajNa([] { return stanAktualny == STAN_ALARM; }, 500);
    mock::wejscia[P_PIR] = LOW;
}

// ============================================================================
// PRZYPADKI TESTOWE
// ============================================================================

void tc01_kalibracja() {
    start();
    SPRAWDZ(stanAktualny == STAN_KALIBRACJA, "po starcie stan KALIBRACJA");
    czekaj(1500);
    SPRAWDZ(stanAktualny == STAN_KALIBRACJA, "w 1.5 s nadal KALIBRACJA");
    SPRAWDZ(wierszZawiera(0, "Kalibracja PIR"), "LCD wiersz 0: napis 'Kalibracja PIR'");
    SPRAWDZ(wierszZawiera(1, "."), "LCD wiersz 1: pasek postepu");
    SPRAWDZ(mock::wyjscia[P_LED_Z] == LOW && mock::wyjscia[P_LED_C] == LOW, "obie diody zgaszone");
    uint64_t t0 = teraz();
    long dt = czekajNa([] { return stanAktualny == STAN_CZUWANIE; }, 2000);
    SPRAWDZ(dt >= 0, "przejscie do CZUWANIE po ok. 3 s");
    SPRAWDZ(terazMs() >= 3000 && terazMs() <= 3100, "czas kalibracji 3000-3100 ms");
    czekaj(150);
    SPRAWDZ(zagral(1800, t0, 90), "sygnal gotowosci 1800 Hz slyszalny >= 90 ms");
    SPRAWDZ(mock::wyjscia[P_LED_Z] == HIGH && mock::wyjscia[P_LED_C] == LOW, "zielona ON, czerwona OFF");
    SPRAWDZ(wierszZawiera(0, "CZUWANIE"), "LCD: CZUWANIE");
    if (bledy) wypiszLcd();
}

void tc02_pir_i_przycisk_w_kalibracji() {
    start();
    czekaj(500);
    ruchPIR(500);
    wcisnijPrzycisk();
    SPRAWDZ(stanAktualny == STAN_KALIBRACJA, "ruch i przycisk ignorowane w kalibracji");
    czekajNa([] { return stanAktualny == STAN_CZUWANIE; }, 3000);
    czekaj(200);
    SPRAWDZ(stanAktualny == STAN_CZUWANIE, "po kalibracji CZUWANIE (bez uzbrajania)");
}

void tc03_pir_w_czuwaniu() {
    doCzuwania();
    ruchPIR(2000);
    czekaj(200);
    SPRAWDZ(stanAktualny == STAN_CZUWANIE, "ruch w CZUWANIU nie wywoluje alarmu");
    SPRAWDZ(mock::aktualnaCzestotliwosc() == 0, "buzzer milczy");
}

void tc04_uzbrajanie() {
    doCzuwania();
    uint64_t t0 = teraz();
    wcisnijPrzycisk(150);
    SPRAWDZ(stanAktualny == STAN_UZBRAJANIE, "przycisk -> UZBRAJANIE");
    SPRAWDZ(zagral(1000, t0, 100), "sygnal startu uzbrajania 1000 Hz slyszalny >= 100 ms");
    SPRAWDZ(wierszZawiera(0, "UZBRAJANIE"), "LCD: UZBRAJANIE");
    SPRAWDZ(wierszZawiera(1, "Wyjscie: 5s"), "LCD: odliczanie 5s");
    // Odliczanie i pulsowanie zielonej diody
    int zmianyLed = 0; int poprzedni = mock::wyjscia[P_LED_Z];
    bool widziano4 = false, widziano3 = false, widziano1 = false;
    for (int i = 0; i < 3500; i++) {
        krok();
        if (mock::wyjscia[P_LED_Z] != poprzedni) { zmianyLed++; poprzedni = mock::wyjscia[P_LED_Z]; }
        if (wierszZawiera(1, "Wyjscie: 4s")) widziano4 = true;
        if (wierszZawiera(1, "Wyjscie: 3s")) widziano3 = true;
        if (wierszZawiera(1, "Wyjscie: 2s")) widziano1 = true;
    }
    SPRAWDZ(widziano4 && widziano3 && widziano1, "LCD odlicza 4s, 3s, 2s");
    SPRAWDZ(zmianyLed >= 5 && zmianyLed <= 9, "zielona LED pulsuje co ~500 ms");
    int tykniecia = 0;
    for (const auto& d : mock::dzwieki) if (d.czestotliwosc == 1400 && d.startUs > t0) tykniecia++;
    SPRAWDZ(tykniecia >= 3, "buzzer tyka co sekunde (>= 3 tykniecia)");
    SPRAWDZ(stanAktualny == STAN_UZBRAJANIE, "nadal UZBRAJANIE przed uplywem 5 s");
}

void tc05_anulowanie_uzbrajania() {
    doCzuwania();
    wcisnijPrzycisk();
    czekaj(1500);
    uint64_t t0 = teraz();
    wcisnijPrzycisk();
    SPRAWDZ(stanAktualny == STAN_CZUWANIE, "ponowny przycisk anuluje -> CZUWANIE");
    czekaj(300);
    SPRAWDZ(zagral(400, t0, 150), "sygnal anulowania 400 Hz slyszalny >= 150 ms");
    SPRAWDZ(mock::wyjscia[P_LED_Z] == HIGH && mock::wyjscia[P_LED_C] == LOW, "zielona ON, czerwona OFF");
    czekaj(6000);
    SPRAWDZ(stanAktualny == STAN_CZUWANIE, "po anulowaniu system sie nie uzbraja");
}

void tc06_uzbrojony() {
    doCzuwania();
    wcisnijPrzycisk();
    uint64_t t0 = teraz();
    long dt = czekajNa([] { return stanAktualny == STAN_UZBROJONY; }, 6000);
    SPRAWDZ(dt >= 4700 && dt <= 5100, "uzbrojenie po 5 s od wcisniecia");
    czekaj(400);
    SPRAWDZ(mock::wyjscia[P_LED_Z] == LOW && mock::wyjscia[P_LED_C] == HIGH, "zielona OFF, czerwona ON");
    SPRAWDZ(zagral(1200, t0, 70), "potwierdzenie uzbrojenia: ton 1200 Hz >= 70 ms");
    SPRAWDZ(zagral(1600, t0, 100), "potwierdzenie uzbrojenia: ton 1600 Hz >= 100 ms");
    SPRAWDZ(wierszZawiera(0, "UZBROJONY"), "LCD: caly napis UZBROJONY widoczny");
    SPRAWDZ(wierszZawiera(1, "Monitorowanie"), "LCD: Monitorowanie...");
    SPRAWDZ(mock::aktualnaCzestotliwosc() == 0, "po potwierdzeniu buzzer cichnie");
    if (bledy) wypiszLcd();
}

void tc07_rozbrojenie() {
    doUzbrojenia();
    uint64_t t0 = teraz();
    wcisnijPrzycisk();
    SPRAWDZ(stanAktualny == STAN_CZUWANIE, "przycisk w UZBROJONY -> CZUWANIE");
    czekaj(200);
    SPRAWDZ(zagral(600, t0, 120), "sygnal rozbrojenia 600 Hz slyszalny >= 120 ms");
    SPRAWDZ(mock::wyjscia[P_LED_Z] == HIGH && mock::wyjscia[P_LED_C] == LOW, "zielona ON, czerwona OFF");
}

void tc08_wykrycie_ruchu() {
    doUzbrojenia();
    mock::wejscia[P_PIR] = HIGH;
    long dt = czekajNa([] { return stanAktualny == STAN_ALARM; }, 500);
    SPRAWDZ(dt >= 0 && dt <= 50, "reakcja na ruch w czasie <= 50 ms");
    mock::wejscia[P_PIR] = LOW;
    std::set<unsigned> czestotliwosci;
    int ciszaMs = 0, zmianyLed = 0, poprzedni = mock::wyjscia[P_LED_C];
    for (int i = 0; i < 2000; i++) {
        krok();
        unsigned f = mock::aktualnaCzestotliwosc();
        if (f == 0) ciszaMs++; else czestotliwosci.insert(f);
        if (mock::wyjscia[P_LED_C] != poprzedni) { zmianyLed++; poprzedni = mock::wyjscia[P_LED_C]; }
    }
    SPRAWDZ(czestotliwosci.count(900) && czestotliwosci.count(1400), "syrena dwutonowa 900/1400 Hz");
    SPRAWDZ(ciszaMs <= 5, "syrena gra bez przerw");
    SPRAWDZ(zmianyLed >= 9 && zmianyLed <= 13, "czerwona LED miga co ~180 ms");
    SPRAWDZ(wierszZawiera(0, "ALARM") && wierszZawiera(1, "intruza"), "LCD: ALARM / Wykryto intruza!");
    SPRAWDZ(mock::serial.find("nr: 1") != std::string::npos, "log szeregowy z numerem zdarzenia");
}

void tc09_filtr_zaklocen_pir() {
    doUzbrojenia();
    ruchPIR(5);              // szpilka zakłócenia 5 ms
    czekaj(300);
    SPRAWDZ(stanAktualny == STAN_UZBROJONY, "szpilka 5 ms nie wywoluje alarmu");
    ruchPIR(15);             // krótki impuls 15 ms
    czekaj(300);
    SPRAWDZ(stanAktualny == STAN_UZBROJONY, "impuls 15 ms nie wywoluje alarmu");
    ruchPIR(80);             // prawdziwy ruch
    czekaj(50);
    SPRAWDZ(stanAktualny == STAN_ALARM, "impuls 80 ms wywoluje alarm");
}

void tc10_kasowanie_alarmu() {
    doAlarmu();
    czekaj(1000);
    uint64_t t0 = teraz();
    wcisnijPrzycisk();
    SPRAWDZ(stanAktualny == STAN_CZUWANIE, "przycisk w ALARM -> CZUWANIE");
    czekaj(400);
    SPRAWDZ(zagral(500, t0, 200), "sygnal skasowania 500 Hz slyszalny >= 200 ms");
    SPRAWDZ(mock::aktualnaCzestotliwosc() == 0, "syrena wylaczona");
    SPRAWDZ(mock::wyjscia[P_LED_Z] == HIGH && mock::wyjscia[P_LED_C] == LOW, "zielona ON, czerwona OFF");
}

void tc11_limit_syreny_30s() {
    doAlarmu();
    long dt = czekajNa([] { return stanAktualny == STAN_PAMIEC_ALARMU; }, 31000);
    SPRAWDZ(dt >= 29900 && dt <= 30100, "po 30 s przejscie do PAMIEC_ALARMU");
    czekaj(50);
    SPRAWDZ(mock::aktualnaCzestotliwosc() == 0, "syrena wyciszona");
    SPRAWDZ(wierszZawiera(0, "BYL ALARM") && wierszZawiera(0, "x1"), "LCD: BYL ALARM x1 (licznik widoczny)");
    int zmianyLed = 0, poprzedni = mock::wyjscia[P_LED_C];
    for (int i = 0; i < 3000; i++) {
        krok();
        if (mock::wyjscia[P_LED_C] != poprzedni) { zmianyLed++; poprzedni = mock::wyjscia[P_LED_C]; }
    }
    SPRAWDZ(zmianyLed >= 3 && zmianyLed <= 5, "czerwona LED wolno miga (~700 ms)");
    if (bledy) wypiszLcd();
}

void tc12_kasowanie_pamieci_i_licznik() {
    doAlarmu();
    czekajNa([] { return stanAktualny == STAN_PAMIEC_ALARMU; }, 31000);
    uint64_t t0 = teraz();
    wcisnijPrzycisk();
    SPRAWDZ(stanAktualny == STAN_CZUWANIE, "przycisk w PAMIEC_ALARMU -> CZUWANIE");
    czekaj(200);
    SPRAWDZ(zagral(800, t0, 90), "sygnal skasowania pamieci 800 Hz slyszalny >= 90 ms");
    // Drugi alarm -> licznik = 2
    wcisnijPrzycisk();
    czekajNa([] { return stanAktualny == STAN_UZBROJONY; }, 6000);
    czekaj(300);
    ruchPIR(200);
    czekajNa([] { return stanAktualny == STAN_PAMIEC_ALARMU; }, 31000);
    SPRAWDZ(wierszZawiera(0, "x2"), "licznik zdarzen = 2 po drugim alarmie");
    if (bledy) wypiszLcd();
}

void tc13_debouncing() {
    doCzuwania();
    // 20 ms drgań styków, potem stabilne wciśnięcie i drgania przy puszczeniu
    for (int i = 0; i < 20; i++) { mock::wejscia[P_PRZYCISK] = (i % 2) ? HIGH : LOW; krok(); }
    mock::wejscia[P_PRZYCISK] = LOW;
    czekaj(150);
    for (int i = 0; i < 20; i++) { mock::wejscia[P_PRZYCISK] = (i % 2) ? LOW : HIGH; krok(); }
    mock::wejscia[P_PRZYCISK] = HIGH;
    czekaj(200);
    SPRAWDZ(stanAktualny == STAN_UZBRAJANIE, "drgajacy przycisk = dokladnie jedno zdarzenie");
}

void tc14_brak_delay_w_petli() {
    start();
    unsigned poSetup = mock::licznikDelay;
    czekajNa([] { return stanAktualny == STAN_CZUWANIE; }, 4000);
    wcisnijPrzycisk();
    czekajNa([] { return stanAktualny == STAN_UZBROJONY; }, 6000);
    ruchPIR(200);
    czekaj(1000);
    wcisnijPrzycisk();
    czekaj(500);
    SPRAWDZ(mock::licznikDelay == poSetup, "brak wywolan delay() po setup() (petla bezblokowa)");
    if (mock::licznikDelay != poSetup)
        std::printf("      (wywolan delay() w petli: %u)\n", mock::licznikDelay - poSetup);
}

void tc15_lcd_miesci_sie_na_ekranie() {
    start();
    lcd.wyczyscStatystyki();
    czekajNa([] { return stanAktualny == STAN_CZUWANIE; }, 4000);
    wcisnijPrzycisk();
    czekajNa([] { return stanAktualny == STAN_UZBROJONY; }, 6000);
    czekaj(200);
    ruchPIR(200);
    czekajNa([] { return stanAktualny == STAN_PAMIEC_ALARMU; }, 31000);
    czekaj(200);
    SPRAWDZ(lcd.zapisyPozaEkranem == 0, "zaden tekst nie wychodzi poza 16 kolumn");
    if (lcd.zapisyPozaEkranem)
        std::printf("      (znakow zapisanych poza ekranem: %lu)\n", lcd.zapisyPozaEkranem);
}

void tc16_lcd_bez_migotania() {
    start();
    lcd.wyczyscStatystyki();
    czekajNa([] { return stanAktualny == STAN_CZUWANIE; }, 4000);
    unsigned long zapisyKalibracja = lcd.licznikZapisow;
    lcd.wyczyscStatystyki();
    czekaj(5000);  // spoczynek w CZUWANIE
    SPRAWDZ(zapisyKalibracja <= 300, "kalibracja: LCD odswiezany tylko przy zmianie paska");
    SPRAWDZ(lcd.licznikZapisow == 0, "CZUWANIE: brak zbednych zapisow do LCD");
    if (zapisyKalibracja > 300)
        std::printf("      (znakow wyslanych do LCD w czasie kalibracji: %lu)\n", zapisyKalibracja);
}

void tc17_przepelnienie_millis() {
    mock::reset();
    mock::przesuniecieMillis = 0xFFFFFFFFUL - 6000; // licznik przekręci się w trakcie uzbrajania
    setup();
    czekajNa([] { return stanAktualny == STAN_CZUWANIE; }, 4000);
    czekaj(200);
    wcisnijPrzycisk();
    long dt = czekajNa([] { return stanAktualny == STAN_UZBROJONY; }, 7000);
    SPRAWDZ(dt >= 4700 && dt <= 5100, "uzbrojenie po 5 s mimo przepelnienia millis()");
    czekaj(300);
    ruchPIR(200);
    SPRAWDZ(stanAktualny == STAN_ALARM, "alarm dziala po przepelnieniu millis()");
}

// ============================================================================
// URUCHOMIENIE
// ============================================================================
struct PrzypadekTestowy {
    const char* id;
    const char* nazwa;
    void (*funkcja)();
};

static const PrzypadekTestowy TESTY[] = {
    {"TC-01", "Kalibracja PIR po wlaczeniu zasilania", tc01_kalibracja},
    {"TC-02", "Ruch i przycisk ignorowane w kalibracji", tc02_pir_i_przycisk_w_kalibracji},
    {"TC-03", "Ruch ignorowany w stanie CZUWANIE", tc03_pir_w_czuwaniu},
    {"TC-04", "Uzbrajanie: odliczanie, pulsowanie, tykanie", tc04_uzbrajanie},
    {"TC-05", "Anulowanie uzbrajania", tc05_anulowanie_uzbrajania},
    {"TC-06", "Przejscie w UZBROJONY + potwierdzenie", tc06_uzbrojony},
    {"TC-07", "Rozbrojenie bez alarmu", tc07_rozbrojenie},
    {"TC-08", "Wykrycie ruchu -> ALARM (syrena, LED, LCD)", tc08_wykrycie_ruchu},
    {"TC-09", "Filtr zaklocen wejscia PIR", tc09_filtr_zaklocen_pir},
    {"TC-10", "Skasowanie alarmu przyciskiem", tc10_kasowanie_alarmu},
    {"TC-11", "Limit syreny 30 s -> PAMIEC_ALARMU", tc11_limit_syreny_30s},
    {"TC-12", "Kasowanie pamieci + licznik zdarzen", tc12_kasowanie_pamieci_i_licznik},
    {"TC-13", "Debouncing przycisku", tc13_debouncing},
    {"TC-14", "Brak blokujacego delay() w petli", tc14_brak_delay_w_petli},
    {"TC-15", "Teksty LCD mieszcza sie w 16 kolumnach", tc15_lcd_miesci_sie_na_ekranie},
    {"TC-16", "Brak migotania / zbednych zapisow LCD", tc16_lcd_bez_migotania},
    {"TC-17", "Odpornosc na przepelnienie millis()", tc17_przepelnienie_millis},
};

int main(int argc, char** argv) {
    const char* filtr = (argc > 1) ? argv[1] : nullptr;
    int zaliczone = 0, niezaliczone = 0;
    std::printf("Testy firmware: %s\n\n", SZKIC);
    for (const auto& t : TESTY) {
        if (filtr && std::strcmp(filtr, t.id) != 0) continue;
        std::fflush(stdout);
        int rura[2];
        if (pipe(rura) != 0) return 2;
        pid_t pid = fork();
        if (pid == 0) {
            // Proces potomny: czyste zmienne globalne szkicu, wyjście do rury
            close(rura[0]);
            dup2(rura[1], STDOUT_FILENO);
            bledy = 0;
            t.funkcja();
            std::fflush(stdout);
            _exit(bledy ? 1 : 0);
        }
        close(rura[1]);
        std::string szczegoly;
        char bufor[512];
        ssize_t n;
        while ((n = read(rura[0], bufor, sizeof(bufor))) > 0) szczegoly.append(bufor, (size_t)n);
        close(rura[0]);
        int status = 0;
        waitpid(pid, &status, 0);
        bool ok = WIFEXITED(status) && WEXITSTATUS(status) == 0;
        std::printf("  [%s] %s  %s\n%s", ok ? " OK " : "FAIL", t.id, t.nazwa, szczegoly.c_str());
        ok ? zaliczone++ : niezaliczone++;
    }
    std::printf("\nWynik: %d zaliczonych, %d niezaliczonych\n", zaliczone, niezaliczone);
    return niezaliczone ? 1 : 0;
}
