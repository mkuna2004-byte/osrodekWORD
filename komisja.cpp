// komisja A (egzamin teoretyczny)
// watek glowny to przewodniczacy, a dwa dodatkowe watki to czlonkowie

#include "bledy.h"
#include "czas.h"
#include "ipc.h"
#include "logi.h"
#include "losowanie.h"
#include "parametry.h"
#include "wspolne.h"

#include <algorithm>
#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <string>

#include <pthread.h>

// czas przygotowania pytan w milisekundach
static const int MIN_PRZYGOTOWANIE = 100;
static const int MAKS_PRZYGOTOWANIE = 500;

// ocena jednej odpowiedzi rozni sie od wiedzy kandydata najwyzej o tyle
static const int ROZRZUT_OCEN = 10;

// oceny czlonkow, na ktore czeka przewodniczacy
// dotycza jednego kandydata, bo przed komisja jest tylko jedno krzeslo
static pthread_mutex_t mutex_ocen = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t nowa_ocena = PTHREAD_COND_INITIALIZER;
static int punkty_czlonkow = 0;
static int ilu_ocenilo = 0;

// jedna osoba w komisji
struct Osoba {
    int numer;          // 0 to przewodniczacy
    const PamiecDzielona* pamiec;
    long skrzynka;      // typ jej wiadomosci w KOL_KOMISJA
    int liczba_pytan;   // tyle pytan zadaje kazdemu kandydatowi
    std::string nazwa;  // do logow
};

// funkcje pthread zwracaja kod bledu, zamiast ustawiac errno
static void sprawdz_pthread(int kod, const char* opis)
{
    if (kod != 0) {
        errno = kod;
        blad_krytyczny(opis);
    }
}

// ocenia kazda odpowiedz osobno, zwraca sume punktow
static int ocen_odpowiedzi(const Osoba& osoba, int kandydat)
{
    int wiedza = osoba.pamiec->kandydaci[kandydat].wiedza;
    int punkty = 0;
    for (int i = 0; i < osoba.liczba_pytan; i++) {
        int ocena = losuj(wiedza - ROZRZUT_OCEN, wiedza + ROZRZUT_OCEN);
        punkty += std::clamp(ocena, 0, 100);
    }
    logi_zapisz(osoba.nazwa, "Kandydat " + std::to_string(kandydat + 1) + ", srednia ocen "
                             + std::to_string(punkty / osoba.liczba_pytan) + "%");
    return punkty;
}

// czlonek przekazuje swoje punkty przewodniczacemu
static void przekaz_punkty(int punkty)
{
    sprawdz_pthread(pthread_mutex_lock(&mutex_ocen), "pthread_mutex_lock");
    punkty_czlonkow += punkty;
    ilu_ocenilo++;
    sprawdz_pthread(pthread_cond_signal(&nowa_ocena), "pthread_cond_signal");
    sprawdz_pthread(pthread_mutex_unlock(&mutex_ocen), "pthread_mutex_unlock");
}

// przewodniczacy czeka na oceny wszystkich czlonkow, zwraca sume ich punktow
static int odbierz_punkty()
{
    sprawdz_pthread(pthread_mutex_lock(&mutex_ocen), "pthread_mutex_lock");
    while (ilu_ocenilo < OSOBY_W_KOMISJI - 1)
        sprawdz_pthread(pthread_cond_wait(&nowa_ocena, &mutex_ocen), "pthread_cond_wait");
    int punkty = punkty_czlonkow;

    // od zera dla nastepnego kandydata
    punkty_czlonkow = 0;
    ilu_ocenilo = 0;
    sprawdz_pthread(pthread_mutex_unlock(&mutex_ocen), "pthread_mutex_unlock");
    return punkty;
}

// ustala ocene koncowa i wysyla ja kandydatowi
static void wystaw_wynik(const Osoba& przewodniczacy, int kandydat, int punkty)
{
    punkty += odbierz_punkty();

    // dzielenie calkowite zaokragla w dol, wiec 83,9% to 83% i nie wystarcza do zaliczenia
    int wynik = punkty / LICZBA_PYTAN;
    logi_zapisz(przewodniczacy.nazwa, "Kandydat " + std::to_string(kandydat + 1)
                                      + ", ocena koncowa " + std::to_string(wynik) + "%");
    kolejka_do_kandydata(kandydat, WYNIK_TEORII, wynik);
}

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
        } else if (wiadomosc.tresc.rodzaj == ODPOWIEDZI) {
            int punkty = ocen_odpowiedzi(osoba, kandydat);
            if (osoba.numer == PRZEWODNICZACY)
                wystaw_wynik(osoba, kandydat, punkty);
            else
                przekaz_punkty(punkty);
        }
    }
}

// funkcja watku czlonka komisji, argument to wskaznik na jego Osoba
static void* watek_czlonka(void* argument)
{
    pracuj(*static_cast<const Osoba*>(argument));
    return nullptr;
}

static Osoba utworz_osobe(int komisja, int numer, const PamiecDzielona* pamiec)
{
    Osoba osoba;
    osoba.numer = numer;
    osoba.pamiec = pamiec;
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
        osoby[i] = utworz_osobe(numer, i, pamiec);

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
