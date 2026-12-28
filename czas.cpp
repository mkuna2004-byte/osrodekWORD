#include "czas.h"
#include "bledy.h"

#include <cerrno>
#include <ctime>

static const long NANOSEKUND_W_SEKUNDZIE = 1000000000L;

struct timespec czas_dodaj(struct timespec chwila, int milisekundy)
{
    chwila.tv_sec += milisekundy / 1000;
    chwila.tv_nsec += (milisekundy % 1000) * 1000000L;

    // tv_nsec musi byc mniejsze niz sekunda
    if (chwila.tv_nsec >= NANOSEKUND_W_SEKUNDZIE) {
        chwila.tv_sec++;
        chwila.tv_nsec -= NANOSEKUND_W_SEKUNDZIE;
    }
    return chwila;
}

struct timespec czas_pozostaly(const struct timespec& chwila)
{
    struct timespec teraz;
    if (clock_gettime(CLOCK_MONOTONIC, &teraz) == -1)
        blad_krytyczny("clock_gettime");

    struct timespec wynik;
    wynik.tv_sec = chwila.tv_sec - teraz.tv_sec;
    wynik.tv_nsec = chwila.tv_nsec - teraz.tv_nsec;
    if (wynik.tv_nsec < 0) {
        wynik.tv_sec--;
        wynik.tv_nsec += NANOSEKUND_W_SEKUNDZIE;
    }

    if (wynik.tv_sec < 0) {
        wynik.tv_sec = 0;
        wynik.tv_nsec = 0;
    }
    return wynik;
}

void czas_czekaj(int milisekundy)
{
    struct timespec chwila;
    if (clock_gettime(CLOCK_MONOTONIC, &chwila) == -1)
        blad_krytyczny("clock_gettime");
    chwila = czas_dodaj(chwila, milisekundy);

    // TIMER_ABSTIME: spimy do konkretnej chwili, wiec sygnal nie wydluzy czekania
    // ta funkcja zwraca numer bledu, zamiast ustawiac errno
    int blad;
    while ((blad = clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &chwila, nullptr)) != 0) {
        if (blad != EINTR) {
            errno = blad;
            blad_krytyczny("clock_nanosleep");
        }
    }
}
