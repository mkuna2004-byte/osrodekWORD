// kandydat na kierowce

#include "czas.h"
#include "ipc.h"
#include "logi.h"
#include "losowanie.h"
#include "parametry.h"
#include "sale.h"
#include "wspolne.h"

#include <cstdio>
#include <cstdlib>
#include <string>

#include <sys/types.h>
#include <unistd.h>

// czas jednej proby na placu albo w miescie w milisekundach
static const int MIN_JAZDA = 300;
static const int MAKS_JAZDA = 800;

static Kandydat losuj_dane()
{
    Kandydat dane;
    dane.pid = getpid();
    // 1% kandydatow niepelnoletnich
    dane.wiek = losuj(1, 100) == 1 ? losuj(16, 17) : losuj(18, 70);
    // 5% zdana teoria
    dane.ma_teorie = losuj(1, 100) <= 5;
    dane.wiedza = losuj(70, 100);
    return dane;
}

// wpisuje dane kandydata do pamieci i ustawia go na koncu kolejki
// zwraca jego miejsce albo 0, gdy obie tury juz sie odbyly
static int stan_w_kolejce(PamiecDzielona* pamiec, int numer, const Kandydat& dane)
{
    int miejsce = 0;

    semafor_zajmij(SEM_MUTEX);
    if (!pamiec->tury_zakonczone) {
        pamiec->kandydaci[numer] = dane;
        pamiec->przed_budynkiem[pamiec->liczba_przed_budynkiem] = numer;
        pamiec->liczba_przed_budynkiem++;
        miejsce = pamiec->liczba_przed_budynkiem;
    }
    semafor_zwolnij(SEM_MUTEX);

    return miejsce;
}

// spi, dopoki nie przyjdzie decyzja, co dalej z kandydatem
// zwraca numer komisji, do ktorej ma wejsc, albo -1, gdy ma wyjsc z osrodka
static int czekaj_na_decyzje(int numer, const std::string& nazwa)
{
    Wiadomosc wiadomosc;
    kolejka_odbierz(KOL_KANDYDAT, numer + 1, wiadomosc);

    if (wiadomosc.tresc.rodzaj == ODMOWA)
        logi_zapisz(nazwa, "Niedopuszczony, jest niepelnoletni");
    else if (wiadomosc.tresc.rodzaj == DO_DOMU)
        logi_zapisz(nazwa, "Odeslany do domu");
    else if (wiadomosc.tresc.rodzaj == WEJDZ)
        return wiadomosc.tresc.wartosc;

    return -1;
}

static void wyslij_do_komisji(int numer, int komisja, int osoba, int rodzaj)
{
    Wiadomosc wiadomosc;
    wiadomosc.typ = skrzynka_komisji(komisja, osoba);
    wiadomosc.tresc = {rodzaj, numer, 0};
    kolejka_wyslij(KOL_KOMISJA, wiadomosc);
}

// zglasza przewodniczacemu zdana teorie i czeka na potwierdzenie
static void zglos_zdana_teorie(int numer, int komisja, const std::string& nazwa)
{
    wyslij_do_komisji(numer, komisja, PRZEWODNICZACY, MAM_TEORIE);

    Wiadomosc wiadomosc;
    kolejka_odbierz(KOL_KANDYDAT, numer + 1, wiadomosc);
    logi_zapisz(nazwa, "Zdana teoria potwierdzona, bez pytan");
}

// prosi cala komisje o pytania i czeka, az przyjda wszystkie trzy paczki
static void odbierz_pytania(int numer, int komisja, const std::string& nazwa)
{
    for (int osoba = 0; osoba < OSOBY_W_KOMISJI; osoba++)
        wyslij_do_komisji(numer, komisja, osoba, PROSBA_O_PYTANIA);

    int liczba_pytan = 0;
    for (int i = 0; i < OSOBY_W_KOMISJI; i++) {
        Wiadomosc wiadomosc;
        kolejka_odbierz(KOL_KANDYDAT, numer + 1, wiadomosc);
        liczba_pytan += wiadomosc.tresc.wartosc;
    }
    logi_zapisz(nazwa, "Ma wszystkie pytania: " + std::to_string(liczba_pytan));
}

// przygotowuje sie, siada przed komisja, odpowiada i czeka na ocene koncowa
// zwraca true, gdy zaliczyl teorie
static bool odpowiadaj(int numer, int komisja, int Ti, const std::string& nazwa)
{
    int przygotowanie = losuj(0, Ti * 1000);
    logi_zapisz(nazwa, "Przygotowuje sie " + std::to_string(przygotowanie) + " ms");
    czas_czekaj(przygotowanie);

    // przed kazda komisja odpowiada tylko jedna osoba naraz
    semafor_zajmij(SEM_KRZESLO + komisja);
    logi_zapisz(nazwa, "Siada przed komisja " + std::to_string(komisja + 1));

    for (int osoba = 0; osoba < OSOBY_W_KOMISJI; osoba++)
        wyslij_do_komisji(numer, komisja, osoba, ODPOWIEDZI);

    Wiadomosc wiadomosc;
    kolejka_odbierz(KOL_KANDYDAT, numer + 1, wiadomosc);
    int wynik = wiadomosc.tresc.wartosc;
    bool zaliczona = wynik >= PROG_TEORII;
    logi_zapisz(nazwa, std::string(zaliczona ? "Teoria zaliczona" : "Teoria niezaliczona")
                       + ", wynik " + std::to_string(wynik) + "%");

    semafor_zwolnij(SEM_KRZESLO + komisja);
    return zaliczona;
}

