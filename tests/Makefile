# Testy automatyczne firmware KM3 uruchamiane na PC (Linux / macOS / WSL).
#   make             - kompilacja i uruchomienie wszystkich testów (wersja finalna)
#   make TC=TC-08    - uruchomienie pojedynczego przypadku testowego
#   make test-v1     - te same testy na pierwszej wersji kodu KM3 (commit 86878a8),
#                      pokazuje, że testy wykrywają jej błędy (oczekiwane: 12 FAIL)
CXX      ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -Wno-unused-parameter -O1
SZKIC    ?= ../src/system_alarmowy_km3/system_alarmowy_km3.ino
ZRODLA   = test_km3.cpp mock/Arduino.cpp mock/Arduino.h mock/LiquidCrystal.h

all: test

test_km3: $(ZRODLA) $(SZKIC)
	$(CXX) $(CXXFLAGS) -Imock -x c++ -DSZKIC='"$(SZKIC)"' test_km3.cpp mock/Arduino.cpp -o $@

test: test_km3
	./test_km3 $(TC)

# Pierwsza wersja KM3 z historii git; stałe B01110 zamieniane na 0b01110 (kompilator PC)
km3_v1.ino:
	git show 86878a8:src/system_alarmowy_km3/system_alarmowy_km3.ino | perl -pe 's/\bB([01]{5})\b/0b$$1/g' > $@

test_km3_v1: $(ZRODLA) km3_v1.ino
	$(CXX) $(CXXFLAGS) -w -Imock -x c++ -DSZKIC='"km3_v1.ino"' test_km3.cpp mock/Arduino.cpp -o $@

test-v1: test_km3_v1
	-./test_km3_v1 $(TC)

clean:
	rm -f test_km3 test_km3_v1 km3_v1.ino

.PHONY: all test test-v1 clean
