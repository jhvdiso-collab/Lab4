#include "benchmark.h"
#include <cstdlib>
#include <iostream>
#include <string>
using namespace std;

int main(int argc, char* argv[]) {
    int threadCount = 4, symbolsPerThread = 50000, barrierPhaseCount = 1000;
    for (int i = 1; i < argc; ++i) {
        const string argument = argv[i];
        if (argument == "--threads" && i + 1 < argc) threadCount = atoi(argv[++i]);
        else if (argument == "--iterations" && i + 1 < argc) symbolsPerThread = atoi(argv[++i]);
        else if (argument == "--barrier-rounds" && i + 1 < argc) barrierPhaseCount = atoi(argv[++i]);
        else if (argument == "--help") {
            cout << "Использование: task1 [--threads N] [--iterations N] [--barrier-rounds N]\n";
            return 0;
        } else {
            cerr << "Неизвестный аргумент: " << argument << '\n';
            return 1;
        }
    }
    if (threadCount < 1 || threadCount > 256 || symbolsPerThread < 1 || barrierPhaseCount < 1) {
        cerr << "Параметры должны быть положительными; threads не больше 256.\n";
        return 1;
    }
    cout << "Задание 1\n";
    cout << "Потоков: " << threadCount << ", символов на поток: " << symbolsPerThread << "\n\n";
    MutexLock mutex;
    SemaphoreLock semaphore;
    SpinLock spin;
    MonitorLock monitor;
    const LockBenchmarkResult measurements[] = {
        benchmarkLock("Mutex", mutex, threadCount, symbolsPerThread),
        benchmarkLock("Semaphore", semaphore, threadCount, symbolsPerThread),
        benchmarkLock("SpinLock", spin, threadCount, symbolsPerThread),
        benchmarkLock("Monitor", monitor, threadCount, symbolsPerThread)
    };
    bool allPassed = true;
    for (const auto& measurement : measurements) {
        printLockResult(measurement);
        allPassed = allPassed && measurement.isValid;
    }
    cout << "\nКоординация:\n";
    printCoordinationResult(benchmarkBarrier(threadCount, barrierPhaseCount));
    printCoordinationResult(benchmarkSpinWait(threadCount));
    cout << "Проверка: " << (allPassed ? "OK" : "ОШИБКА") << '\n';
    return allPassed ? 0 : 2;
}
