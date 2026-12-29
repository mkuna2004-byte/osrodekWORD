// egzaminator (egzamin praktyczny)

#include "ipc.h"
#include "logi.h"
#include "losowanie.h"
#include "parametry.h"
#include "wspolne.h"

#include <cstdio>
#include <cstdlib>
#include <string>

static const int LICZBA_PROB = 2;

// szanse w procentach dla jednej proby, reszta (10) to bezposrednie zagrozenie
static const int SZANSA_DOBRZE = 65;
static const int SZANSA_BLAD = 25;

// zleca kandydatowi jedno zadanie i ocenia je, po pierwszym bledzie daje druga probe
// zwraca true, gdy zadanie jest zaliczone
static bool przeprowadz_zadanie(int numer, int kandydat, int zadanie, const std::string& nazwa)
{
    for (int proba = 1; proba <= LICZBA_PROB; proba++) {
        kolejka_do_kandydata(kandydat, ZADANIE, zadanie, numer);

        // czeka tylko na swojego kandydata, prosby innych leza dalej w kolejce
        Wiadomosc wiadomosc;
        kolejka_odbierz(KOL_EGZAMINATOR, skrzynka_egzaminatora(numer), wiadomosc);

        std::string opis = "Kandydat " + std::to_string(kandydat + 1) + ", "
                         + NAZWY_ZADAN[zadanie] + ", proba " + std::to_string(proba) + ": ";
        int los = losuj(1, 100);
        if (los <= SZANSA_DOBRZE) {
            logi_zapisz(nazwa, opis + "dobrze");
            return true;
        }
        if (los > SZANSA_DOBRZE + SZANSA_BLAD) {
            logi_zapisz(nazwa, opis + "bezposrednie zagrozenie, przerwanie egzaminu");
            return false;
        }
        logi_zapisz(nazwa, opis + "blad");
    }
    return false;
}

// prowadzi egzamin jednego kandydata plac i miasto
static void egzaminuj(int numer, int kandydat, const std::string& nazwa)
{
    std::string kto = "Kandydat " + std::to_string(kandydat + 1);
    logi_zapisz(nazwa, kto + " zaczyna egzamin");

    bool zaliczona = true;
    for (int zadanie = 0; zadanie < LICZBA_ZADAN && zaliczona; zadanie++)
        zaliczona = przeprowadz_zadanie(numer, kandydat, zadanie, nazwa);

    logi_zapisz(nazwa, kto + (zaliczona ? ", praktyka zaliczona" : ", praktyka niezaliczona"));
    kolejka_do_kandydata(kandydat, WYNIK_PRAKTYKI, zaliczona ? 1 : 0, numer);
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
