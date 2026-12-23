#ifndef WSPOLNE_H
#define WSPOLNE_H

// stale i struktury uzywane przez wiecej niz jeden program

// parametry w sekundach
// wartosci domyslne
struct Parametry {
    int N  = 50;    // liczba kandydatow
    int K  = 3;     // liczba egzaminatorow
    int Tp = 0;     // otwarcie
    int T1 = 5;     // pierwsza tura teorii
    int T2 = 15;    // druga tura
    int Tk = 60;    // zamkniecie
    int Ti = 2;     // najdluzszy czas przygotowania odpowiedzi (kandydat losuje 0-Ti)
};

#endif
