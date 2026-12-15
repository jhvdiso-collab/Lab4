#include "stores.h"
#include <atomic>
#include <cctype>
#include <fstream>
#include <iostream>
#include <thread>
using namespace std;
namespace {
string trim(string value) {
    size_t first = 0, last = value.size();
    while (first < last && isspace(static_cast<unsigned char>(value[first]))) ++first;
    while (last > first && isspace(static_cast<unsigned char>(value[last - 1]))) --last;
    return value.substr(first, last - first);
}
vector<string> splitSemicolon(const string& line) {
    vector<string> fields;
    string field;
    bool insideQuotes = false;
    for (size_t i = 0; i < line.size(); ++i) {
        const char character = line[i];
        if (character == '"') {
            if (insideQuotes && i + 1 < line.size() && line[i + 1] == '"') {
                field.push_back('"');
                ++i;
            } else {
                insideQuotes = !insideQuotes;
            }
        } else if (character == ';' && !insideQuotes) {
            fields.push_back(trim(field));
            field.clear();
        } else {
            field.push_back(character);
        }
    }
    fields.push_back(trim(field));
    return fields;
}
bool matchesAnotherLocality(const vector<Store>& storeList, size_t index) {
    const Store& currentStore = storeList[index];
    for (const Store& otherStore : storeList) {
        if (currentStore.street == otherStore.street && currentStore.locality != otherStore.locality) return true;
    }
    return false;
}
}
bool loadStores(const string& csvPath, vector<Store>& storeList, string& errorMessage) {
    ifstream csvFile(csvPath);
    if (!csvFile) {
        errorMessage = "Не удалось открыть файл: " + csvPath;
        return false;
    }
    string line;
    if (!getline(csvFile, line)) {
        errorMessage = "CSV-файл пустой: " + csvPath;
        return false;
    }
    size_t lineNumber = 1;
    while (getline(csvFile, line)) {
        ++lineNumber;
        if (!line.empty() && line.back() == '\r') line.pop_back();
        if (trim(line).empty()) continue;
        const auto fields = splitSemicolon(line);
        if (fields.size() != 4) {
            errorMessage = "В строке " + to_string(lineNumber) + " должно быть ровно 4 поля, разделённых ';'.";
            return false;
        }
        for (const auto& field : fields) {
            if (field.empty()) {
                errorMessage = "В строке " + to_string(lineNumber) + " есть пустое поле.";
                return false;
            }
        }
        storeList.push_back({fields[0], fields[1], fields[2], fields[3]});
    }
    if (storeList.empty()) {
        errorMessage = "В CSV-файле нет записей о магазинах.";
        return false;
    }
    return true;
}
vector<size_t> findMatchingStoresSequential(const vector<Store>& storeList) {
    vector<size_t> matchedIndexes;
    for (size_t i = 0; i < storeList.size(); ++i) {
        if (matchesAnotherLocality(storeList, i)) matchedIndexes.push_back(i);
    }
    return matchedIndexes;
}
vector<size_t> findMatchingStoresParallel(const vector<Store>& storeList, int threadCount) {
    if (storeList.empty()) return {};
    if (threadCount < 1) threadCount = 1;
    if (threadCount > static_cast<int>(storeList.size())) threadCount = static_cast<int>(storeList.size());
    atomic<size_t> nextStoreIndex{0};
    vector<unsigned char> matchFlags(storeList.size(), 0);
    vector<thread> workers;
    workers.reserve(static_cast<size_t>(threadCount));
    for (int worker = 0; worker < threadCount; ++worker) {
        workers.emplace_back([&] {
            size_t index = nextStoreIndex.fetch_add(1, memory_order_relaxed);
            while (index < storeList.size()) {
                matchFlags[index] = matchesAnotherLocality(storeList, index);
                index = nextStoreIndex.fetch_add(1, memory_order_relaxed);
            }
        });
    }
    for (auto& worker : workers) worker.join();
    vector<size_t> matchedIndexes;
    for (size_t i = 0; i < matchFlags.size(); ++i) {
        if (matchFlags[i]) matchedIndexes.push_back(i);
    }
    return matchedIndexes;
}
void printStores(const vector<Store>& storeList, const vector<size_t>& matchedIndexes) {
    if (matchedIndexes.empty()) {
        cout << "Нет совпадений.\n";
        return;
    }
    for (size_t index : matchedIndexes) {
        const Store& store = storeList[index];
        cout << store.id << " " << store.locality
             << ", " << store.street << ", " << store.house << '\n';
    }
}
