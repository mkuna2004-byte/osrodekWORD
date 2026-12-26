#include "parametry.h"
#include "bledy.h"

#include <cerrno>
#include <climits>
#include <cstdio>
#include <cstdlib>
#include <string>

#include <sys/resource.h>

static const int LICZBA_PARAMETROW = 7;

// dyrektor (3 watki) + generator (1) + 2 komisje po 4 watki
static const int POZOSTALE_ZADANIA = 12;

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

int parametry_liczba(const char* tekst, const char* nazwa)
{
    bool dobry_poczatek = (tekst[0] >= '0' && tekst[0] <= '9') || tekst[0] == '-';

    char* koniec;
    errno = 0;
    long liczba = strtol(tekst, &koniec, 10);

    if (!dobry_poczatek || koniec == tekst || *koniec != '\0') {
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

    p.N  = parametry_liczba(argv[1], "N");
    p.K  = parametry_liczba(argv[2], "K");
    p.Tp = parametry_liczba(argv[3], "Tp");
    p.T1 = parametry_liczba(argv[4], "T1");
    p.T2 = parametry_liczba(argv[5], "T2");
    p.Tk = parametry_liczba(argv[6], "Tk");
    p.Ti = parametry_liczba(argv[7], "Ti");
    return p;
}

// sprawdza, czy zmiescimy sie w limicie procesow i watkow uzytkownika
static void sprawdz_limit_procesow(const Parametry& p)
{
    struct rlimit limit;
    if (getrlimit(RLIMIT_NPROC, &limit) == -1)
        blad_krytyczny("getrlimit");

    if (limit.rlim_cur == RLIM_INFINITY)
        return;

    // rlim_t jest wiekszy niz int, wiec suma sie nie przepelni
    rlim_t potrzeba = static_cast<rlim_t>(p.N) + p.K + POZOSTALE_ZADANIA;
    if (potrzeba > limit.rlim_cur) {
        fprintf(stderr, "Blad: potrzeba %llu procesow i watkow, a limit wynosi %llu"
                        " (zmniejsz N lub K)\n",
                static_cast<unsigned long long>(potrzeba),
                static_cast<unsigned long long>(limit.rlim_cur));
        exit(EXIT_FAILURE);
    }
}

void parametry_sprawdz(const Parametry& p)
{
    if (p.N < 1 || p.N > MAKS_KANDYDATOW) {
        fprintf(stderr, "Blad: N (%d) musi byc od 1 do %d\n", p.N, MAKS_KANDYDATOW);
        exit(EXIT_FAILURE);
    }
    if (p.K < 1) {
        fprintf(stderr, "Blad: K (%d) musi byc co najmniej 1\n", p.K);
        exit(EXIT_FAILURE);
    }
    if (p.Tp < 0) {
        fprintf(stderr, "Blad: Tp (%d) nie moze byc ujemne\n", p.Tp);
        exit(EXIT_FAILURE);
    }
    if (p.T1 < p.Tp) {
        fprintf(stderr, "Blad: T1 (%d) nie moze byc przed Tp (%d)\n", p.T1, p.Tp);
        exit(EXIT_FAILURE);
    }
    if (p.T2 <= p.T1) {
        fprintf(stderr, "Blad: T2 (%d) musi byc po T1 (%d)\n", p.T2, p.T1);
        exit(EXIT_FAILURE);
    }
    if (p.Tk <= p.T2) {
        fprintf(stderr, "Blad: Tk (%d) musi byc po T2 (%d)\n", p.Tk, p.T2);
        exit(EXIT_FAILURE);
    }
    if (p.Tk > MAKS_CZAS) {
        fprintf(stderr, "Blad: Tk (%d) nie moze byc wieksze niz %d\n", p.Tk, MAKS_CZAS);
        exit(EXIT_FAILURE);
    }
    if (p.Ti < 0 || p.Ti > MAKS_CZAS) {
        fprintf(stderr, "Blad: Ti (%d) musi byc od 0 do %d\n", p.Ti, MAKS_CZAS);
        exit(EXIT_FAILURE);
    }

    sprawdz_limit_procesow(p);
}

std::string parametry_opis(const Parametry& p)
{
    return "N=" + std::to_string(p.N) + " K=" + std::to_string(p.K)
         + " Tp=" + std::to_string(p.Tp) + " T1=" + std::to_string(p.T1)
         + " T2=" + std::to_string(p.T2) + " Tk=" + std::to_string(p.Tk)
         + " Ti=" + std::to_string(p.Ti);
}
