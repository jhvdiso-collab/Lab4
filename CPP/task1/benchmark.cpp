#include "benchmark.h"
#include <atomic>
#include <barrier>
#include <chrono>
#include <iostream>
#include <iomanip>
#include <random>
#include <thread>
#include <vector>
using namespace std;
using Clock = chrono::steady_clock;
namespace {
void joinWorkers(vector<thread>& workers) {
    for (auto& worker : workers) worker.join();
}
double milliseconds(Clock::time_point startTime, Clock::time_point endTime) {
    return chrono::duration<double, milli>(endTime - startTime).count();
}
}
LockBenchmarkResult benchmarkLock(const string& name, ILock& lock, int threadCount, int symbolsPerThread) {
    const size_t expectedSymbols = static_cast<size_t>(threadCount) * static_cast<size_t>(symbolsPerThread);
    string generatedText;
    generatedText.reserve(expectedSymbols);
    barrier startBarrier(threadCount + 1);
    vector<thread> workers;
    workers.reserve(static_cast<size_t>(threadCount));
    for (int threadIndex = 0; threadIndex < threadCount; ++threadIndex) {
        workers.emplace_back([&, threadIndex] {
            const auto seed = static_cast<unsigned int>(Clock::now().time_since_epoch().count() + threadIndex * 7919);
            mt19937 generator(seed);
            uniform_int_distribution<int> asciiDistribution(33, 126);
            startBarrier.arrive_and_wait();
            for (int i = 0; i < symbolsPerThread; ++i) {
                const char symbol = static_cast<char>(asciiDistribution(generator));
                lock_guard<ILock> guard(lock);
                generatedText.push_back(symbol);
            }
        });
    }
    const auto startTime = Clock::now();
    startBarrier.arrive_and_wait();
    joinWorkers(workers);
    const auto endTime = Clock::now();
    bool isValid = generatedText.size() == expectedSymbols;
    for (unsigned char symbol : generatedText) {
        if (symbol < 33 || symbol > 126) {
            isValid = false;
            break;
        }
    }
    return {name, generatedText.size(), milliseconds(startTime, endTime), isValid};
}
CoordinationBenchmarkResult benchmarkBarrier(int threadCount, int phaseCount) {
    barrier phaseBarrier(threadCount + 1);
    vector<thread> workers;
    workers.reserve(static_cast<size_t>(threadCount));
    for (int i = 0; i < threadCount; ++i) {
        workers.emplace_back([&] {
            for (int round = 0; round < phaseCount; ++round) phaseBarrier.arrive_and_wait();
        });
    }
    const auto startTime = Clock::now();
    for (int round = 0; round < phaseCount; ++round) phaseBarrier.arrive_and_wait();
    joinWorkers(workers);
    const auto endTime = Clock::now();
    return {"Barrier", static_cast<long long>(threadCount) * phaseCount, milliseconds(startTime, endTime)};
}
CoordinationBenchmarkResult benchmarkSpinWait(int threadCount) {
    atomic<bool> startSignal{false};
    atomic<int> readyCount{0}, finishedCount{0};
    vector<thread> workers;
    workers.reserve(static_cast<size_t>(threadCount));
    for (int i = 0; i < threadCount; ++i) {
        workers.emplace_back([&] {
            readyCount.fetch_add(1, memory_order_release);
            while (!startSignal.load(memory_order_acquire)) this_thread::yield();
            finishedCount.fetch_add(1, memory_order_relaxed);
        });
    }
    while (readyCount.load(memory_order_acquire) != threadCount) this_thread::yield();
    const auto startTime = Clock::now();
    startSignal.store(true, memory_order_release);
    while (finishedCount.load(memory_order_acquire) != threadCount) this_thread::yield();
    joinWorkers(workers);
    const auto endTime = Clock::now();
    return {"SpinWait", threadCount, milliseconds(startTime, endTime)};
}
void printLockResult(const LockBenchmarkResult& measurement) {
    cout << measurement.name << ": "
         << measurement.operations << " операций, "
         << fixed << setprecision(3) << measurement.elapsedMs << " мс, "
         << (measurement.isValid ? "OK" : "ОШИБКА") << '\n';
}
void printCoordinationResult(const CoordinationBenchmarkResult& measurement) {
    cout << measurement.name << ": "
         << (measurement.name == "Barrier" ? "прохождений: " : "потоков: ")
         << measurement.completedPhases << ", " << fixed << setprecision(3)
         << measurement.elapsedMs << " мс\n";
}
