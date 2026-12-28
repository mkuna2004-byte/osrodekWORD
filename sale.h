#ifndef SALE_H
#define SALE_H

// wchodzenie do sal egzaminacyjnych i wychodzenie z nich

#include "wspolne.h"

// wpuszcza czekajacych na teorie, dopoki sa wolne miejsca w salach
// wywolywac tylko z zajetym SEM_MUTEX
void sale_przydziel_miejsca(PamiecDzielona* pamiec);

// zwalnia miejsce w sali i od razu wpuszcza na nie nastepna osobe
void sale_zwolnij_miejsce(PamiecDzielona* pamiec, int komisja);

#endif
