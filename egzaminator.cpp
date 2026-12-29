// egzaminator (egzamin praktyczny)

#include "ipc.h"
#include "logi.h"
#include "parametry.h"
#include "wspolne.h"

#include <cstdio>
#include <cstdlib>
#include <string>

// prowadzi egzamin jednego kandydata: plac, potem miasto
// na razie kazde zadanie jest zaliczone za pierwszym razem
static void egzaminuj(int numer, int kandydat, const std::string& nazwa)
{
    std::string kto = "Kandydat " + std::to_string(kandydat + 1);
    logi_zapisz(nazwa, kto + " zaczyna egzamin");

    for (int zadanie = 0; zadanie < LICZBA_ZADAN; zadanie++) {
        kolejka_do_kandydata(kandydat, ZADANIE, zadanie, numer);

        // czeka tylko na swojego kandydata, prosby innych leza dalej w kolejce
        Wiadomosc wiadomosc;
        kolejka_odbierz(KOL_EGZAMINATOR, skrzynka_egzaminatora(numer), wiadomosc);
        logi_zapisz(nazwa, kto + ", " + NAZWY_ZADAN[zadanie] + ": dobrze");
    }

    logi_zapisz(nazwa, kto + ", praktyka zaliczona");
    kolejka_do_kandydata(kandydat, WYNIK_PRAKTYKI, 1, numer);
}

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

    // jeden kandydat naraz, dopoki dyrektor nie zakonczy dnia
    while (true) {
        Wiadomosc wiadomosc;
        kolejka_odbierz(KOL_EGZAMINATOR, TYP_PROSBA, wiadomosc);
        if (wiadomosc.tresc.rodzaj == KONIEC)
            break;
        egzaminuj(numer, wiadomosc.tresc.nadawca, nazwa);
    }

    logi_zapisz(nazwa, "Koniec pracy");

    logi_zamknij();
    ipc_odlacz();
    return 0;
}
