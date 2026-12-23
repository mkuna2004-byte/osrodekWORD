#include "bledy.h"

#include <cstdio>
#include <cstdlib>

void blad_krytyczny(const char* opis)
{
    perror(opis);
    exit(EXIT_FAILURE);
}
