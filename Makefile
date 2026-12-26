CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -pthread

# lista programow do zbudowania
PROGRAMY = dyrektor komisja egzaminator

# moduly uzywane przez kazdy program
MODULY = bledy.o logi.o parametry.o ipc.o

all: $(PROGRAMY)

dyrektor: dyrektor.o procesy.o $(MODULY)
	$(CXX) $(CXXFLAGS) -o $@ $^

komisja: komisja.o $(MODULY)
	$(CXX) $(CXXFLAGS) -o $@ $^

egzaminator: egzaminator.o $(MODULY)
	$(CXX) $(CXXFLAGS) -o $@ $^

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c -o $@ $<

dyrektor.o: ipc.h logi.h parametry.h procesy.h wspolne.h
komisja.o: ipc.h logi.h parametry.h wspolne.h
egzaminator.o: ipc.h logi.h parametry.h wspolne.h
bledy.o: bledy.h
logi.o: logi.h bledy.h
parametry.o: parametry.h wspolne.h bledy.h
ipc.o: ipc.h wspolne.h bledy.h
procesy.o: procesy.h bledy.h

clean:
	rm -f *.o $(PROGRAMY) raport.txt

.PHONY: all clean
