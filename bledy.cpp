#include "bledy.h"

#include <cstdio>
#include <cstdlib>

void blad_krytyczny(const char* opis)
{
    // perror dopisuje do opisu tekst bledu odpowiadajacy wartosci errno
    perror(opis);
    exit(EXIT_FAILURE);
}
