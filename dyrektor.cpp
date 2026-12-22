// Dyrektor osrodka WORD - program glowny symulacji.
// Na razie tylko tworzy raport i zapisuje w nim poczatek i koniec pracy.

#include "logi.h"

int main()
{
    logi_utworz();
    logi_zapisz("dyrektor", "Start symulacji");
    logi_zapisz("dyrektor", "Koniec symulacji");
    logi_zamknij();
    return 0;
}
