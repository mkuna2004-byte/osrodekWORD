#include "parametry.h"

#include <cerrno>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <string>

static const int LICZBA_PARAMETROW = 7;

[[noreturn]] static void pokaz_uzycie(const char* program)
{
    fprintf(stderr, "Uzycie: %s [N K Tp T1 T2 Tk Ti]\n", program);
    fprintf(stderr, "  N          liczba kandydatow\n");
    fprintf(stderr, "  K          liczba egzaminatorow\n");
    fprintf(stderr, "  Tp, Tk     otwarcie i zamkniecie osrodka\n");
    fprintf(stderr, "  T1, T2     poczatek pierwszej i drugiej tury teorii\n");
    fprintf(stderr, "  Ti         najdluzszy czas przygotowania odpowiedzi (kandydat losuje 0-Ti)\n");
    fprintf(stderr, "Czasy podaje sie w sekundach od startu programu.\n");
    fprintf(stderr, "Bez parametrow program uzywa wartosci domyslnych.\n");
    exit(EXIT_FAILURE);
}

static int wczytaj_liczbe(const char* tekst, const char* nazwa)
{
    char* koniec;
    errno = 0;
    long liczba = strtol(tekst, &koniec, 10);

    if (koniec == tekst || *koniec != '\0') {
        fprintf(stderr, "Blad: %s = \"%s\" nie jest liczba calkowita\n", nazwa, tekst);
        exit(EXIT_FAILURE);
    }

    if (errno == ERANGE || liczba < INT_MIN || liczba > INT_MAX) {
        fprintf(stderr, "Blad: %s = %s jest poza zakresem\n", nazwa, tekst);
        exit(EXIT_FAILURE);
    }

    return static_cast<int>(liczba);
}

Parametry parametry_wczytaj(int argc, char* argv[])
{
    Parametry p;

    if (argc == 1)
        return p;

    if (argc != LICZBA_PARAMETROW + 1) {
        fprintf(stderr, "Blad: podano %d parametrow, a potrzeba %d\n",
                argc - 1, LICZBA_PARAMETROW);
        pokaz_uzycie(argv[0]);
    }

    p.N  = wczytaj_liczbe(argv[1], "N");
    p.K  = wczytaj_liczbe(argv[2], "K");
    p.Tp = wczytaj_liczbe(argv[3], "Tp");
    p.T1 = wczytaj_liczbe(argv[4], "T1");
    p.T2 = wczytaj_liczbe(argv[5], "T2");
    p.Tk = wczytaj_liczbe(argv[6], "Tk");
    p.Ti = wczytaj_liczbe(argv[7], "Ti");
    return p;
}

std::string parametry_opis(const Parametry& p)
{
    return "N=" + std::to_string(p.N) + " K=" + std::to_string(p.K)
         + " Tp=" + std::to_string(p.Tp) + " T1=" + std::to_string(p.T1)
         + " T2=" + std::to_string(p.T2) + " Tk=" + std::to_string(p.Tk)
         + " Ti=" + std::to_string(p.Ti);
}
