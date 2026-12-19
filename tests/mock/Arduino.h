/**
 * @file Arduino.h (makieta / mock)
 * @brief Minimalna makieta rdzenia Arduino do testów automatycznych na komputerze PC.
 * @details Pozwala skompilować szkic .ino zwykłym kompilatorem g++ i sterować
 *          wirtualnym czasem, pinami wejściowymi oraz rejestrować stan wyjść
 *          (diody LED, buzzer, port szeregowy). Nie jest częścią firmware.
 */
#pragma once

#include <cstdint>
#include <cstddef>
#include <string>
#include <vector>
#include <sstream>

typedef uint8_t byte;

#define HIGH 0x1
#define LOW  0x0
#define INPUT        0x0
#define OUTPUT       0x1
#define INPUT_PULLUP 0x2

class __FlashStringHelper;
#define F(s) (reinterpret_cast<const __FlashStringHelper*>(s))

namespace mock {

/// Jeden odcinek czasu, w którym buzzer faktycznie wydawał dźwięk.
struct Dzwiek {
    uint8_t  pin;
    unsigned czestotliwosc;
    uint64_t startUs;
    uint64_t koniecUs;    // UINT64_MAX = nadal gra
    uint64_t planowanyKoniecUs; // z parametru duration funkcji tone()
};

extern uint64_t teraz_us;          // czas wirtualny od startu testu
extern uint32_t przesuniecieMillis; // offset do testu przepełnienia millis()
extern int  wejscia[20];           // poziomy wymuszane z testu na pinach wejściowych
extern int  wyjscia[20];           // poziomy ustawiane przez digitalWrite
extern int  trybPinu[20];
extern unsigned licznikDelay;      // liczba wywołań delay() (blokowanie)
extern unsigned long sumaDelayMs;
extern std::vector<Dzwiek> dzwieki;
extern std::string serial;

void reset();
void zamknijDzwiek(uint64_t kiedyUs);
unsigned aktualnaCzestotliwosc(); // 0 = cisza
uint64_t czasTrwaniaUs(const Dzwiek& d);

} // namespace mock

unsigned long millis();
unsigned long micros();
void delay(unsigned long ms);
void delayMicroseconds(unsigned int us);
void pinMode(uint8_t pin, uint8_t mode);
void digitalWrite(uint8_t pin, uint8_t val);
int  digitalRead(uint8_t pin);
void tone(uint8_t pin, unsigned int frequency, unsigned long duration = 0);
void noTone(uint8_t pin);

class MockSerial {
public:
    void begin(unsigned long) {}
    template <typename T> size_t print(const T& v) {
        std::ostringstream os; os << v; mock::serial += os.str(); return os.str().size();
    }
    size_t print(const __FlashStringHelper* s) { return print(reinterpret_cast<const char*>(s)); }
    size_t print(const char* s) { mock::serial += s; return std::string(s).size(); }
    template <typename T> size_t println(const T& v) { size_t n = print(v); mock::serial += "\n"; return n + 1; }
    size_t println() { mock::serial += "\n"; return 1; }
};
extern MockSerial Serial;
