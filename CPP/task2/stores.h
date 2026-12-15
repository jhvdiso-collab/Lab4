#pragma once
#include <cstddef>
#include <string>
#include <vector>
struct Store {
    std::string locality;
    std::string street;
    std::string house;
    std::string id;
};
bool loadStores(const std::string& csvPath, std::vector<Store>& storeList, std::string& errorMessage);
std::vector<std::size_t> findMatchingStoresSequential(const std::vector<Store>& storeList);
std::vector<std::size_t> findMatchingStoresParallel(const std::vector<Store>& storeList, int threadCount);
void printStores(const std::vector<Store>& storeList, const std::vector<std::size_t>& matchedIndexes);
