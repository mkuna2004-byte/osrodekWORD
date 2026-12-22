# Kompilator i flagi (C++17, ostrzezenia, obsluga watkow)
CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -pthread

# Lista programow do zbudowania
PROGRAMY = dyrektor

all: $(PROGRAMY)

# Laczenie plikow .o w program ($@ = cel, $^ = wszystkie zaleznosci)
dyrektor: dyrektor.o bledy.o logi.o
	$(CXX) $(CXXFLAGS) -o $@ $^

# Kompilacja jednego pliku .cpp do .o ($< = pierwsza zaleznosc)
%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c -o $@ $<

# Od jakich naglowkow zaleza pliki .o
dyrektor.o: bledy.h logi.h
bledy.o: bledy.h
logi.o: logi.h bledy.h

# Usuniecie plikow, ktore powstaly przy kompilacji i uruchomieniu
clean:
	rm -f *.o $(PROGRAMY) raport.txt

.PHONY: all clean
