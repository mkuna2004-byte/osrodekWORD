// komisja A (egzamin teoretyczny)
// watek glowny to przewodniczacy, a dwa dodatkowe watki to czlonkowie

#include "bledy.h"
#include "czas.h"
#include "ipc.h"
#include "logi.h"
#include "losowanie.h"
#include "parametry.h"
#include "wspolne.h"

#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <string>

#include <pthread.h>

// czas przygotowania pytan w milisekundach
static const int MIN_PRZYGOTOWANIE = 100;
static const int MAKS_PRZYGOTOWANIE = 500;

// jedna osoba w komisji
struct Osoba {
    long skrzynka;      // typ jej wiadomosci w KOL_KOMISJA
    int liczba_pytan;   // tyle pytan zadaje kazdemu kandydatowi
    std::string nazwa;  // do logow
};

// obsluguje kandydatow, dopoki dyrektor nie zakonczy dnia
static void pracuj(const Osoba& osoba)
{
    while (true) {
        Wiadomosc wiadomosc;
        kolejka_odbierz(KOL_KOMISJA, osoba.skrzynka, wiadomosc);
        int kandydat = wiadomosc.tresc.nadawca;

        if (wiadomosc.tresc.rodzaj == KONIEC)
            return;

        if (wiadomosc.tresc.rodzaj == PROSBA_O_PYTANIA) {
            czas_czekaj(losuj(MIN_PRZYGOTOWANIE, MAKS_PRZYGOTOWANIE));
            logi_zapisz(osoba.nazwa, "Pytania dla kandydata " + std::to_string(kandydat + 1)
                                     + ": " + std::to_string(osoba.liczba_pytan));
            kolejka_do_kandydata(kandydat, PYTANIA, osoba.liczba_pytan);
        } else if (wiadomosc.tresc.rodzaj == MAM_TEORIE) {
            // to zgloszenie dostaje tylko przewodniczacy
            logi_zapisz(osoba.nazwa, "Kandydat " + std::to_string(kandydat + 1)
                                     + " ma zdana teorie");
            kolejka_do_kandydata(kandydat, POTWIERDZENIE, 0);
        }
    }
}

// funkcja watku czlonka komisji, argument to wskaznik na jego Osoba
static void* watek_czlonka(void* argument)
{
    pracuj(*static_cast<const Osoba*>(argument));
    return nullptr;
}

static Osoba utworz_osobe(int komisja, int numer)
{
    Osoba osoba;
    osoba.skrzynka = skrzynka_komisji(komisja, numer);
    osoba.nazwa = "komisja " + std::to_string(komisja + 1);
    if (numer == PRZEWODNICZACY) {
        osoba.liczba_pytan = PYTANIA_PRZEWODNICZACEGO;
        osoba.nazwa += " przewodniczacy";
    } else {
        osoba.liczba_pytan = PYTANIA_CZLONKA;
        osoba.nazwa += " czlonek " + std::to_string(numer);
    }
    return osoba;
}

// funkcje pthread zwracaja kod bledu, zamiast ustawiac errno
static void sprawdz_pthread(int kod, const char* opis)
{
    if (kod != 0) {
        errno = kod;
        blad_krytyczny(opis);
    }
}

int main(int argc, char* argv[])
{
    if (argc != 2) {
        fprintf(stderr, "Uzycie: %s numer (program uruchamia dyrektor)\n", argv[0]);
        return EXIT_FAILURE;
    }

    int numer = parametry_liczba(argv[1], "numer komisji");
    if (numer < 0 || numer >= LICZBA_KOMISJI) {
        fprintf(stderr, "Blad: numer komisji (%d) musi byc od 0 do %d\n",
                numer, LICZBA_KOMISJI - 1);
        return EXIT_FAILURE;
    }

    PamiecDzielona* pamiec = ipc_dolacz();
    logi_dolacz(pamiec->start);

    std::string nazwa = "komisja " + std::to_string(numer + 1);
    logi_zapisz(nazwa, "Rozpoczecie pracy");

    Osoba osoby[OSOBY_W_KOMISJI];
    for (int i = 0; i < OSOBY_W_KOMISJI; i++)
        osoby[i] = utworz_osobe(numer, i);

    // osoba 0 to przewodniczacy, czyli ten watek
    pthread_t watki[OSOBY_W_KOMISJI];
    for (int i = 1; i < OSOBY_W_KOMISJI; i++)
        sprawdz_pthread(pthread_create(&watki[i], nullptr, watek_czlonka, &osoby[i]),
                        "pthread_create");

    pracuj(osoby[PRZEWODNICZACY]);

    for (int i = 1; i < OSOBY_W_KOMISJI; i++)
        sprawdz_pthread(pthread_join(watki[i], nullptr), "pthread_join");

    logi_zapisz(nazwa, "Koniec pracy");

    logi_zamknij();
    ipc_odlacz();
    return 0;
}
