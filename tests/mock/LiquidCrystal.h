/**
 * @file LiquidCrystal.h (makieta / mock)
 * @brief Makieta sterownika HD44780 16x2 rejestrująca zawartość ekranu.
 * @details Model pamięci DDRAM: każdy wiersz ma 40 komórek, widoczne jest
 *          pierwsze 16 kolumn. Zapis poza kolumną 15 jest zliczany jako błąd
 *          (tekst "ucieka" poza ekran i nie jest widoczny dla użytkownika).
 */
#pragma once
#include "Arduino.h"

class LiquidCrystal {
public:
    static const int KOLUMNY_DDRAM = 40;
    static const int KOLUMNY_WIDOCZNE = 16;

    LiquidCrystal(uint8_t, uint8_t, uint8_t, uint8_t, uint8_t, uint8_t) { wyczyscStatystyki(); clear(); }

    void begin(uint8_t, uint8_t) {}
    void clear() {
        for (int r = 0; r < 2; r++)
            for (int c = 0; c < KOLUMNY_DDRAM; c++) ddram[r][c] = ' ';
        kol = 0; wiersz = 0; licznikClear++;
    }
    void setCursor(uint8_t c, uint8_t r) { kol = c; wiersz = r & 1; }
    void createChar(uint8_t id, uint8_t*) { if (id < 8) znakiCgram[id] = true; }

    size_t write(uint8_t ch) {
        if (kol >= KOLUMNY_WIDOCZNE) zapisyPozaEkranem++;
        if (kol < KOLUMNY_DDRAM) ddram[wiersz][kol] = (char)ch;
        kol++; licznikZapisow++;
        return 1;
    }
    size_t print(const char* s) { size_t n = 0; while (*s) n += write((uint8_t)*s++); return n; }
    size_t print(char c) { return write((uint8_t)c); }
    size_t print(int v)            { return print(std::to_string(v).c_str()); }
    size_t print(unsigned int v)   { return print(std::to_string(v).c_str()); }
    size_t print(long v)           { return print(std::to_string(v).c_str()); }
    size_t print(unsigned long v)  { return print(std::to_string(v).c_str()); }

    /// Widoczna (pierwsze 16 kolumn) zawartość wiersza; znaki CGRAM 0..7 jako '#0'..'#7' -> '\x00'..'\x07'.
    std::string wiersz_(int r) const { return std::string(ddram[r], KOLUMNY_WIDOCZNE); }
    /// Zawartość czytelna dla człowieka: ikony CGRAM zastąpione przez '@'.
    std::string tekst(int r) const {
        std::string s = wiersz_(r);
        for (auto& ch : s) if ((unsigned char)ch < 8) ch = '@';
        return s;
    }
    void wyczyscStatystyki() { licznikZapisow = 0; licznikClear = 0; zapisyPozaEkranem = 0; }

    char ddram[2][KOLUMNY_DDRAM];
    int kol = 0, wiersz = 0;
    bool znakiCgram[8] = {false};
    unsigned long licznikZapisow = 0;
    unsigned long licznikClear = 0;
    unsigned long zapisyPozaEkranem = 0;
};
