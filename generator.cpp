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

// dlaczego skonczylo sie czekanie
enum Powod {
    GOTOWE,         // nadeszla chwila albo wyszli wszyscy kandydaci
    PRZERWANIE,     // dyrektor kazal skonczyc
    AWARIA          // kandydat zostal zabity albo zakonczyl sie bledem
};

// odbiera zakonczonych kandydatow, spiac do podanej chwili
// nullptr = do wyjscia ostatniego kandydata
static Powod czekaj(const struct timespec* do_kiedy, int& dzialajacy)
{
    while (do_kiedy != nullptr || dzialajacy > 0) {
        int sygnal = procesy_czekaj_na_sygnal(do_kiedy);
        if (sygnal == 0)
            return GOTOWE;
        if (sygnal != SIGCHLD)
            return PRZERWANIE;

        // jeden SIGCHLD moze oznaczac kilka zakonczonych procesow
        bool sukces;
        while (procesy_odbierz(sukces) > 0) {
            dzialajacy--;
            // inni mogliby bez konca czekac na wiadomosc od tego kandydata
            if (!sukces)
                return AWARIA;
        }
    }
    return GOTOWE;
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
    int dzialajacy = 0;
    Powod powod = GOTOWE;

    while (utworzeni < liczba_kandydatow) {
        struct timespec chwila = czas_dodaj(pamiec->start, przyjscia[utworzeni]);
        powod = czekaj(&chwila, dzialajacy);
        if (powod != GOTOWE)
            break;
        if (procesy_uruchom("./kandydat", std::to_string(utworzeni).c_str()) == -1) {
            powod = AWARIA;
            break;
        }
        utworzeni++;
        dzialajacy++;
    }

    if (powod == GOTOWE)
        powod = czekaj(nullptr, dzialajacy);

    // 0 to cala grupa, sami mamy ten sygnal zablokowany
    // dyrektor tez mogl go wyslac, ale kandydat mogl powstac chwile pozniej
    if (powod != GOTOWE && kill(0, SIGTERM) == -1)
        blad_krytyczny("kill");
    procesy_czekaj_na_wszystkie();

    logi_zapisz("generator", "Koniec pracy, utworzeni kandydaci: " + std::to_string(utworzeni));
    logi_zamknij();
    ipc_odlacz();

    // przerwanie na polecenie dyrektora to nie blad
    return powod == AWARIA ? EXIT_FAILURE : EXIT_SUCCESS;
}
