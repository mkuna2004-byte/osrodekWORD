#ifndef CZAS_H
#define CZAS_H

// obliczenia na chwilach zegara CLOCK_MONOTONIC i czekanie

#include <ctime>

// zwraca chwile pozniejsza o podana liczbe milisekund
struct timespec czas_dodaj(struct timespec chwila, int milisekundy);

// zwraca, ile zostalo do podanej chwili, a gdy juz minela, zwraca 0
struct timespec czas_pozostaly(const struct timespec& chwila);

// usypia program na podana liczbe milisekund
void czas_czekaj(int milisekundy);

#endif
