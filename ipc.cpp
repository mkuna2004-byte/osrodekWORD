#include "ipc.h"
#include "bledy.h"

#include <cerrno>
#include <cstdio>
#include <cstdlib>
#include <ctime>

#include <sys/ipc.h>
#include <sys/msg.h>
#include <sys/sem.h>
#include <sys/shm.h>
#include <sys/types.h>

// z tej sciezki i litery ftok liczy klucz, wspolny dla wszystkich programow
static const char* const SCIEZKA_KLUCZA = ".";
static const int LITERA_PAMIECI = 'P';
static const int LITERA_SEMAFOROW = 'S';
// po jednej na kolejke, w kolejnosci numerow KOL_...
static const int LITERY_KOLEJEK[LICZBA_KOLEJEK] = {'K', 'O', 'E', 'W'};

static int id_pamieci = -1;
static PamiecDzielona* pamiec = nullptr;
static int id_semaforow = -1;
static int id_kolejek[LICZBA_KOLEJEK] = {-1, -1, -1, -1};

// argument semctl, wedlug dokumentacji program musi zdefiniowac te unie sam
union semun {
    int val;
    struct semid_ds* buf;
    unsigned short* array;
};

// ten sam klucz dostanie kazdy program uruchomiony w tym katalogu
static key_t policz_klucz(int litera)
{
    key_t klucz = ftok(SCIEZKA_KLUCZA, litera);
    if (klucz == -1)
        blad_krytyczny("ftok");
    return klucz;
}

static void podlacz_pamiec()
{
    void* adres = shmat(id_pamieci, nullptr, 0);
    if (adres == reinterpret_cast<void*>(-1))
        blad_krytyczny("shmat");
    pamiec = static_cast<PamiecDzielona*>(adres);
}

static void utworz_pamiec(const Parametry& parametry)
{
    key_t klucz = policz_klucz(LITERA_PAMIECI);

    // IPC_EXCL: blad, jesli taka pamiec juz istnieje
    id_pamieci = shmget(klucz, sizeof(PamiecDzielona), IPC_CREAT | IPC_EXCL | 0600);
    if (id_pamieci == -1) {
        if (errno == EEXIST)
            fprintf(stderr, "Blad: pamiec dzielona juz istnieje. Dziala inny dyrektor"
                            " albo zostala po przerwanym programie"
                            " (sprawdz: ipcs -m, usun: ipcrm -m <shmid>)\n");
        blad_krytyczny("shmget");
    }

    podlacz_pamiec();

    pamiec->parametry = parametry;
    if (clock_gettime(CLOCK_MONOTONIC, &pamiec->start) == -1)
        blad_krytyczny("clock_gettime");
    pamiec->ewakuacja = false;
    pamiec->koniec_dnia = false;
    pamiec->tury_zakonczone = false;
    for (int i = 0; i < LICZBA_KOMISJI; i++)
        pamiec->zamknieta[i] = false;
    pamiec->liczba_przed_budynkiem = 0;
    pamiec->liczba_do_teorii = 0;
    pamiec->wpuszczeni_do_teorii = 0;
    for (int i = 0; i < LICZBA_KOMISJI; i++)
        pamiec->zajete[i] = 0;
}

