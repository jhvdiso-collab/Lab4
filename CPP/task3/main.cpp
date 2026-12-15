#include "scenario.h"
#include <cstdlib>
#include <iostream>
#include <string>
using namespace std;
namespace {
bool execute(const string& title, IRWLock& lock, const ScenarioConfig& settings) {
    cout << "\n" << title << ":\n";
    const auto statistics = runScenario(title, lock, settings);
    printScenarioResult(statistics);
    return statistics.isValid;
}
}
int main(int argc, char* argv[]) {
    ScenarioConfig settings;
    string priorityMode = "both";
    for (int i = 1; i < argc; ++i) {
        const string argument = argv[i];
        if (argument == "--readers" && i + 1 < argc) settings.readers = atoi(argv[++i]);
        else if (argument == "--writers" && i + 1 < argc) settings.writers = atoi(argv[++i]);
        else if (argument == "--iterations" && i + 1 < argc) settings.iterations = atoi(argv[++i]);
        else if (argument == "--delay-us" && i + 1 < argc) settings.delayUs = atoi(argv[++i]);
        else if (argument == "--mode" && i + 1 < argc) priorityMode = argv[++i];
        else if (argument == "--help") {
            cout << "Использование: task3 [--readers N] [--writers N] [--iterations N] "
                    "[--delay-us N] [--mode both|readers|writers]\n";
            return 0;
        } else {
            cerr << "Неизвестный аргумент: " << argument << '\n';
            return 1;
        }
    }
    if (settings.readers < 1 || settings.writers < 1 || settings.iterations < 1 || settings.delayUs < 0) {
        cerr << "Читатели, писатели и итерации должны быть положительными; задержка неотрицательна.\n";
        return 1;
    }
    if (priorityMode != "both" && priorityMode != "readers" && priorityMode != "writers") {
        cerr << "Режим должен быть both, readers или writers.\n";
        return 1;
    }
    bool allPassed = true;
    cout << "Задание 3\n"
         << "Читателей: " << settings.readers << ", писателей: " << settings.writers
         << ", операций на участника: " << settings.iterations
         << ", задержка: " << settings.delayUs << " мкс\n";
    if (priorityMode == "both" || priorityMode == "readers") {
        ReaderPriorityLock lock;
        if (!execute("Приоритет читателей", lock, settings)) allPassed = false;
    }
    if (priorityMode == "both" || priorityMode == "writers") {
        WriterPriorityLock lock;
        if (!execute("Приоритет писателей", lock, settings)) allPassed = false;
    }
    return allPassed ? 0 : 2;
}
