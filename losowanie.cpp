#include "losowanie.h"

#include <random>

int losuj(int min, int max)
{
    // random_device daje kazdemu procesowi i watkowi inne ziarno, takze gdy startuja w tej samej chwili
    // thread_local: kazdy watek ma wlasny generator, wiec nie trzeba mutexa
    thread_local std::mt19937 generator(std::random_device{}());

    std::uniform_int_distribution<int> rozklad(min, max);
    return rozklad(generator);
}
