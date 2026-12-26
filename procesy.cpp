#include "procesy.h"
#include "bledy.h"

#include <cerrno>
#include <cstdio>
#include <cstdlib>

#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

pid_t procesy_uruchom(const char* program, const char* argument)
{
    pid_t pid = fork();
    if (pid == -1) {
        perror("fork");
        return -1;
    }

    if (pid == 0) {
        // lista argumentow konczy sie na pierwszym nullptr, wiec argument moze nim byc
        execl(program, program, argument, static_cast<char*>(nullptr));

        // tu dochodzimy tylko wtedy, gdy exec sie nie udal
        // _exit, bo exit() wywolaloby ipc_usun odziedziczone po dyrektorze
        perror(program);
        _exit(EXIT_FAILURE);
    }

    return pid;
}

// przy bledzie wypisuje komunikat i zwraca false
static bool sprawdz_status(pid_t pid, int status)
{
    if (WIFSIGNALED(status)) {
        fprintf(stderr, "Blad: proces %d zabity sygnalem %d\n", pid, WTERMSIG(status));
        return false;
    }
    if (WEXITSTATUS(status) != 0) {
        fprintf(stderr, "Blad: proces %d zakonczyl sie kodem %d\n", pid, WEXITSTATUS(status));
        return false;
    }
    return true;
}

bool procesy_czekaj(pid_t pid)
{
    int status;
    while (waitpid(pid, &status, 0) == -1) {
        if (errno != EINTR)
            blad_krytyczny("waitpid");
    }
    return sprawdz_status(pid, status);
}

int procesy_czekaj_na_wszystkie()
{
    int bledne = 0;

    while (true) {
        int status;
        pid_t pid = wait(&status);

        if (pid == -1) {
            if (errno == EINTR)
                continue;
            // ECHILD: nie ma juz zadnych procesow potomnych
            if (errno == ECHILD)
                return bledne;
            blad_krytyczny("wait");
        }

        if (!sprawdz_status(pid, status))
            bledne++;
    }
}
