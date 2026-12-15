#include "locks.h"
#include <thread>
using namespace std;

void MutexLock::lock() { accessMutex_.lock(); }
void MutexLock::unlock() { accessMutex_.unlock(); }
void SemaphoreLock::lock() { permit_.acquire(); }
void SemaphoreLock::unlock() { permit_.release(); }

void SpinLock::lock() {
    while (lockedFlag_.test_and_set(memory_order_acquire)) {
        this_thread::yield();
    }
}
void SpinLock::unlock() { lockedFlag_.clear(memory_order_release); }

void MonitorLock::lock() {
    unique_lock<mutex> guard(accessMutex_);
    resourceAvailable_.wait(guard, [this] { return !isOccupied_; });
    isOccupied_ = true;
}
void MonitorLock::unlock() {
    {
        lock_guard<mutex> guard(accessMutex_);
        isOccupied_ = false;
    }
    resourceAvailable_.notify_one();
}
