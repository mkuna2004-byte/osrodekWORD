#ifndef LOGI_H
#define LOGI_H

#include <ctime>
#include <string>

// tworzy nowy, pusty raport (tylko dyrektor), start to poczatek symulacji
void logi_utworz(const struct timespec& start_symulacji);

// otwiera raport utworzony wczesniej przez dyrektora
void logi_dolacz(const struct timespec& start_symulacji);

// dopisuje do raportu jedna linie: [czas] [pid procesu] tekst
void logi_zapisz(const std::string& kto, const std::string& tekst);

void logi_zamknij();

#endif
