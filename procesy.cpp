#include "procesy.h"
#include "bledy.h"
#include "czas.h"

#include <cerrno>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <ctime>

#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

// sygnaly, na ktore dyrektor i generator czekaja w procesy_czekaj_na_sygnal
static sigset_t zestaw_sygnalow()
{
    sigset_t zestaw;
    if (sigemptyset(&zestaw) == -1
        || sigaddset(&zestaw, SIGINT) == -1
        || sigaddset(&zestaw, SIGTERM) == -1
        || sigaddset(&zestaw, SIGCHLD) == -1)
        blad_krytyczny("sigaddset");
    return zestaw;
}

pid_t procesy_uruchom(const char* program, const char* argument, bool nowa_grupa)
{
    sigset_t zestaw = zestaw_sygnalow();

    pid_t pid = fork();
    if (pid == -1) {
        perror("fork");
        return -1;
    }

    if (pid == 0) {
        if (nowa_grupa && setpgid(0, 0) == -1) {
            perror("setpgid");
            _exit(EXIT_FAILURE);
        }

        // blokada przechodzi przez exec, a ten proces ma sie dac zakonczyc sygnalem
        if (sigprocmask(SIG_UNBLOCK, &zestaw, nullptr) == -1) {
            perror("sigprocmask");
            _exit(EXIT_FAILURE);
        }

        // lista argumentow konczy sie na pierwszym nullptr, wiec argument moze nim byc
        execl(program, program, argument, static_cast<char*>(nullptr));

        // tu dochodzimy tylko wtedy, gdy exec sie nie udal
        // _exit, bo exit() wywolaloby ipc_usun odziedziczone po dyrektorze
        perror(program);
        _exit(EXIT_FAILURE);
    }

    // rodzic tez ustawia grupe, bo nie wiadomo, kto bedzie pierwszy
    // EACCES: dziecko zrobilo juz exec, czyli grupe ustawilo samo
    if (nowa_grupa && setpgid(pid, pid) == -1 && errno != EACCES)
        blad_krytyczny("setpgid");

    return pid;
}

void procesy_zablokuj_sygnaly()
{
    sigset_t zestaw = zestaw_sygnalow();
    if (sigprocmask(SIG_BLOCK, &zestaw, nullptr) == -1)
        blad_krytyczny("sigprocmask");
}

int procesy_czekaj_na_sygnal(const struct timespec* do_kiedy)
{
    sigset_t zestaw = zestaw_sygnalow();

    while (true) {
        int sygnal;
        if (do_kiedy == nullptr) {
            sygnal = sigwaitinfo(&zestaw, nullptr);
        } else {
            struct timespec limit = czas_pozostaly(*do_kiedy);
            sygnal = sigtimedwait(&zestaw, nullptr, &limit);
        }

        if (sygnal != -1)
            return sygnal;
        // EAGAIN: czas minal, a sygnalu nie bylo
        if (errno == EAGAIN)
            return 0;
        if (errno != EINTR)
            blad_krytyczny("sigtimedwait");
    }
}

// przy bledzie wypisuje komunikat i zwraca false
static bool sprawdz_status(pid_t pid, int status)
{
    if (WIFSIGNALED(status)) {
        // te sygnaly to zamowiony koniec, a nie awaria
        if (WTERMSIG(status) == SIGINT || WTERMSIG(status) == SIGTERM)
            return true;
        fprintf(stderr, "Blad: proces %d zabity sygnalem %d\n", pid, WTERMSIG(status));
        return false;
    }
    if (WEXITSTATUS(status) != 0) {
        fprintf(stderr, "Blad: proces %d zakonczyl sie kodem %d\n", pid, WEXITSTATUS(status));
        return false;
    }
    return true;
}

pid_t procesy_odbierz(bool& sukces)
{
    int status;
    pid_t pid = waitpid(-1, &status, WNOHANG);

    if (pid == -1) {
        if (errno == ECHILD)
            return 0;
        blad_krytyczny("waitpid");
    }

    if (pid > 0)
        sukces = sprawdz_status(pid, status);
    return pid;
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
