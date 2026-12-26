// glowny program: sprawdza parametry, tworzy IPC, uruchamia pozostale programy i po nich sprzata

#include "ipc.h"
#include "logi.h"
#include "parametry.h"
#include "procesy.h"
#include "wspolne.h"

#include <cstdlib>
#include <string>

// uruchamia komisje, egzaminatorow i generator, zwraca false, gdy ktoregos nie udalo sie utworzyc
static bool uruchom_programy(int liczba_egzaminatorow)
{
    for (int i = 0; i < LICZBA_KOMISJI; i++) {
        if (procesy_uruchom("./komisja", std::to_string(i).c_str()) == -1)
            return false;
    }
    for (int i = 0; i < liczba_egzaminatorow; i++) {
        if (procesy_uruchom("./egzaminator", std::to_string(i).c_str()) == -1)
            return false;
    }

    // na koncu, zeby kandydaci przyszli do gotowego osrodka
    return procesy_uruchom("./generator", nullptr) != -1;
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

    bool uruchomieni = uruchom_programy(parametry.K);

    // takze po bledzie czekamy na tych, ktorzy juz dzialaja
    int bledne = procesy_czekaj_na_wszystkie();

    logi_zapisz("dyrektor", "Koniec symulacji");
    logi_zamknij();
    ipc_usun();

    if (!uruchomieni || bledne > 0)
        return EXIT_FAILURE;
    return 0;
}
