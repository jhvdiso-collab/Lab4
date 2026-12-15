#include "scenario.h"
#include <atomic>
#include <barrier>
#include <chrono>
#include <iostream>
#include <iomanip>
#include <thread>
#include <vector>
using namespace std;
namespace {
class ReadGuard {
    IRWLock& lock_;
public:
    explicit ReadGuard(IRWLock& lock) : lock_(lock) { lock_.lockRead(); }
    ~ReadGuard() { lock_.unlockRead(); }
    ReadGuard(const ReadGuard&) = delete;
    ReadGuard& operator=(const ReadGuard&) = delete;
};
class WriteGuard {
    IRWLock& lock_;
public:
    explicit WriteGuard(IRWLock& lock) : lock_(lock) { lock_.lockWrite(); }
    ~WriteGuard() { lock_.unlockWrite(); }
    WriteGuard(const WriteGuard&) = delete;
    WriteGuard& operator=(const WriteGuard&) = delete;
};
void pauseIfNeeded(int delayUs) {
    if (delayUs > 0) this_thread::sleep_for(chrono::microseconds(delayUs));
}
}
ScenarioResult runScenario(const string&, IRWLock& lock, const ScenarioConfig& settings) {
    long long counterValue = 0;
    atomic<long long> readOperations{0}, writeOperations{0}, readChecksum{0};
    atomic<int> readingCount{0}, conflictCount{0};
    atomic<bool> writingActive{false};
    barrier startBarrier(settings.readers + settings.writers + 1);
    vector<thread> workers;
    workers.reserve(static_cast<size_t>(settings.readers + settings.writers));
    const auto startTime = chrono::steady_clock::now();
    for (int i = 0; i < settings.readers; ++i) {
        workers.emplace_back([&] {
            startBarrier.arrive_and_wait();
            for (int j = 0; j < settings.iterations; ++j) {
                ReadGuard guard(lock);
                readingCount.fetch_add(1, memory_order_acq_rel);
                if (writingActive.load(memory_order_acquire)) conflictCount.fetch_add(1);
                const long long observedValue = counterValue;
                readChecksum.fetch_add(observedValue, memory_order_relaxed);
                pauseIfNeeded(settings.delayUs);
                readingCount.fetch_sub(1, memory_order_acq_rel);
                readOperations.fetch_add(1, memory_order_relaxed);
            }
        });
    }
    for (int i = 0; i < settings.writers; ++i) {
        workers.emplace_back([&] {
            startBarrier.arrive_and_wait();
            for (int j = 0; j < settings.iterations; ++j) {
                WriteGuard guard(lock);
                if (writingActive.exchange(true, memory_order_acq_rel) || readingCount.load(memory_order_acquire) != 0) {
                    conflictCount.fetch_add(1, memory_order_relaxed);
                }
                ++counterValue;
                pauseIfNeeded(settings.delayUs);
                writingActive.store(false, memory_order_release);
                writeOperations.fetch_add(1, memory_order_relaxed);
            }
        });
    }
    startBarrier.arrive_and_wait();
    for (auto& worker : workers) worker.join();
    const auto endTime = chrono::steady_clock::now();
    ScenarioResult statistics;
    statistics.readOperations = readOperations.load();
    statistics.writeOperations = writeOperations.load();
    statistics.finalValue = counterValue;
    statistics.readChecksum = readChecksum.load();
    statistics.conflictCount = conflictCount.load();
    statistics.elapsedMs = chrono::duration<double, milli>(endTime - startTime).count();
    const long long expectedReadCount = static_cast<long long>(settings.readers) * settings.iterations;
    const long long expectedWriteCount = static_cast<long long>(settings.writers) * settings.iterations;
    statistics.isValid = statistics.readOperations == expectedReadCount && statistics.writeOperations == expectedWriteCount &&
                   statistics.finalValue == expectedWriteCount && statistics.conflictCount == 0;
    return statistics;
}
void printScenarioResult(const ScenarioResult& statistics) {
    cout << "Чтений: " << statistics.readOperations << '\n'
         << "Записей: " << statistics.writeOperations << '\n'
         << "Счётчик: " << statistics.finalValue << '\n'
         << "Сумма чтений: " << statistics.readChecksum << '\n'
         << "Конфликтов: " << statistics.conflictCount << '\n'
         << "Время: " << fixed << setprecision(3) << statistics.elapsedMs << " мс\n"
         << "Проверка: " << (statistics.isValid ? "OK" : "ОШИБКА") << '\n';
}
