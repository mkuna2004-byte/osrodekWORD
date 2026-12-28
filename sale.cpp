#include "sale.h"
#include "ipc.h"

// zwraca numer komisji, ktora jest otwarta i ma najmniej osob w sali, albo -1, gdy nie ma miejsca
static int znajdz_komisje(const PamiecDzielona* pamiec)
{
    int najlepsza = -1;
    for (int i = 0; i < LICZBA_KOMISJI; i++) {
        if (pamiec->zamknieta[i] || pamiec->zajete[i] >= MIEJSCA_W_SALI)
            continue;
        if (najlepsza == -1 || pamiec->zajete[i] < pamiec->zajete[najlepsza])
            najlepsza = i;
    }
    return najlepsza;
}

// sprawdza, czy ktos z czekajacych moze jeszcze wejsc na teorie, teraz albo pozniej
static bool teoria_trwa(const PamiecDzielona* pamiec)
{
    if (pamiec->koniec_dnia)
        return false;
    for (int i = 0; i < LICZBA_KOMISJI; i++) {
        if (!pamiec->zamknieta[i])
            return true;
    }
    return false;
}

void sale_przydziel_miejsca(PamiecDzielona* pamiec)
{
    if (!teoria_trwa(pamiec)) {
        while (pamiec->wpuszczeni_do_teorii < pamiec->liczba_do_teorii) {
            kolejka_do_kandydata(pamiec->do_teorii[pamiec->wpuszczeni_do_teorii], DO_DOMU, 0);
            pamiec->wpuszczeni_do_teorii++;
        }
        return;
    }

    while (pamiec->wpuszczeni_do_teorii < pamiec->liczba_do_teorii) {
        int komisja = znajdz_komisje(pamiec);
        if (komisja == -1)
            return;

        // miejsce zajmujemy juz tutaj, a nie dopiero wtedy, gdy kandydat sie obudzi
        int numer = pamiec->do_teorii[pamiec->wpuszczeni_do_teorii];
        pamiec->wpuszczeni_do_teorii++;
        pamiec->zajete[komisja]++;
        kolejka_do_kandydata(numer, WEJDZ, komisja);
    }
}

void sale_zwolnij_miejsce(PamiecDzielona* pamiec, int komisja)
{
    semafor_zajmij(SEM_MUTEX);
    pamiec->zajete[komisja]--;
    sale_przydziel_miejsca(pamiec);
    semafor_zwolnij(SEM_MUTEX);
}
