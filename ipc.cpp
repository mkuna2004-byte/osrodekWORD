#include "ipc.h"
#include "bledy.h"

#include <cerrno>
#include <cstdio>
#include <cstdlib>

#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/types.h>

// z tej sciezki i litery ftok liczy klucz, wspolny dla wszystkich programow
static const char* const SCIEZKA_KLUCZA = ".";
static const int LITERA_PAMIECI = 'P';

static int id_pamieci = -1;
static PamiecDzielona* pamiec = nullptr;

PamiecDzielona* ipc_utworz(const Parametry& parametry)
{
    // exit() samo wywola sprzatanie, takze po bledzie w innym module
    if (atexit(ipc_usun) != 0) {
        fprintf(stderr, "Blad: atexit nie zarejestrowal sprzatania\n");
        exit(EXIT_FAILURE);
    }

    key_t klucz = ftok(SCIEZKA_KLUCZA, LITERA_PAMIECI);
    if (klucz == -1)
        blad_krytyczny("ftok");

    // IPC_EXCL: blad, jesli taka pamiec juz istnieje
    id_pamieci = shmget(klucz, sizeof(PamiecDzielona), IPC_CREAT | IPC_EXCL | 0600);
    if (id_pamieci == -1) {
        if (errno == EEXIST)
            fprintf(stderr, "Blad: pamiec dzielona juz istnieje. Dziala inny dyrektor"
                            " albo zostala po przerwanym programie"
                            " (sprawdz: ipcs -m, usun: ipcrm -m <shmid>)\n");
        blad_krytyczny("shmget");
    }

    void* adres = shmat(id_pamieci, nullptr, 0);
    if (adres == reinterpret_cast<void*>(-1))
        blad_krytyczny("shmat");
    pamiec = static_cast<PamiecDzielona*>(adres);

    pamiec->parametry = parametry;
    pamiec->ewakuacja = false;
    pamiec->koniec_dnia = false;
    pamiec->tury_zakonczone = false;
    for (int i = 0; i < LICZBA_KOMISJI; i++)
        pamiec->zamknieta[i] = false;

    return pamiec;
}

void ipc_usun()
{
    // dziala w trakcie exit(), wiec przy bledzie tylko wypisuje komunikat i sprzata dalej
    if (pamiec != nullptr) {
        if (shmdt(pamiec) == -1)
            perror("shmdt");
        pamiec = nullptr;
    }

    if (id_pamieci != -1) {
        if (shmctl(id_pamieci, IPC_RMID, nullptr) == -1)
            perror("shmctl IPC_RMID");
        id_pamieci = -1;
    }
}
