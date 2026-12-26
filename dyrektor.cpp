// glowny program: sprawdza parametry, tworzy IPC, uruchamia pozostale programy i po nich sprzata

#include "ipc.h"
#include "logi.h"
#include "parametry.h"
#include "procesy.h"
#include "wspolne.h"

#include <cstdlib>

// uruchamia komisje i egzaminatorow, zwraca false, gdy ktoregos nie udalo sie utworzyc
static bool uruchom_pracownikow(int liczba_egzaminatorow)
{
    for (int i = 0; i < LICZBA_KOMISJI; i++) {
        if (procesy_uruchom("./komisja", i) == -1)
            return false;
    }
    for (int i = 0; i < liczba_egzaminatorow; i++) {
        if (procesy_uruchom("./egzaminator", i) == -1)
            return false;
    }
    return true;
}

int main(int argc, char* argv[])
{
    // przy zlych danych stary raport zostaje nienaruszony
    Parametry parametry = parametry_wczytaj(argc, argv);
    parametry_sprawdz(parametry);

    // przed logami, zeby drugi dyrektor nie skasowal raportu pierwszego
    PamiecDzielona* pamiec = ipc_utworz(parametry);

    logi_utworz(pamiec->start);
    logi_zapisz("dyrektor", "Start symulacji: " + parametry_opis(pamiec->parametry));

    bool uruchomieni = uruchom_pracownikow(parametry.K);

    // takze po bledzie czekamy na tych, ktorzy juz dzialaja
    int bledne = procesy_czekaj_na_wszystkie();

    logi_zapisz("dyrektor", "Koniec symulacji");
    logi_zamknij();
    ipc_usun();

    if (!uruchomieni || bledne > 0)
        return EXIT_FAILURE;
    return 0;
}
