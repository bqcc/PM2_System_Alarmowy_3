#!/usr/bin/env python3
"""
Generator diagramów czasowych (SVG) do dokumentacji KM3.

  python3 generuj_przebiegi.py

Tworzy w bieżącym katalogu:
  - przebiegi_filtr_pir.svg  - działanie programowego filtru wejścia PIR (D7)
  - przebiegi_hcsr501.svg    - wyjście czujnika HC-SR501 w trybach H i L

Nie wymaga bibliotek zewnętrznych (czysty Python 3).
"""

FONT = "DejaVu Sans, Liberation Sans, Arial, sans-serif"
KOLOR_SYGNAL = "#1565c0"
KOLOR_SIATKA = "#d0d0d0"
KOLOR_OPIS = "#333333"
KOLOR_AKCENT = "#c62828"


class Diagram:
    def __init__(self, szer, wys, t_max, x0=150, x1=None):
        self.szer, self.wys, self.t_max = szer, wys, t_max
        self.x0 = x0
        self.x1 = x1 if x1 else szer - 25
        self.el = []

    def x(self, t):
        return self.x0 + (self.x1 - self.x0) * t / self.t_max

    def tekst(self, x, y, s, rozmiar=12, kotw="start", kolor=KOLOR_OPIS, waga="normal"):
        s = s.replace("&", "&amp;").replace("<", "&lt;").replace(">", "&gt;")
        self.el.append(
            f'<text x="{x:.1f}" y="{y:.1f}" font-family="{FONT}" font-size="{rozmiar}" '
            f'text-anchor="{kotw}" fill="{kolor}" font-weight="{waga}">{s}</text>')

    def linia(self, x1, y1, x2, y2, kolor=KOLOR_SIATKA, gr=1, kreska=None):
        d = f' stroke-dasharray="{kreska}"' if kreska else ""
        self.el.append(f'<line x1="{x1:.1f}" y1="{y1:.1f}" x2="{x2:.1f}" y2="{y2:.1f}" '
                       f'stroke="{kolor}" stroke-width="{gr}"{d}/>')

    def prostokat(self, x, y, w, h, wypeln, kolor="none", przezr=1.0):
        self.el.append(f'<rect x="{x:.1f}" y="{y:.1f}" width="{w:.1f}" height="{h:.1f}" '
                       f'fill="{wypeln}" fill-opacity="{przezr}" stroke="{kolor}"/>')

    def przebieg(self, y, nazwa, zbocza, h=26, kolor=KOLOR_SYGNAL, opis=None):
        """zbocza: lista (t, poziom 0/1) - poziom obowiązuje od chwili t."""
        self.tekst(12, y + 4, nazwa, 12, waga="bold")
        if opis:
            self.tekst(12, y + 18, opis, 10, kolor="#777777")
        pkt = []
        poziom = zbocza[0][1]
        pkt.append((self.x(0), y + (0 if poziom else h) - h / 2))
        for t, p in zbocza[1:]:
            xx = self.x(t)
            pkt.append((xx, y + (0 if poziom else h) - h / 2))
            pkt.append((xx, y + (0 if p else h) - h / 2))
            poziom = p
        pkt.append((self.x(self.t_max), y + (0 if poziom else h) - h / 2))
        d = " ".join(f"{a:.1f},{b:.1f}" for a, b in pkt)
        self.el.append(f'<polyline points="{d}" fill="none" stroke="{kolor}" stroke-width="2.2"/>')

    def stan(self, y, nazwa, odcinki, h=24, opis=None):
        """odcinki: lista (t_od, t_do, etykieta, kolor)."""
        self.tekst(12, y + 4, nazwa, 12, waga="bold")
        if opis:
            self.tekst(12, y + 18, opis, 10, kolor="#777777")
        for t0, t1, et, kol in odcinki:
            x0, x1 = self.x(t0), self.x(t1)
            self.el.append(f'<rect x="{x0:.1f}" y="{y - h / 2:.1f}" width="{x1 - x0:.1f}" height="{h}" '
                           f'fill="{kol}" stroke="#555" stroke-width="1"/>')
            self.tekst((x0 + x1) / 2, y + 4, et, 11, "middle")

    def os_czasu(self, y, krok, jedn, co_ile_etykieta=1):
        self.linia(self.x0, y, self.x1, y, "#555", 1)
        t, i = 0, 0
        while t <= self.t_max + 1e-9:
            xx = self.x(t)
            self.linia(xx, y, xx, y + 5, "#555")
            if i % co_ile_etykieta == 0:
                et = f"{t:g}"
                self.tekst(xx, y + 18, et, 10, "middle")
            t += krok
            i += 1
        self.tekst(self.x1, y + 32, jedn, 10, "end")

    def zapisz(self, plik):
        svg = (f'<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 {self.szer} {self.wys}" '
               f'width="{self.szer}" height="{self.wys}">\n'
               f'<rect width="100%" height="100%" fill="white"/>\n' + "\n".join(self.el) + "\n</svg>\n")
        with open(plik, "w", encoding="utf-8") as f:
            f.write(svg)
        print("zapisano", plik)


