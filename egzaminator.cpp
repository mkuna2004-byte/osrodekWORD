// egzaminator (egzamin praktyczny)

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
        fprintf(stderr, "Uzycie: %s numer (program uruchamia dyrektor)\n", argv[0]);
        return EXIT_FAILURE;
    }

    int numer = parametry_liczba(argv[1], "numer egzaminatora");

    // liczbe egzaminatorow znamy dopiero z pamieci dzielonej
    PamiecDzielona* pamiec = ipc_dolacz();
    if (numer < 0 || numer >= pamiec->parametry.K) {
        fprintf(stderr, "Blad: numer egzaminatora (%d) musi byc od 0 do %d\n",
                numer, pamiec->parametry.K - 1);
        return EXIT_FAILURE;
    }

    logi_dolacz(pamiec->start);

    std::string nazwa = "egzaminator " + std::to_string(numer + 1);
    logi_zapisz(nazwa, "Rozpoczecie pracy");

    // spi, dopoki dyrektor nie zakonczy dnia
    Wiadomosc wiadomosc;
    do {
        kolejka_odbierz(KOL_EGZAMINATOR, TYP_PROSBA, wiadomosc);
    } while (wiadomosc.tresc.rodzaj != KONIEC);

    logi_zapisz(nazwa, "Koniec pracy");

    logi_zamknij();
    ipc_odlacz();
    return 0;
}
