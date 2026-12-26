// tworzy kandydatow i czeka na ich wyjscie

#include "ipc.h"
#include "logi.h"
#include "procesy.h"
#include "wspolne.h"

#include <cstdio>
#include <cstdlib>
#include <string>

int main(int argc, char* argv[])
{
    if (argc != 1) {
        fprintf(stderr, "Uzycie: %s (program uruchamia dyrektor)\n", argv[0]);
        return EXIT_FAILURE;
    }

    PamiecDzielona* pamiec = ipc_dolacz();
    logi_dolacz(pamiec->start);
    logi_zapisz("generator", "Rozpoczecie pracy");

    int liczba_kandydatow = pamiec->parametry.N;
    int utworzeni = 0;
    while (utworzeni < liczba_kandydatow) {
        if (procesy_uruchom("./kandydat", std::to_string(utworzeni).c_str()) == -1)
            break;
        utworzeni++;
    }

    // takze po bledzie czekamy na tych, ktorzy juz dzialaja
    int bledne = procesy_czekaj_na_wszystkie();

    logi_zapisz("generator", "Koniec pracy, utworzeni kandydaci: " + std::to_string(utworzeni));
    logi_zamknij();
    ipc_odlacz();

    if (utworzeni < liczba_kandydatow || bledne > 0)
        return EXIT_FAILURE;
    return 0;
}
