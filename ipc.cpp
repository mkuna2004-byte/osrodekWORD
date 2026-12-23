#include "ipc.h"
#include "bledy.h"

#include <cerrno>
#include <cstdio>
#include <cstdlib>

#include <sys/ipc.h>
#include <sys/sem.h>
#include <sys/shm.h>
#include <sys/types.h>

// z tej sciezki i litery ftok liczy klucz, wspolny dla wszystkich programow
static const char* const SCIEZKA_KLUCZA = ".";
static const int LITERA_PAMIECI = 'P';
static const int LITERA_SEMAFOROW = 'S';

static int id_pamieci = -1;
static PamiecDzielona* pamiec = nullptr;
static int id_semaforow = -1;

// argument semctl, wedlug dokumentacji program musi zdefiniowac te unie sam
union semun {
    int val;
    struct semid_ds* buf;
    unsigned short* array;
};

static void utworz_pamiec(const Parametry& parametry)
{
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
}

// tworzy zestaw semaforow, kazdy na poczatku wolny (wartosc 1)
static void utworz_semafory()
{
    key_t klucz = ftok(SCIEZKA_KLUCZA, LITERA_SEMAFOROW);
    if (klucz == -1)
        blad_krytyczny("ftok");

    id_semaforow = semget(klucz, LICZBA_SEMAFOROW, IPC_CREAT | IPC_EXCL | 0600);
    if (id_semaforow == -1) {
        if (errno == EEXIST)
            fprintf(stderr, "Blad: semafory juz istnieja. Dziala inny dyrektor"
                            " albo zostaly po przerwanym programie"
                            " (sprawdz: ipcs -s, usun: ipcrm -s <semid>)\n");
        blad_krytyczny("semget");
    }

    union semun argument;
    argument.val = 1;
    for (int i = 0; i < LICZBA_SEMAFOROW; i++) {
        if (semctl(id_semaforow, i, SETVAL, argument) == -1)
            blad_krytyczny("semctl SETVAL");
    }
}

PamiecDzielona* ipc_utworz(const Parametry& parametry)
{
    // exit() samo wywola sprzatanie, takze po bledzie w innym module
    if (atexit(ipc_usun) != 0) {
        fprintf(stderr, "Blad: atexit nie zarejestrowal sprzatania\n");
        exit(EXIT_FAILURE);
    }

    utworz_pamiec(parametry);
    utworz_semafory();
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

    // usuwa caly zestaw, numer semafora (0) jest tu pomijany
    if (id_semaforow != -1) {
        if (semctl(id_semaforow, 0, IPC_RMID) == -1)
            perror("semctl IPC_RMID");
        id_semaforow = -1;
    }
}

// zmienia wartosc semafora o podana liczbe (-1 zajmuje, +1 zwalnia)
static void zmien_semafor(int numer, int zmiana)
{
    struct sembuf operacja;
    operacja.sem_num = static_cast<unsigned short>(numer);
    operacja.sem_op = static_cast<short>(zmiana);
    // gdy proces zginie z zajetym semaforem, system sam go zwolni
    operacja.sem_flg = SEM_UNDO;

    // sygnal moze przerwac czekanie, wtedy probujemy jeszcze raz
    while (semop(id_semaforow, &operacja, 1) == -1) {
        if (errno != EINTR)
            blad_krytyczny("semop");
    }
}

void semafor_zajmij(int numer)
{
    zmien_semafor(numer, -1);
}

void semafor_zwolnij(int numer)
{
    zmien_semafor(numer, 1);
}
