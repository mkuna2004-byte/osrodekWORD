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

static int deskryptor = -1;       // otwarty plik raportu
static struct timespec start;     // chwila rozpoczecia symulacji

// Zwraca liczbe sekund od startu symulacji.
// CLOCK_MONOTONIC nie cofa sie przy zmianie zegara systemowego.
static double czas_od_startu()
{
    struct timespec teraz;
    if (clock_gettime(CLOCK_MONOTONIC, &teraz) == -1)
        blad_krytyczny("clock_gettime");

    return (teraz.tv_sec - start.tv_sec)
         + (teraz.tv_nsec - start.tv_nsec) / 1e9;
}

void logi_utworz()
{
    if (clock_gettime(CLOCK_MONOTONIC, &start) == -1)
        blad_krytyczny("clock_gettime");

    // O_APPEND: kazdy zapis trafia na koniec pliku, takze gdy pisze wiele procesow
    deskryptor = open(PLIK_RAPORTU, O_WRONLY | O_CREAT | O_TRUNC | O_APPEND, 0600);
    if (deskryptor == -1)
        blad_krytyczny("open raport.txt");

    // open nadaje prawa tylko nowemu plikowi, wiec dla starego ustawiamy je tutaj
    if (fchmod(deskryptor, 0600) == -1)
        blad_krytyczny("fchmod raport.txt");
}

void logi_zapisz(const std::string& kto, const std::string& tekst)
{
    char czas[32];
    snprintf(czas, sizeof(czas), "%.3f", czas_od_startu());

    std::string linia = "[" + std::string(czas) + "] [" + kto + " "
                      + std::to_string(getpid()) + "] " + tekst + "\n";

    // Cala linia w jednym write(), zeby wpisy roznych procesow sie nie mieszaly
    ssize_t zapisano = write(deskryptor, linia.c_str(), linia.size());
    if (zapisano == -1)
        blad_krytyczny("write raport.txt");

    // Niepelny zapis (np. brak miejsca na dysku) nie ustawia errno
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
