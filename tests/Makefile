# Testy automatyczne firmware KM3 uruchamiane na PC (Linux / macOS / WSL).
#   make          - kompilacja i uruchomienie wszystkich testów
#   make TC=TC-08 - uruchomienie pojedynczego przypadku testowego
CXX      ?= g++
CXXFLAGS ?= -std=c++17 -Wall -Wextra -Wno-unused-parameter -O1
SZKIC    ?= ../src/system_alarmowy_km3/system_alarmowy_km3.ino

all: test

test_km3: test_km3.cpp mock/Arduino.cpp mock/Arduino.h mock/LiquidCrystal.h $(SZKIC)
	$(CXX) $(CXXFLAGS) -Imock -x c++ -DSZKIC='"$(SZKIC)"' test_km3.cpp mock/Arduino.cpp -o $@

test: test_km3
	./test_km3 $(TC)

clean:
	rm -f test_km3

.PHONY: all test clean
