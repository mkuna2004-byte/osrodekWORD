#ifndef PROCESY_H
#define PROCESY_H

// uruchamianie innych programow i czekanie na ich koniec

#include <sys/types.h>

// tworzy nowy proces i uruchamia w nim program, argument moze byc nullptr (brak)
// zwraca pid albo -1, gdy fork sie nie udal
pid_t procesy_uruchom(const char* program, const char* argument);

// czeka na koniec jednego procesu potomnego, zwraca false, gdy zakonczyl sie bledem
bool procesy_czekaj(pid_t pid);

// czeka na koniec wszystkich procesow potomnych
// zwraca, ile z nich zakonczylo sie bledem
int procesy_czekaj_na_wszystkie();

#endif
