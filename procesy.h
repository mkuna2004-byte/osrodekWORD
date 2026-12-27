#ifndef PROCESY_H
#define PROCESY_H

// uruchamianie innych programow, czekanie na ich koniec i sygnaly z tym zwiazane

#include <ctime>
#include <sys/types.h>

// tworzy nowy proces i uruchamia w nim program, argument moze byc nullptr (brak)
// zwraca pid albo -1, gdy fork sie nie udal
// nowa_grupa: proces zostaje liderem nowej grupy, jego dzieci tez beda do niej nalezec
pid_t procesy_uruchom(const char* program, const char* argument, bool nowa_grupa = false);

// blokuje SIGINT, SIGTERM i SIGCHLD, od tej chwili odbiera je procesy_czekaj_na_sygnal
void procesy_zablokuj_sygnaly();

// spi, dopoki nie przyjdzie jeden z zablokowanych sygnalow, zwraca jego numer
// do_kiedy - chwila, po ktorej przestaje czekac i zwraca 0, nullptr = bez ograniczenia
int procesy_czekaj_na_sygnal(const struct timespec* do_kiedy);

// odbiera jeden zakonczony proces potomny bez czekania, zwraca jego pid albo 0, gdy takiego nie ma
// sukces = false, gdy proces zakonczyl sie bledem
pid_t procesy_odbierz(bool& sukces);

// czeka na koniec wszystkich procesow potomnych
// zwraca, ile z nich zakonczylo sie bledem
int procesy_czekaj_na_wszystkie();

#endif
