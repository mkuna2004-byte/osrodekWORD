// glowny program: sprawdza parametry, tworzy IPC, uruchamia pozostale programy i po nich sprzata

#include "ipc.h"
#include "logi.h"
#include "parametry.h"
#include "procesy.h"
#include "wspolne.h"

#include <algorithm>
#include <cerrno>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <vector>

#include <sys/types.h>

// procesy, ktorych jeszcze nie odebral waitpid
static std::vector<pid_t> pracownicy;   // komisje i egzaminatorzy
static pid_t generator = -1;            // takze numer grupy generatora i kandydatow

// uruchamia kilka procesow tego samego programu
static bool uruchom_wiele(const char* program, int liczba)
{
    for (int i = 0; i < liczba; i++) {
        pid_t pid = procesy_uruchom(program, std::to_string(i).c_str());
        if (pid == -1)
            return false;
        pracownicy.push_back(pid);
    }
    return true;
}

// generator na koncu, zeby kandydaci przyszli do gotowego osrodka
static bool uruchom_programy(int liczba_egzaminatorow)
{
    if (!uruchom_wiele("./komisja", LICZBA_KOMISJI))
        return false;
    if (!uruchom_wiele("./egzaminator", liczba_egzaminatorow))
        return false;

    generator = procesy_uruchom("./generator", nullptr, true);
    return generator != -1;
}

// spi do konca generatora, czyli do wyjscia ostatniego kandydata
// zwraca false, gdy trzeba przerwac symulacje (Ctrl+C albo awaria procesu)
static bool czekaj_na_kandydatow()
{
    while (true) {
        int sygnal = procesy_czekaj_na_sygnal(nullptr);
        if (sygnal != SIGCHLD) {
            logi_zapisz("dyrektor", "Przerwanie sygnalem " + std::to_string(sygnal));
            return false;
        }

        // jeden SIGCHLD moze oznaczac kilka zakonczonych procesow
        bool sukces;
        pid_t pid;
        while ((pid = procesy_odbierz(sukces)) > 0) {
            if (pid == generator && sukces)
                return true;

            // pracownik nie powinien skonczyc przed wiadomoscia KONIEC
            pracownicy.erase(std::remove(pracownicy.begin(), pracownicy.end(), pid),
                             pracownicy.end());
            logi_zapisz("dyrektor", "Przerwanie, awaria procesu " + std::to_string(pid));
            return false;
        }
    }
}

// kazda komisja i kazdy egzaminator dostaje jedna wiadomosc KONIEC
static void wyslij_koniec(int liczba_egzaminatorow)
{
    Wiadomosc wiadomosc;
    wiadomosc.tresc = {KONIEC, 0, 0};

    for (int i = 0; i < LICZBA_KOMISJI; i++) {
        wiadomosc.typ = skrzynka_komisji(i, PRZEWODNICZACY);
        kolejka_wyslij(KOL_KOMISJA, wiadomosc);
    }

    wiadomosc.typ = TYP_PROSBA;
    for (int i = 0; i < liczba_egzaminatorow; i++)
        kolejka_wyslij(KOL_EGZAMINATOR, wiadomosc);
}

// konczy sygnalem wszystkie procesy, ktore jeszcze dzialaja
static void przerwij_wszystkich()
{
    for (pid_t pid : pracownicy) {
        if (kill(pid, SIGTERM) == -1)
            perror("kill");
    }

    // ujemny numer oznacza cala grupe, ESRCH: nikogo juz w niej nie ma
    if (generator != -1 && kill(-generator, SIGTERM) == -1 && errno != ESRCH)
        perror("kill");
}

int main(int argc, char* argv[])
{
    // przy zlych danych stary raport zostaje nienaruszony
    Parametry parametry = parametry_wczytaj(argc, argv);
    parametry_sprawdz(parametry);

    // przed utworzeniem IPC, zeby Ctrl+C nie przerwal nas bez sprzatania
    procesy_zablokuj_sygnaly();

    // przed logami, zeby drugi dyrektor nie skasowal raportu pierwszego
    PamiecDzielona* pamiec = ipc_utworz(parametry);

    logi_utworz(pamiec->start);
    logi_zapisz("dyrektor", "Start symulacji: " + parametry_opis(pamiec->parametry));

    bool sukces = uruchom_programy(parametry.K) && czekaj_na_kandydatow();
    if (sukces) {
        logi_zapisz("dyrektor", "Zakonczenie pracy komisji i egzaminatorow");
        wyslij_koniec(parametry.K);
    } else {
        przerwij_wszystkich();
    }

    if (procesy_czekaj_na_wszystkie() > 0)
        sukces = false;

    logi_zapisz("dyrektor", "Koniec symulacji");
    logi_zamknij();
    ipc_usun();

    return sukces ? EXIT_SUCCESS : EXIT_FAILURE;
}
