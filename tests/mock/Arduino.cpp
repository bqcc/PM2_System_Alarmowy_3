#include "Arduino.h"
#include <climits>

namespace mock {
uint64_t teraz_us = 0;
uint32_t przesuniecieMillis = 0;
int wejscia[20];
int wyjscia[20];
int trybPinu[20];
unsigned licznikDelay = 0;
unsigned long sumaDelayMs = 0;
std::vector<Dzwiek> dzwieki;
std::string serial;

void reset() {
    teraz_us = 0; przesuniecieMillis = 0;
    for (int i = 0; i < 20; i++) { wejscia[i] = LOW; wyjscia[i] = LOW; trybPinu[i] = INPUT; }
    licznikDelay = 0; sumaDelayMs = 0;
    dzwieki.clear(); serial.clear();
}

void zamknijDzwiek(uint64_t kiedyUs) {
    if (!dzwieki.empty() && dzwieki.back().koniecUs == UINT64_MAX) {
        Dzwiek& d = dzwieki.back();
        d.koniecUs = (d.planowanyKoniecUs < kiedyUs) ? d.planowanyKoniecUs : kiedyUs;
    }
}

uint64_t czasTrwaniaUs(const Dzwiek& d) {
    uint64_t koniec = d.koniecUs;
    if (koniec == UINT64_MAX) koniec = (d.planowanyKoniecUs < teraz_us) ? d.planowanyKoniecUs : teraz_us;
    return koniec - d.startUs;
}

unsigned aktualnaCzestotliwosc() {
    if (dzwieki.empty()) return 0;
    const Dzwiek& d = dzwieki.back();
    if (d.koniecUs != UINT64_MAX) return 0;
    if (teraz_us >= d.planowanyKoniecUs) return 0;
    return d.czestotliwosc;
}
} // namespace mock

MockSerial Serial;

unsigned long millis() { return (uint32_t)(mock::przesuniecieMillis + (uint32_t)(mock::teraz_us / 1000)); }
unsigned long micros() { return (uint32_t)(mock::przesuniecieMillis * 1000u + (uint32_t)mock::teraz_us); }
void delay(unsigned long ms) { mock::licznikDelay++; mock::sumaDelayMs += ms; mock::teraz_us += ms * 1000ULL; }
void delayMicroseconds(unsigned int us) { mock::teraz_us += us; }
void pinMode(uint8_t pin, uint8_t mode) {
    mock::trybPinu[pin] = mode;
    if (mode == INPUT_PULLUP) mock::wejscia[pin] = HIGH;
}
void digitalWrite(uint8_t pin, uint8_t val) { mock::wyjscia[pin] = val ? HIGH : LOW; }
int digitalRead(uint8_t pin) {
    return (mock::trybPinu[pin] == OUTPUT) ? mock::wyjscia[pin] : mock::wejscia[pin];
}
void tone(uint8_t pin, unsigned int frequency, unsigned long duration) {
    mock::zamknijDzwiek(mock::teraz_us);
    mock::Dzwiek d;
    d.pin = pin; d.czestotliwosc = frequency; d.startUs = mock::teraz_us; d.koniecUs = UINT64_MAX;
    d.planowanyKoniecUs = duration ? mock::teraz_us + duration * 1000ULL : UINT64_MAX;
    mock::dzwieki.push_back(d);
}
void noTone(uint8_t) { mock::zamknijDzwiek(mock::teraz_us); }