// tworzy zestaw semaforow, kazdy na poczatku wolny (wartosc 1)
static void utworz_semafory()
{
    key_t klucz = policz_klucz(LITERA_SEMAFOROW);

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

static void utworz_kolejki()
{
    for (int i = 0; i < LICZBA_KOLEJEK; i++) {
        key_t klucz = policz_klucz(LITERY_KOLEJEK[i]);

        id_kolejek[i] = msgget(klucz, IPC_CREAT | IPC_EXCL | 0600);
        if (id_kolejek[i] == -1) {
            if (errno == EEXIST)
                fprintf(stderr, "Blad: kolejka komunikatow juz istnieje. Dziala inny dyrektor"
                                " albo zostala po przerwanym programie"
                                " (sprawdz: ipcs -q, usun: ipcrm -q <msqid>)\n");
            blad_krytyczny("msgget");
        }
    }
}

// kolejka do kandydatow nie moze sie zapelnic, bo wysylamy do niej z zajetym mutexem
static void sprawdz_pojemnosc_kolejki(int liczba_kandydatow)
{
    struct msqid_ds stan;
    if (msgctl(id_kolejek[KOL_KANDYDAT], IPC_STAT, &stan) == -1)
        blad_krytyczny("msgctl IPC_STAT");

    // kazdy kandydat ma najwyzej 1 nieodebrana wiadomosc,
    // a w sali po jednej paczce pytan od kazdej osoby z komisji
    int w_salach = LICZBA_KOMISJI * MIEJSCA_W_SALI;
    int wiadomosci = liczba_kandydatow + w_salach * (OSOBY_W_KOMISJI - 1);
    msglen_t potrzeba = wiadomosci * sizeof(Tresc);

    if (potrzeba > stan.msg_qbytes) {
        fprintf(stderr, "Blad: kolejka komunikatow miesci %lu B, a potrzeba %lu B"
                        " (zmniejsz N)\n",
                static_cast<unsigned long>(stan.msg_qbytes),
                static_cast<unsigned long>(potrzeba));
        exit(EXIT_FAILURE);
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
    utworz_kolejki();
    sprawdz_pojemnosc_kolejki(parametry.N);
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

    for (int i = 0; i < LICZBA_KOLEJEK; i++) {
        if (id_kolejek[i] != -1) {
            if (msgctl(id_kolejek[i], IPC_RMID, nullptr) == -1)
                perror("msgctl IPC_RMID");
            id_kolejek[i] = -1;
        }
    }
}

PamiecDzielona* ipc_dolacz()
{
    // bez IPC_CREAT, szukamy tylko tego, co juz istnieje
    id_pamieci = shmget(policz_klucz(LITERA_PAMIECI), sizeof(PamiecDzielona), 0);
    if (id_pamieci == -1) {
        if (errno == ENOENT)
            fprintf(stderr, "Blad: brak pamieci dzielonej, najpierw uruchom dyrektora\n");
        blad_krytyczny("shmget");
    }
    podlacz_pamiec();

    id_semaforow = semget(policz_klucz(LITERA_SEMAFOROW), LICZBA_SEMAFOROW, 0);
    if (id_semaforow == -1)
        blad_krytyczny("semget");

    for (int i = 0; i < LICZBA_KOLEJEK; i++) {
        id_kolejek[i] = msgget(policz_klucz(LITERY_KOLEJEK[i]), 0);
        if (id_kolejek[i] == -1)
            blad_krytyczny("msgget");
    }

    return pamiec;
}

void ipc_odlacz()
{
    if (shmdt(pamiec) == -1)
        blad_krytyczny("shmdt");
    pamiec = nullptr;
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

long skrzynka_komisji(int komisja, int osoba)
{
    // komisja 0 ma typy 1-3, komisja 1 ma typy 4-6
    return komisja * OSOBY_W_KOMISJI + osoba + 1;
}

long skrzynka_egzaminatora(int numer)
{
    // typ 1 to prosby, wiec egzaminator 0 ma typ 2
    return TYP_PROSBA + 1 + numer;
}

void kolejka_wyslij(int numer, const Wiadomosc& wiadomosc)
{
    // rozmiar podaje sie bez pola typ
    while (msgsnd(id_kolejek[numer], &wiadomosc, sizeof(Tresc), 0) == -1) {
        if (errno != EINTR)
            blad_krytyczny("msgsnd");
    }
}

void kolejka_do_kandydata(int numer, int rodzaj, int wartosc, int nadawca)
{
    Wiadomosc wiadomosc;
    wiadomosc.typ = numer + 1;
    wiadomosc.tresc = {rodzaj, nadawca, wartosc};
    kolejka_wyslij(KOL_KANDYDAT, wiadomosc);
}

void kolejka_odbierz(int numer, long typ, Wiadomosc& wiadomosc)
{
    while (msgrcv(id_kolejek[numer], &wiadomosc, sizeof(Tresc), typ, 0) == -1) {
        if (errno != EINTR)
            blad_krytyczny("msgrcv");
    }
}
