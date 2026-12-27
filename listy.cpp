#include "listy.h"
#include "bledy.h"

#include <cerrno>
#include <string>

#include <fcntl.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

const char* const LISTA_DOPUSZCZONYCH = "lista_dopuszczonych.txt";
const char* const LISTA_NIEDOPUSZCZONYCH = "lista_niedopuszczonych.txt";

static void utworz_plik(const char* plik)
{
    int deskryptor = open(plik, O_WRONLY | O_CREAT | O_TRUNC, 0600);
    if (deskryptor == -1)
        blad_krytyczny(plik);

    // plik mogl juz istniec z innymi prawami
    if (fchmod(deskryptor, 0600) == -1)
        blad_krytyczny(plik);
    if (close(deskryptor) == -1)
        blad_krytyczny(plik);
}

void listy_utworz()
{
    utworz_plik(LISTA_DOPUSZCZONYCH);
    utworz_plik(LISTA_NIEDOPUSZCZONYCH);
}

void listy_dopisz(const char* plik, const std::string& tekst)
{
    int deskryptor = open(plik, O_WRONLY | O_APPEND);
    if (deskryptor == -1)
        blad_krytyczny(plik);

    ssize_t zapisano = write(deskryptor, tekst.c_str(), tekst.size());
    if (zapisano == -1)
        blad_krytyczny(plik);
    if (static_cast<size_t>(zapisano) != tekst.size()) {
        errno = EIO;
        blad_krytyczny(plik);
    }

    if (close(deskryptor) == -1)
        blad_krytyczny(plik);
}
