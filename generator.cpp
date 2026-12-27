// tworzy kandydatow w losowych momentach i czeka na ich wyjscie

#include "bledy.h"
#include "czas.h"
#include "ipc.h"
#include "logi.h"
#include "losowanie.h"
#include "procesy.h"
#include "wspolne.h"

#include <algorithm>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <string>
#include <vector>

// losuje momenty przyjscia w milisekundach od startu, od najwczesniejszego
static std::vector<int> losuj_przyjscia(const Parametry& parametry)
{
    // troche dluzej niz do T2, zeby ktos mogl sie spoznic
    int t2 = parametry.T2 * 1000;
    int ostatnie = std::min(t2 + t2 / 10, parametry.Tk * 1000);

    std::vector<int> przyjscia;
    for (int i = 0; i < parametry.N; i++)
        przyjscia.push_back(losuj(0, ostatnie));
    std::sort(przyjscia.begin(), przyjscia.end());
    return przyjscia;
}

// spi do podanej chwili i w tym czasie odbiera zakonczonych kandydatow
// zwraca false, gdy przyszedl sygnal konczacy program
static bool czekaj_do(const struct timespec& chwila, int& bledne)
{
    while (true) {
        int sygnal = procesy_czekaj_na_sygnal(&chwila);
        if (sygnal == 0)
            return true;
        if (sygnal != SIGCHLD)
            return false;

        // jeden SIGCHLD moze oznaczac kilka zakonczonych procesow
        bool sukces;
        while (procesy_odbierz(sukces) > 0) {
            if (!sukces)
                bledne++;
        }
    }
}

int main(int argc, char* argv[])
{
    if (argc != 1) {
        fprintf(stderr, "Uzycie: %s (program uruchamia dyrektor)\n", argv[0]);
        return EXIT_FAILURE;
    }

    procesy_zablokuj_sygnaly();

    PamiecDzielona* pamiec = ipc_dolacz();
    logi_dolacz(pamiec->start);
    logi_zapisz("generator", "Rozpoczecie pracy");

    std::vector<int> przyjscia = losuj_przyjscia(pamiec->parametry);
    int liczba_kandydatow = pamiec->parametry.N;
    int utworzeni = 0;
    int bledne = 0;
    bool przerwany = false;

    while (utworzeni < liczba_kandydatow) {
        if (!czekaj_do(czas_dodaj(pamiec->start, przyjscia[utworzeni]), bledne)) {
            // 0 to cala grupa, sami mamy ten sygnal zablokowany
            // dyrektor tez go wyslal, ale kandydat mogl powstac chwile pozniej
            if (kill(0, SIGTERM) == -1)
                blad_krytyczny("kill");
            przerwany = true;
            break;
        }
        if (procesy_uruchom("./kandydat", std::to_string(utworzeni).c_str()) == -1)
            break;
        utworzeni++;
    }

    // takze po bledzie czekamy na tych, ktorzy juz dzialaja
    bledne += procesy_czekaj_na_wszystkie();

    logi_zapisz("generator", "Koniec pracy, utworzeni kandydaci: " + std::to_string(utworzeni));
    logi_zamknij();
    ipc_odlacz();

    // przerwanie na polecenie dyrektora to nie blad
    if ((utworzeni < liczba_kandydatow && !przerwany) || bledne > 0)
        return EXIT_FAILURE;
    return 0;
}
