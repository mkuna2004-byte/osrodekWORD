// kandydat na kierowce

#include "ipc.h"
#include "logi.h"
#include "losowanie.h"
#include "parametry.h"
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

// wpisuje dane kandydata do pamieci i ustawia go na koncu kolejki, zwraca jego miejsce
static int stan_w_kolejce(PamiecDzielona* pamiec, int numer, const Kandydat& dane)
{
    semafor_zajmij(SEM_MUTEX);
    pamiec->kandydaci[numer] = dane;
    pamiec->przed_budynkiem[pamiec->liczba_przed_budynkiem] = numer;
    pamiec->liczba_przed_budynkiem++;
    int miejsce = pamiec->liczba_przed_budynkiem;
    semafor_zwolnij(SEM_MUTEX);
    return miejsce;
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
    logi_zapisz(nazwa, "Czeka przed budynkiem, miejsce " + std::to_string(miejsce));

    logi_zapisz(nazwa, "Wyjscie z osrodka");

    logi_zamknij();
    ipc_odlacz();
    return 0;
}
