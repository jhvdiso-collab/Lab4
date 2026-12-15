#pragma once
#include <atomic>
#include <condition_variable>
#include <mutex>
#include <semaphore>

class ILock {
public:
    virtual ~ILock() = default;
    virtual void lock() = 0;
    virtual void unlock() = 0;
};
class MutexLock final : public ILock {
    std::mutex accessMutex_;
public:
    void lock() override;
    void unlock() override;
};
class SemaphoreLock final : public ILock {
    std::counting_semaphore<1> permit_{1};
public:
    void lock() override;
    void unlock() override;
};
class SpinLock final : public ILock {
    std::atomic_flag lockedFlag_ = ATOMIC_FLAG_INIT;
public:
    void lock() override;
    void unlock() override;
};
class MonitorLock final : public ILock {
    std::mutex accessMutex_;
    std::condition_variable resourceAvailable_;
    bool isOccupied_ = false;
public:
    void lock() override;
    void unlock() override;
};
