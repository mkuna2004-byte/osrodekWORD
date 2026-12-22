#ifndef LOGI_H
#define LOGI_H

#include <string>

// Tworzy pusty plik raport.txt (prawa 0600) i zapamietuje czas startu.
// Stara zawartosc pliku jest kasowana. Wywoluje tylko dyrektor.
void logi_utworz();

// Dopisuje do raportu jedna linie: [czas] [kto pid] tekst
// kto   - nazwa programu, np. "dyrektor"
// tekst - tresc wpisu, bez znaku nowej linii
void logi_zapisz(const std::string& kto, const std::string& tekst);

// Zamyka plik raportu.
void logi_zamknij();

#endif
