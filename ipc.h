#ifndef IPC_H
#define IPC_H

// tworzenie i usuwanie struktur IPC, operacje na semaforach i kolejkach

#include "wspolne.h"

const int SEM_MUTEX = 0;        // dostep do pamieci dzielonej
const int SEM_KRZESLO = 1;      // krzeslo przed komisja nr k to SEM_KRZESLO + k
const int LICZBA_SEMAFOROW = 1 + LICZBA_KOMISJI;

const int KOL_KANDYDAT = 0;     // do kandydata, typ = numer kandydata + 1
const int KOL_KOMISJA = 1;      // do osoby w komisji, typ = jej skrzynka
const int KOL_EGZAMINATOR = 2;  // typ 1 = prosba o egzaminatora, wyzsze = do konkretnego
const int KOL_WYNIKI = 3;       // wyniki do dyrektora
const int LICZBA_KOLEJEK = 4;

const int PRZEWODNICZACY = 0;   // osoba 0 w komisji, pozostale to czlonkowie
const long TYP_PROSBA = 1;      // typ w KOL_EGZAMINATOR, odbiera go dowolny wolny egzaminator

// dyrektor tworzy i usuwa IPC
PamiecDzielona* ipc_utworz(const Parametry& parametry);

void ipc_usun();

// pozostale programy podlaczaja sie do IPC utworzonego przez dyrektora
PamiecDzielona* ipc_dolacz();

void ipc_odlacz();

void semafor_zajmij(int numer);

void semafor_zwolnij(int numer);

// typ wiadomosci w KOL_KOMISJA dla podanej osoby
long skrzynka_komisji(int komisja, int osoba);

// typ wiadomosci w KOL_EGZAMINATOR dla konkretnego egzaminatora
long skrzynka_egzaminatora(int numer);

// czeka, jesli kolejka jest pelna
void kolejka_wyslij(int numer, const Wiadomosc& wiadomosc);

// wysyla wiadomosc do kandydata o podanym numerze
// nadawca jest potrzebny tylko wtedy, gdy kandydat ma odpisac tej osobie
void kolejka_do_kandydata(int numer, int rodzaj, int wartosc, int nadawca = 0);

// czeka na wiadomosc o podanym typie
void kolejka_odbierz(int numer, long typ, Wiadomosc& wiadomosc);

#endif
