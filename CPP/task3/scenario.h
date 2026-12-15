#pragma once
#include "rw_lock.h"
#include <string>
struct ScenarioConfig {
    int readers = 5;
    int writers = 2;
    int iterations = 100;
    int delayUs = 50;
};
struct ScenarioResult {
    long long readOperations = 0;
    long long writeOperations = 0;
    long long finalValue = 0;
    long long readChecksum = 0;
    int conflictCount = 0;
    double elapsedMs = 0.0;
    bool isValid = false;
};
ScenarioResult runScenario(const std::string& title, IRWLock& lock, const ScenarioConfig& settings);
void printScenarioResult(const ScenarioResult& statistics);
