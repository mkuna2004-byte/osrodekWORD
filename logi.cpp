#include "logi.h"
#include "bledy.h"

#include <cerrno>
#include <cstdio>
#include <ctime>
#include <string>

#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

static const char* const PLIK_RAPORTU = "raport.txt";
// otwarcie pliku raportu
static int deskryptor = -1;
static struct timespec start;

// zwraca liczbe sekund od startu symulacji
static double czas_od_startu()
{
    struct timespec teraz;
    if (clock_gettime(CLOCK_MONOTONIC, &teraz) == -1)
        blad_krytyczny("clock_gettime");

    return (teraz.tv_sec - start.tv_sec)
         + (teraz.tv_nsec - start.tv_nsec) / 1e9;
}

void logi_utworz(const struct timespec& start_symulacji)
{
    start = start_symulacji;

    // O_APPEND: kazdy zapis trafia na koniec pliku
    // O_CLOEXEC: exec zamyka deskryptor, nowy program otwiera raport sam
    deskryptor = open(PLIK_RAPORTU, O_WRONLY | O_CREAT | O_TRUNC | O_APPEND | O_CLOEXEC, 0600);
    if (deskryptor == -1)
        blad_krytyczny("open raport.txt");

    // nadawanie praw plikowi
    if (fchmod(deskryptor, 0600) == -1)
        blad_krytyczny("fchmod raport.txt");
}

void logi_dolacz(const struct timespec& start_symulacji)
{
    start = start_symulacji;

    deskryptor = open(PLIK_RAPORTU, O_WRONLY | O_APPEND | O_CLOEXEC);
    if (deskryptor == -1)
        blad_krytyczny("open raport.txt");
}

void logi_zapisz(const std::string& kto, const std::string& tekst)
{
    char czas[32];
    snprintf(czas, sizeof(czas), "%.3f", czas_od_startu());

    std::string linia = "[" + std::string(czas) + "] [" + kto + " "
                      + std::to_string(getpid()) + "] " + tekst + "\n";

    ssize_t zapisano = write(deskryptor, linia.c_str(), linia.size());
    if (zapisano == -1)
        blad_krytyczny("write raport.txt");

    if (static_cast<size_t>(zapisano) != linia.size()) {
        errno = EIO;
        blad_krytyczny("write raport.txt (niepelny zapis)");
    }
}

void logi_zamknij()
{
    if (close(deskryptor) == -1)
        blad_krytyczny("close raport.txt");
    deskryptor = -1;
}
