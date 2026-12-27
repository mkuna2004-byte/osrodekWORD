#ifndef LISTY_H
#define LISTY_H

// pliki z listami kandydatow, prowadzi je dyrektor

#include <string>

extern const char* const LISTA_DOPUSZCZONYCH;
extern const char* const LISTA_NIEDOPUSZCZONYCH;

// tworzy obie listy puste, usuwa zawartosc z poprzedniego uruchomienia
void listy_utworz();

// dopisuje tekst na koncu podanej listy
void listy_dopisz(const char* plik, const std::string& tekst);

#endif
