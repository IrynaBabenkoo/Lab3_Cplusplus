// Варіант 12, лабораторна робота 3, Бабенко Ірина

#include <iostream>
#include <thread>
#include <vector>
#include <barrier>
#include <map>
#include <mutex>
#include <syncstream>

#ifdef _WIN32
#include <windows.h>
#endif

constexpr int NT = 4;
constexpr int STEPS = 17;

// a=4, b=8, c=6, d=9, e=5, f=5, g=9, h=8, i=7, j=7
const char SCHEDULE[STEPS][NT] = {
    { 'a', 'a', 'a', 'a' },   // 4a
    { 'b', 'b', 'b', 'b' },   // 4b
    { 'b', 'b', 'b', 'b' },   // + 4b (разом 8)
    { 'c', 'c', 'c', 'c' },   // 4c
    { 'c', 'c', 'd', 'd' },   // +2c (разом 6), +2d
    { 'd', 'd', 'd', 'd' },   // +4d
    { 'd', 'd', 'd', 'e' },   // +3d (разом 9), +1e
    { 'e', 'e', 'e', 'e' },   // +4e (разом 5)
    { 'f', 'f', 'f', 'f' },   // 4f
    { 'f', 'g', 'g', 'g' },   // +1f (разом 5), +3g
    { 'g', 'g', 'g', 'g' },   // +4g
    { 'g', 'g', 'h', 'h' },   // +2g (разом 9), +2h
    { 'h', 'h', 'h', 'h' },   // +4h
    { 'h', 'h', 'i', 'i' },   // +2h (разом 8), +2i
    { 'i', 'i', 'i', 'i' },   // +4i
    { 'i', 'j', 'j', 'j' },   // +1i (разом 7), +3j
    { 'j', 'j', 'j', 'j' }    // +4j (разом 7)
};

void f(char set, int index)
{
    std::osyncstream out(std::cout);
    out << "З набору " << set << " виконано дію " << index << "." << '\n';
}

void worker(int tid,
    std::barrier<>& sync_point,
    std::map<char, int>& counters,
    std::mutex& counters_mutex)
{
    for (int step = 0; step < STEPS; ++step) {
        char set = SCHEDULE[step][tid];

        int my_index;
        {
            std::lock_guard<std::mutex> lock(counters_mutex);
            my_index = ++counters[set];  
        }
        f(set, my_index);
        sync_point.arrive_and_wait();
    }
}

int main()
{
#ifdef _WIN32
    SetConsoleOutputCP(1251);
    SetConsoleCP(1251);
#endif

    {
        std::osyncstream out(std::cout);
        out << "Обчислення розпочато." << std::endl;
    }

    std::map<char, int> counters = {
        { 'a', 0 }, { 'b', 0 }, { 'c', 0 }, { 'd', 0 }, { 'e', 0 },
        { 'f', 0 }, { 'g', 0 }, { 'h', 0 }, { 'i', 0 }, { 'j', 0 }
    };
    std::mutex counters_mutex;

    std::barrier sync_point(NT);

    std::vector<std::thread> threads;
    threads.reserve(NT);
    for (int tid = 0; tid < NT; ++tid) {
        threads.emplace_back(worker,
            tid,
            std::ref(sync_point),
            std::ref(counters),
            std::ref(counters_mutex));
    }

    for (auto& t : threads) {
        t.join();
    }

    {
        std::osyncstream out(std::cout);
        out << "Обчислення завершено." << std::endl;
    }

    return 0;
}
