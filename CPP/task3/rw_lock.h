#pragma once
#include <condition_variable>
#include <mutex>
#include <semaphore>
class IRWLock {
public:
    virtual ~IRWLock() = default;
    virtual void lockRead() = 0;
    virtual void unlockRead() = 0;
    virtual void lockWrite() = 0;
    virtual void unlockWrite() = 0;
};
class ReaderPriorityLock final : public IRWLock {
    std::binary_semaphore resourcePermit_{1};
    std::mutex readerCountMutex_;
    int readerCount_ = 0;
public:
    void lockRead() override;
    void unlockRead() override;
    void lockWrite() override;
    void unlockWrite() override;
};
class WriterPriorityLock final : public IRWLock {
    std::mutex accessStateMutex_;
    std::condition_variable accessChanged_;
    int readerCount_ = 0;
    int queuedWriterCount_ = 0;
    bool writerActive_ = false;
public:
    void lockRead() override;
    void unlockRead() override;
    void lockWrite() override;
    void unlockWrite() override;
};
