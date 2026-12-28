// glowny program: sprawdza parametry, tworzy IPC, uruchamia pozostale programy i po nich sprzata

#include "czas.h"
#include "ipc.h"
#include "listy.h"
#include "logi.h"
#include "parametry.h"
#include "procesy.h"
#include "sale.h"
#include "wspolne.h"

#include <algorithm>
#include <cerrno>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <ctime>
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

// dopisuje kandydatow z jednej tury do podanej listy
static void zapisz_liste(const char* plik, int tura, const PamiecDzielona* pamiec,
                         const std::vector<int>& numery)
{
    std::string tekst;
    for (int numer : numery) {
        const Kandydat& dane = pamiec->kandydaci[numer];
        tekst += "pid " + std::to_string(dane.pid)
               + ", kandydat " + std::to_string(numer + 1)
               + ", wiek " + std::to_string(dane.wiek)
               + ", tura " + std::to_string(tura) + "\n";
    }
    listy_dopisz(plik, tekst);
}

// wpuszcza wszystkich, ktorzy czekaja przed budynkiem, i sprawdza ich wiek
static void przeprowadz_ture(PamiecDzielona* pamiec, int tura)
{
    logi_zapisz("dyrektor", "Poczatek tury " + std::to_string(tura));
    std::vector<int> dopuszczeni;
    std::vector<int> niedopuszczeni;

    semafor_zajmij(SEM_MUTEX);
    for (int i = 0; i < pamiec->liczba_przed_budynkiem; i++) {
        int numer = pamiec->przed_budynkiem[i];
        if (pamiec->kandydaci[numer].wiek >= PELNOLETNOSC) {
            pamiec->do_teorii[pamiec->liczba_do_teorii] = numer;
            pamiec->liczba_do_teorii++;
            dopuszczeni.push_back(numer);
        } else {
            kolejka_do_kandydata(numer, ODMOWA, 0);
            niedopuszczeni.push_back(numer);
        }
    }
    pamiec->liczba_przed_budynkiem = 0;

    // razem z oproznieniem kolejki, zeby nikt nie zostal w niej po ostatniej turze
    if (tura == LICZBA_TUR)
        pamiec->tury_zakonczone = true;

    sale_przydziel_miejsca(pamiec);
    semafor_zwolnij(SEM_MUTEX);

    zapisz_liste(LISTA_DOPUSZCZONYCH, tura, pamiec, dopuszczeni);
    zapisz_liste(LISTA_NIEDOPUSZCZONYCH, tura, pamiec, niedopuszczeni);
    logi_zapisz("dyrektor", "Tura " + std::to_string(tura)
                + ": dopuszczeni " + std::to_string(dopuszczeni.size())
                + ", niedopuszczeni " + std::to_string(niedopuszczeni.size()));
}

// o Tk czekajacy na teorie ida do domu, a osoby w salach koncza egzamin
static void zamknij_osrodek(PamiecDzielona* pamiec)
{
    semafor_zajmij(SEM_MUTEX);
    int czekajacy = pamiec->liczba_do_teorii - pamiec->wpuszczeni_do_teorii;
    pamiec->koniec_dnia = true;
    sale_przydziel_miejsca(pamiec);
    semafor_zwolnij(SEM_MUTEX);

    logi_zapisz("dyrektor", "Zamkniecie osrodka, odeslani do domu: " + std::to_string(czekajacy));
}

// otwiera osrodek, przeprowadza obie tury, zamyka go o Tk i czeka na koniec generatora, czyli na wyjscie ostatniego kandydata
// zwraca false, gdy trzeba przerwac symulacje (Ctrl+C albo awaria procesu)
static bool prowadz_dzien(PamiecDzielona* pamiec)
{
    // zdarzenie 0 to otwarcie osrodka, 1 i 2 to tury teorii, a 3 to zamkniecie
    const int LICZBA_ZDARZEN = LICZBA_TUR + 2;
    const int godziny[LICZBA_ZDARZEN] = {pamiec->parametry.Tp, pamiec->parametry.T1,
                                         pamiec->parametry.T2, pamiec->parametry.Tk};
    int zdarzenie = 0;

    while (true) {
        int sygnal;
        if (zdarzenie < LICZBA_ZDARZEN) {
            struct timespec chwila = czas_dodaj(pamiec->start, godziny[zdarzenie] * 1000);
            sygnal = procesy_czekaj_na_sygnal(&chwila);
        } else {
            sygnal = procesy_czekaj_na_sygnal(nullptr);
        }

        // 0 - nie bylo sygnalu, za to nadeszla godzina zdarzenia
        if (sygnal == 0) {
            if (zdarzenie == 0)
                logi_zapisz("dyrektor", "Otwarcie osrodka");
            else if (zdarzenie <= LICZBA_TUR)
                przeprowadz_ture(pamiec, zdarzenie);
            else
                zamknij_osrodek(pamiec);
            zdarzenie++;
            continue;
        }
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

// kazda osoba w komisji i kazdy egzaminator dostaje jedna wiadomosc KONIEC
static void wyslij_koniec(int liczba_egzaminatorow)
{
    Wiadomosc wiadomosc;
    wiadomosc.tresc = {KONIEC, 0, 0};

    for (int i = 0; i < LICZBA_KOMISJI; i++) {
        for (int osoba = 0; osoba < OSOBY_W_KOMISJI; osoba++) {
            wiadomosc.typ = skrzynka_komisji(i, osoba);
            kolejka_wyslij(KOL_KOMISJA, wiadomosc);
        }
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
    listy_utworz();
    logi_zapisz("dyrektor", "Start symulacji: " + parametry_opis(pamiec->parametry));

    bool sukces = uruchom_programy(parametry.K) && prowadz_dzien(pamiec);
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
