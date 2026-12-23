#ifndef PARAMETRY_H
#define PARAMETRY_H

#include <string>

#include "wspolne.h"

Parametry parametry_wczytaj(int argc, char* argv[]);

// sprawdza zakresy, kolejnosc godzin i limit procesow, przy bledzie konczy program
void parametry_sprawdz(const Parametry& p);

std::string parametry_opis(const Parametry& p);

#endif
