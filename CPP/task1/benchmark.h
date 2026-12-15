#pragma once
#include "locks.h"
#include <cstddef>
#include <string>
struct LockBenchmarkResult {
    std::string name;
    std::size_t operations = 0;
    double elapsedMs = 0.0;
    bool isValid = false;
};
struct CoordinationBenchmarkResult {
    std::string name;
    long long completedPhases = 0;
    double elapsedMs = 0.0;
};
LockBenchmarkResult benchmarkLock(const std::string& name, ILock& lock, int threadCount, int symbolsPerThread);
CoordinationBenchmarkResult benchmarkBarrier(int threadCount, int phaseCount);
CoordinationBenchmarkResult benchmarkSpinWait(int threadCount);
void printLockResult(const LockBenchmarkResult& measurement);
void printCoordinationResult(const CoordinationBenchmarkResult& measurement);
