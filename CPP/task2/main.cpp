#include "stores.h"
#include <chrono>
#include <cstdlib>
#include <iostream>
#include <iomanip>
#include <string>
#include <vector>
using namespace std;
using Clock = chrono::steady_clock;

int main(int argc, char* argv[]) {
    string csvPath = "stores.csv";
    int threadCount = 4;
    for (int i = 1; i < argc; ++i) {
        const string argument = argv[i];
        if (argument == "--file" && i + 1 < argc) csvPath = argv[++i];
        else if (argument == "--threads" && i + 1 < argc) threadCount = atoi(argv[++i]);
        else if (argument == "--help") {
            cout << "Использование: task2 [--file stores.csv] [--threads N]\n";
            return 0;
        } else {
            cerr << "Неизвестный аргумент: " << argument << '\n';
            return 1;
        }
    }
    if (threadCount < 1 || threadCount > 256) {
        cerr << "Количество потоков должно быть от 1 до 256.\n";
        return 1;
    }
    vector<Store> storeList;
    string errorMessage;
    if (!loadStores(csvPath, storeList, errorMessage)) {
        cerr << "Ошибка загрузки CSV: " << errorMessage << '\n';
        return 1;
    }
    const auto sequentialStartTime = Clock::now();
    const auto sequentialMatches = findMatchingStoresSequential(storeList);
    const auto sequentialEndTime = Clock::now();
    const auto parallelStartTime = Clock::now();
    const auto parallelMatches = findMatchingStoresParallel(storeList, threadCount);
    const auto parallelEndTime = Clock::now();
    const double sequentialTimeMs = chrono::duration<double, milli>(sequentialEndTime - sequentialStartTime).count();
    const double parallelTimeMs = chrono::duration<double, milli>(parallelEndTime - parallelStartTime).count();
    cout << "Задание 2\n";
    cout << "Файл: " << csvPath << ", магазинов: " << storeList.size() << '\n';
    cout << "\nПоследовательно: "
         << sequentialMatches.size() << '\n';
    printStores(storeList, sequentialMatches);
    cout << "Время: " << fixed << setprecision(6) << sequentialTimeMs << " мс\n";
    cout << "\nПараллельно: "
         << "потоков: " << threadCount << ", найдено: " << parallelMatches.size() << '\n';
    printStores(storeList, parallelMatches);
    cout << "Время: " << fixed << setprecision(6) << parallelTimeMs << " мс\n";
    if (sequentialMatches != parallelMatches) {
        cerr << "Ошибка: последовательный и параллельный результаты различаются.\n";
        return 2;
    }
    cout << "\nРезультаты совпадают.\n";
    return 0;
}
