CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -pthread

# lista programow do zbudowania
PROGRAMY = dyrektor

all: $(PROGRAMY)

dyrektor: dyrektor.o bledy.o logi.o parametry.o ipc.o
	$(CXX) $(CXXFLAGS) -o $@ $^

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c -o $@ $<

dyrektor.o: ipc.h logi.h parametry.h wspolne.h
bledy.o: bledy.h
logi.o: logi.h bledy.h
parametry.o: parametry.h wspolne.h bledy.h
ipc.o: ipc.h wspolne.h bledy.h

clean:
	rm -f *.o $(PROGRAMY) raport.txt

.PHONY: all clean
