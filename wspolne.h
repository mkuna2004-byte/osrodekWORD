#ifndef WSPOLNE_H
#define WSPOLNE_H

// stale i struktury uzywane przez wiecej niz jeden program

#include <ctime>

#include <sys/types.h>

// limit przez torusa
const int MAKS_KANDYDATOW = 1000;

// najwieksza dozwolona wartosc czasu w sekundach
const int MAKS_CZAS = 6000;

const int PELNOLETNOSC = 18;
const int LICZBA_TUR = 2;
const int LICZBA_KOMISJI = 2;
const int OSOBY_W_KOMISJI = 3;
const int MIEJSCA_W_SALI = 3;

// razem 26 + 24 + 24 = 74 pytania
const int PYTANIA_PRZEWODNICZACEGO = 26;
const int PYTANIA_CZLONKA = 24;
const int LICZBA_PYTAN = PYTANIA_PRZEWODNICZACEGO + (OSOBY_W_KOMISJI - 1) * PYTANIA_CZLONKA;

const int PROG_TEORII = 84;     // od tylu procent teoria jest zaliczona

// zadania na egzaminie praktycznym, w tej kolejnosci
const int LICZBA_ZADAN = 2;
const char* const NAZWY_ZADAN[LICZBA_ZADAN] = {"plac", "miasto"};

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

// dane, ktore kandydat losuje po przyjsciu
struct Kandydat {
    pid_t pid;
    int wiek;
    bool ma_teorie;     // zdal teorie wczesniej, zdaje tylko praktyke
    int wiedza;         // poziom wiedzy w procentach, wokol niego losujemy oceny
};

// dane widoczne dla wszystkich procesow
struct PamiecDzielona {
    Parametry parametry;
    struct timespec start;              // poczatek symulacji, wspolny dla logow
    bool ewakuacja;                     // byl sygnal 1, kandydaci wychodza
    bool koniec_dnia;                   // minelo Tk
    bool tury_zakonczone;               // po T2 nikt juz nie wejdzie na teorie
    bool zamknieta[LICZBA_KOMISJI];     // komisja dostala sygnal 2

    Kandydat kandydaci[MAKS_KANDYDATOW];    // indeks to numer kandydata
    int przed_budynkiem[MAKS_KANDYDATOW];   // numery czekajacych, w kolejnosci przyjscia
    int liczba_przed_budynkiem;
    int do_teorii[MAKS_KANDYDATOW];         // wszyscy dopuszczeni, w kolejnosci wchodzenia do sal
    int liczba_do_teorii;
    int wpuszczeni_do_teorii;               // tylu z poczatku listy juz weszlo do sal albo poszlo do domu
    int zajete[LICZBA_KOMISJI];             // ile osob jest w sali kazdej komisji
};

// rodzaje wiadomosci
const int KONIEC = 1;           // dyrektor kaze zakonczyc prace
const int ODMOWA = 2;           // kandydat jest niepelnoletni
const int DO_DOMU = 3;          // kandydat ma wyjsc bez egzaminu
const int WEJDZ = 4;            // kandydat wchodzi do sali, wartosc = numer komisji
const int PROSBA_O_PYTANIA = 5; // kandydat prosi osobe z komisji o pytania
const int PYTANIA = 6;          // paczka pytan dla kandydata, wartosc = liczba pytan
const int MAM_TEORIE = 7;       // kandydat zglasza przewodniczacemu zdana teorie
const int POTWIERDZENIE = 8;    // przewodniczacy uznaje zdana teorie
const int ODPOWIEDZI = 9;       // kandydat odpowiedzial na pytania tej osoby
const int WYNIK_TEORII = 10;    // ocena koncowa od przewodniczacego, wartosc = procent
const int PROSBA_O_PRAKTYKE = 11;   // kandydat prosi o dowolnego wolnego egzaminatora
const int ZADANIE = 12;             // egzaminator kaze wykonac zadanie, wartosc = numer zadania
const int WYKONANE = 13;            // kandydat skonczyl zadanie
const int WYNIK_PRAKTYKI = 14;      // wartosc = 1 zaliczona, 0 niezaliczona

// 12 bajtow
struct Tresc {
    int rodzaj;     // czego dotyczy wiadomosc
    int nadawca;    // numer tego, kto wysyla
    int wartosc;    // np. numer komisji albo wynik
};

// wiadomosc w kolejce, typ musi byc pierwszy i wiekszy od 0
struct Wiadomosc {
    long typ;       // adresat
    Tresc tresc;
};

#endif