def diagram_filtru():
    d = Diagram(900, 330, 200)
    # siatka pionowa w kluczowych chwilach
    for t in (20, 25, 80, 110):
        d.linia(d.x(t), 30, d.x(t), 268, KOLOR_SIATKA, 1, "4,3")
    # okno filtru
    d.prostokat(d.x(80), 30, d.x(110) - d.x(80), 238, "#ffecb3", przezr=0.55)
    d.tekst((d.x(80) + d.x(110)) / 2, 24, "PIR_FILTR_MS = 30 ms", 11, "middle", KOLOR_AKCENT, "bold")
    d.prostokat(d.x(20), 30, d.x(25) - d.x(20), 238, "#ffcdd2", przezr=0.6)
    d.tekst(d.x(22.5), 24, "szpilka 5 ms", 11, "middle", KOLOR_AKCENT)

    d.przebieg(60, "D7 (PIR surowy)", [(0, 0), (20, 1), (25, 0), (80, 1)], opis="digitalRead(PIN_PIR)")
    d.przebieg(120, "pirStanWysoki", [(0, 0), (20, 1), (25, 0), (80, 1)], opis="pomiar od zbocza")
    d.przebieg(180, "wykryjRuchPIR()", [(0, 0), (110, 1)], opis="wynik filtru")
    d.stan(240, "Stan FSM", [(0, 110, "UZBROJONY", "#fde3e1"), (110, 200, "ALARM", "#f8b9b4")])
    d.os_czasu(285, 10, "czas [ms]", 2)
    d.zapisz("przebiegi_filtr_pir.svg")


def diagram_hcsr501():
    d = Diagram(900, 360, 20)
    T_X, T_BLOK = 3.0, 2.5
    # ruch: dwa okresy aktywności człowieka w strefie
    ruch = [(0, 0), (2, 1), (6, 0), (12, 1), (13, 0)]
    d.przebieg(55, "Ruch w strefie", ruch, opis="zdarzenia fizyczne")
    # tryb H (retrigger): wyjście HIGH od pierwszego ruchu do T_X po ostatnim ruchu
    h = [(0, 0), (2, 1), (6 + T_X, 0), (12, 1), (13 + T_X, 0)]
    d.przebieg(125, "OUT - tryb H", h, opis="powtarzalne wyzwalanie")
    # tryb L (single): impuls T_X, potem blokada, ponowne wyzwolenie jeśli ruch trwa
    t1 = 2 + T_X            # koniec 1. impulsu (5.0)
    t2 = t1 + T_BLOK        # koniec blokady (7.5) - ruch już ustał (6.0)
    l = [(0, 0), (2, 1), (t1, 0), (12, 1), (12 + T_X, 0)]
    d.przebieg(195, "OUT - tryb L", l, opis="pojedyncze wyzwolenie")
    # zaznaczenia
    d.prostokat(d.x(t1), 175, d.x(t2) - d.x(t1), 40, "#e0e0e0", przezr=0.8)
    d.tekst((d.x(t1) + d.x(t2)) / 2, 236, "blokada ≈2,5 s", 10, "middle")
    d.linia(d.x(6), 100, d.x(6 + T_X), 100, KOLOR_AKCENT, 1.5)
    d.tekst((d.x(6) + d.x(6 + T_X)) / 2, 95, "Tx po ostatnim ruchu", 10, "middle", KOLOR_AKCENT)
    d.linia(d.x(2), 168, d.x(t1), 168, KOLOR_AKCENT, 1.5)
    d.tekst((d.x(2) + d.x(t1)) / 2, 163, "Tx", 10, "middle", KOLOR_AKCENT)
    # skutek w systemie uzbrojonym
    d.stan(275, "Stan FSM", [(0, 2.03, "UZBR.", "#fde3e1"), (2.03, 20, "ALARM (zatrzaśnięty do skasowania / 30 s)", "#f8b9b4")])
    d.os_czasu(310, 1, "czas [s]  (Tx = 3 s - przykład, regulowany potencjometrem)", 2)
    d.zapisz("przebiegi_hcsr501.svg")


if __name__ == "__main__":
    diagram_filtru()
    diagram_hcsr501()
