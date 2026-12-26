#ifndef PROCESY_H
#define PROCESY_H

// uruchamianie innych programow i czekanie na ich koniec

#include <string>

#include <sys/types.h>

// tworzy nowy proces i uruchamia w nim program z jednym argumentem (numerem)
// zwraca pid albo -1, gdy fork sie nie udal
pid_t procesy_uruchom(const char* program, int numer);

// czeka na koniec wszystkich procesow potomnych
// zwraca, ile z nich zakonczylo sie bledem
int procesy_czekaj_na_wszystkie();

#endif