// pobyt w sali, od wejscia do zwolnienia miejsca
// zwraca true, gdy kandydat moze isc na praktyke
static bool zdawaj_teorie(PamiecDzielona* pamiec, int numer, int komisja, bool ma_teorie,
                          const std::string& nazwa)
{
    std::string sala = "sali komisji " + std::to_string(komisja + 1);

    logi_zapisz(nazwa, "Wejscie do " + sala);
    bool zaliczona = true;
    if (ma_teorie) {
        zglos_zdana_teorie(numer, komisja, nazwa);
    } else {
        odbierz_pytania(numer, komisja, nazwa);
        zaliczona = odpowiadaj(numer, komisja, pamiec->parametry.Ti, nazwa);
    }
    logi_zapisz(nazwa, "Wyjscie z " + sala);

    sale_zwolnij_miejsce(pamiec, komisja);
    return zaliczona;
}

// czeka na wolnego egzaminatora i wykonuje jego polecenia az do wyniku
static void zdawaj_praktyke(int numer, const std::string& nazwa)
{
    Wiadomosc wiadomosc;
    wiadomosc.typ = TYP_PROSBA;
    wiadomosc.tresc = {PROSBA_O_PRAKTYKE, numer, 0};
    logi_zapisz(nazwa, "Czeka na egzaminatora");
    kolejka_wyslij(KOL_EGZAMINATOR, wiadomosc);

    while (true) {
        kolejka_odbierz(KOL_KANDYDAT, numer + 1, wiadomosc);
        if (wiadomosc.tresc.rodzaj == WYNIK_PRAKTYKI)
            break;

        int egzaminator = wiadomosc.tresc.nadawca;
        logi_zapisz(nazwa, std::string("Jedzie: ") + NAZWY_ZADAN[wiadomosc.tresc.wartosc]
                           + ", egzaminator " + std::to_string(egzaminator + 1));
        czas_czekaj(losuj(MIN_JAZDA, MAKS_JAZDA));

        wiadomosc.typ = skrzynka_egzaminatora(egzaminator);
        wiadomosc.tresc = {WYKONANE, numer, 0};
        kolejka_wyslij(KOL_EGZAMINATOR, wiadomosc);
    }

    logi_zapisz(nazwa, wiadomosc.tresc.wartosc == 1 ? "Praktyka zaliczona"
                                                    : "Praktyka niezaliczona");
}

int main(int argc, char* argv[])
{
    if (argc != 2) {
        fprintf(stderr, "Uzycie: %s numer (program uruchamia generator)\n", argv[0]);
        return EXIT_FAILURE;
    }

    int numer = parametry_liczba(argv[1], "numer kandydata");

    // liczbe kandydatow znamy dopiero z pamieci dzielonej
    PamiecDzielona* pamiec = ipc_dolacz();
    if (numer < 0 || numer >= pamiec->parametry.N) {
        fprintf(stderr, "Blad: numer kandydata (%d) musi byc od 0 do %d\n",
                numer, pamiec->parametry.N - 1);
        return EXIT_FAILURE;
    }

    logi_dolacz(pamiec->start);

    std::string nazwa = "kandydat " + std::to_string(numer + 1);
    Kandydat dane = losuj_dane();
    logi_zapisz(nazwa, "Przyjscie do osrodka, wiek " + std::to_string(dane.wiek)
                       + ", wiedza " + std::to_string(dane.wiedza) + "%"
                       + (dane.ma_teorie ? ", ma zdana teorie" : ""));

    int miejsce = stan_w_kolejce(pamiec, numer, dane);
    if (miejsce == 0) {
        logi_zapisz(nazwa, "Spozniony, obie tury juz sie odbyly");
    } else {
        logi_zapisz(nazwa, "Czeka przed budynkiem, miejsce " + std::to_string(miejsce));
        int komisja = czekaj_na_decyzje(numer, nazwa);
        if (komisja != -1 && zdawaj_teorie(pamiec, numer, komisja, dane.ma_teorie, nazwa))
            zdawaj_praktyke(numer, nazwa);
    }

    logi_zapisz(nazwa, "Wyjscie z osrodka");

    logi_zamknij();
    ipc_odlacz();
    return 0;
}
