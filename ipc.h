#ifndef IPC_H
#define IPC_H

// tworzenie i usuwanie struktur IPC

#include "wspolne.h"

const int SEM_MUTEX = 0;        // dostep do pamieci dzielonej
const int SEM_KRZESLO = 1;      // krzeslo przed komisja nr k to SEM_KRZESLO + k
const int LICZBA_SEMAFOROW = 1 + LICZBA_KOMISJI;

PamiecDzielona* ipc_utworz(const Parametry& parametry);

void ipc_usun();

void semafor_zajmij(int numer);

void semafor_zwolnij(int numer);

#endif
