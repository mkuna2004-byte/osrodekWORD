// komisja A (egzamin teoretyczny)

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

    // spi, dopoki dyrektor nie zakonczy dnia
    Wiadomosc wiadomosc;
    do {
        kolejka_odbierz(KOL_KOMISJA, skrzynka_komisji(numer, PRZEWODNICZACY), wiadomosc);
    } while (wiadomosc.tresc.rodzaj != KONIEC);

    logi_zapisz(nazwa, "Koniec pracy");

    logi_zamknij();
    ipc_odlacz();
    return 0;
}
