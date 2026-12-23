#ifndef IPC_H
#define IPC_H

// tworzenie i usuwanie struktur IPC

#include "wspolne.h"

PamiecDzielona* ipc_utworz(const Parametry& parametry);

void ipc_usun();

#endif
