CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -pthread

# lista programow do zbudowania
PROGRAMY = dyrektor komisja egzaminator generator kandydat

# moduly uzywane przez kazdy program
MODULY = bledy.o logi.o parametry.o ipc.o

all: $(PROGRAMY)

dyrektor: dyrektor.o procesy.o czas.o listy.o sale.o $(MODULY)
	$(CXX) $(CXXFLAGS) -o $@ $^

komisja: komisja.o losowanie.o czas.o $(MODULY)
	$(CXX) $(CXXFLAGS) -o $@ $^

egzaminator: egzaminator.o losowanie.o $(MODULY)
	$(CXX) $(CXXFLAGS) -o $@ $^

generator: generator.o procesy.o czas.o losowanie.o $(MODULY)
	$(CXX) $(CXXFLAGS) -o $@ $^

kandydat: kandydat.o losowanie.o czas.o sale.o $(MODULY)
	$(CXX) $(CXXFLAGS) -o $@ $^

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c -o $@ $<

dyrektor.o: czas.h ipc.h listy.h logi.h parametry.h procesy.h sale.h wspolne.h
komisja.o: bledy.h czas.h ipc.h logi.h losowanie.h parametry.h wspolne.h
egzaminator.o: ipc.h logi.h losowanie.h parametry.h wspolne.h
generator.o: bledy.h czas.h ipc.h logi.h losowanie.h procesy.h wspolne.h
kandydat.o: czas.h ipc.h logi.h losowanie.h parametry.h sale.h wspolne.h
bledy.o: bledy.h
logi.o: logi.h bledy.h
listy.o: listy.h bledy.h
parametry.o: parametry.h wspolne.h bledy.h
ipc.o: ipc.h wspolne.h bledy.h
procesy.o: procesy.h bledy.h czas.h
czas.o: czas.h bledy.h
losowanie.o: losowanie.h
sale.o: sale.h ipc.h wspolne.h

clean:
	rm -f *.o $(PROGRAMY) raport.txt lista_dopuszczonych.txt lista_niedopuszczonych.txt

.PHONY: all clean
