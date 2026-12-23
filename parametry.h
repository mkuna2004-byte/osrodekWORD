#ifndef PARAMETRY_H
#define PARAMETRY_H

#include <string>

#include "wspolne.h"

Parametry parametry_wczytaj(int argc, char* argv[]);

std::string parametry_opis(const Parametry& p);

#endif
