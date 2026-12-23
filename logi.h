#ifndef LOGI_H
#define LOGI_H

#include <string>

void logi_utworz();

// dopisuje do raportu jedna linie: [czas] [pid procesu] tekst
void logi_zapisz(const std::string& kto, const std::string& tekst);

void logi_zamknij();

#endif
