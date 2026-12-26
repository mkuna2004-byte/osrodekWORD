// kandydat na kierowce

#include "ipc.h"
#include "logi.h"
#include "parametry.h"
#include "wspolne.h"

#include <cstdio>
#include <cstdlib>
#include <string>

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
    logi_zapisz(nazwa, "Przyjscie do osrodka");
    logi_zapisz(nazwa, "Wyjscie z osrodka");

    logi_zamknij();
    ipc_odlacz();
    return 0;
}
