// glowny program: sprawdza parametry, tworzy IPC, uruchamia pozostale programy i po nich sprzata

#include "ipc.h"
#include "logi.h"
#include "parametry.h"
#include "procesy.h"
#include "wspolne.h"

#include <cstdlib>
#include <string>

#include <sys/types.h>

// uruchamia kilka procesow tego samego programu, zwraca, ile udalo sie utworzyc
static int uruchom_wiele(const char* program, int liczba)
{
    for (int i = 0; i < liczba; i++) {
        if (procesy_uruchom(program, std::to_string(i).c_str()) == -1)
            return i;
    }
    return liczba;
}

// kazdy uruchomiony proces dostaje jedna wiadomosc KONIEC
static void wyslij_koniec(int liczba_komisji, int liczba_egzaminatorow)
{
    Wiadomosc wiadomosc;
    wiadomosc.tresc = {KONIEC, 0, 0};

    for (int i = 0; i < liczba_komisji; i++) {
        wiadomosc.typ = skrzynka_komisji(i, PRZEWODNICZACY);
        kolejka_wyslij(KOL_KOMISJA, wiadomosc);
    }

    wiadomosc.typ = TYP_PROSBA;
    for (int i = 0; i < liczba_egzaminatorow; i++)
        kolejka_wyslij(KOL_EGZAMINATOR, wiadomosc);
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

    int komisje = uruchom_wiele("./komisja", LICZBA_KOMISJI);
    int egzaminatorzy = uruchom_wiele("./egzaminator", parametry.K);

    // generator tylko wtedy, gdy osrodek jest gotowy na kandydatow
    bool sukces = false;
    if (komisje == LICZBA_KOMISJI && egzaminatorzy == parametry.K) {
        pid_t generator = procesy_uruchom("./generator", nullptr);
        if (generator != -1)
            sukces = procesy_czekaj(generator);
    }

    // wszyscy kandydaci wyszli albo cos sie nie uruchomilo
    logi_zapisz("dyrektor", "Zakonczenie pracy komisji i egzaminatorow");
    wyslij_koniec(komisje, egzaminatorzy);
    if (procesy_czekaj_na_wszystkie() > 0)
        sukces = false;

    logi_zapisz("dyrektor", "Koniec symulacji");
    logi_zamknij();
    ipc_usun();

    return sukces ? EXIT_SUCCESS : EXIT_FAILURE;
}
