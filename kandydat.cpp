// kandydat na kierowce

#include "czas.h"
#include "ipc.h"
#include "logi.h"
#include "losowanie.h"
#include "parametry.h"
#include "sale.h"
#include "wspolne.h"

#include <cstdio>
#include <cstdlib>
#include <string>

#include <sys/types.h>
#include <unistd.h>

static Kandydat losuj_dane()
{
    Kandydat dane;
    dane.pid = getpid();
    // 1% kandydatow niepelnoletnich
    dane.wiek = losuj(1, 100) == 1 ? losuj(16, 17) : losuj(18, 70);
    // 5% zdana teoria
    dane.ma_teorie = losuj(1, 100) <= 5;
    dane.wiedza = losuj(70, 100);
    return dane;
}

// wpisuje dane kandydata do pamieci i ustawia go na koncu kolejki
// zwraca jego miejsce albo 0, gdy obie tury juz sie odbyly
static int stan_w_kolejce(PamiecDzielona* pamiec, int numer, const Kandydat& dane)
{
    int miejsce = 0;

    semafor_zajmij(SEM_MUTEX);
    if (!pamiec->tury_zakonczone) {
        pamiec->kandydaci[numer] = dane;
        pamiec->przed_budynkiem[pamiec->liczba_przed_budynkiem] = numer;
        pamiec->liczba_przed_budynkiem++;
        miejsce = pamiec->liczba_przed_budynkiem;
    }
    semafor_zwolnij(SEM_MUTEX);

    return miejsce;
}

// spi, dopoki nie przyjdzie decyzja, co dalej z kandydatem
// zwraca numer komisji, do ktorej ma wejsc, albo -1, gdy ma wyjsc z osrodka
static int czekaj_na_decyzje(int numer, const std::string& nazwa)
{
    Wiadomosc wiadomosc;
    kolejka_odbierz(KOL_KANDYDAT, numer + 1, wiadomosc);

    if (wiadomosc.tresc.rodzaj == ODMOWA)
        logi_zapisz(nazwa, "Niedopuszczony, jest niepelnoletni");
    else if (wiadomosc.tresc.rodzaj == DO_DOMU)
        logi_zapisz(nazwa, "Odeslany do domu");
    else if (wiadomosc.tresc.rodzaj == WEJDZ)
        return wiadomosc.tresc.wartosc;

    return -1;
}

// pobyt w sali, na razie bez egzaminu
static void zdawaj_teorie(PamiecDzielona* pamiec, int komisja, const std::string& nazwa)
{
    std::string sala = "sali komisji " + std::to_string(komisja + 1);

    logi_zapisz(nazwa, "Wejscie do " + sala);
    czas_czekaj(losuj(200, 800));
    logi_zapisz(nazwa, "Wyjscie z " + sala);

    sale_zwolnij_miejsce(pamiec, komisja);
}

int main(int argc, char* argv[])
{
    if (argc != 2) {
        fprintf(stderr, "Uzycie: %s numer (program uruchamia generator)\n", argv[0]);
        return EXIT_FAILURE;
    }

    int numer = parametry_liczba(argv[1], "numer kandydata");

    // liczbe kandydatow znamy dopiero z pamieci dzielonej
    PamiecDzielona* pamiec = ipc_dolacz();
    if (numer < 0 || numer >= pamiec->parametry.N) {
        fprintf(stderr, "Blad: numer kandydata (%d) musi byc od 0 do %d\n",
                numer, pamiec->parametry.N - 1);
        return EXIT_FAILURE;
    }

    logi_dolacz(pamiec->start);

    std::string nazwa = "kandydat " + std::to_string(numer + 1);
    Kandydat dane = losuj_dane();
    logi_zapisz(nazwa, "Przyjscie do osrodka, wiek " + std::to_string(dane.wiek)
                       + ", wiedza " + std::to_string(dane.wiedza) + "%"
                       + (dane.ma_teorie ? ", ma zdana teorie" : ""));

    int miejsce = stan_w_kolejce(pamiec, numer, dane);
    if (miejsce == 0) {
        logi_zapisz(nazwa, "Spozniony, obie tury juz sie odbyly");
    } else {
        logi_zapisz(nazwa, "Czeka przed budynkiem, miejsce " + std::to_string(miejsce));
        int komisja = czekaj_na_decyzje(numer, nazwa);
        if (komisja != -1)
            zdawaj_teorie(pamiec, komisja, nazwa);
    }

    logi_zapisz(nazwa, "Wyjscie z osrodka");

    logi_zamknij();
    ipc_odlacz();
    return 0;
}
