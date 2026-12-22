#ifndef BLEDY_H
#define BLEDY_H

// Zglasza blad funkcji systemowej i konczy program z kodem EXIT_FAILURE.
// Wywolywac od razu po nieudanej funkcji, zanim cos innego zmieni errno.
// opis - co sie nie udalo, np. "open raport.txt"
[[noreturn]] void blad_krytyczny(const char* opis);

#endif
