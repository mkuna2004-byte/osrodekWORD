// glowny program, wczytuje parametry i zapisuje w raporcie poczatek i koniec pracy

#include "ipc.h"
#include "logi.h"
#include "parametry.h"
#include "wspolne.h"

int main(int argc, char* argv[])
{
    // przy zlych danych stary raport zostaje nienaruszony
    Parametry parametry = parametry_wczytaj(argc, argv);
    parametry_sprawdz(parametry);

    // przed logami, zeby drugi dyrektor nie skasowal raportu pierwszego
    PamiecDzielona* pamiec = ipc_utworz(parametry);

    logi_utworz();
    logi_zapisz("dyrektor", "Start symulacji: " + parametry_opis(pamiec->parametry));
    logi_zapisz("dyrektor", "Koniec symulacji");
    logi_zamknij();
    ipc_usun();
    return 0;
}
