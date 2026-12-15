#include "rw_lock.h"
using namespace std;

void ReaderPriorityLock::lockRead() {
    lock_guard<mutex> guard(readerCountMutex_);
    // Первый читатель занимает ресурс, последний освобождает его.
    ++readerCount_;
    if (readerCount_ == 1) resourcePermit_.acquire();
}
void ReaderPriorityLock::unlockRead() {
    lock_guard<mutex> guard(readerCountMutex_);
    --readerCount_;
    if (readerCount_ == 0) resourcePermit_.release();
}
void ReaderPriorityLock::lockWrite() { resourcePermit_.acquire(); }
void ReaderPriorityLock::unlockWrite() { resourcePermit_.release(); }
void WriterPriorityLock::lockRead() {
    unique_lock<mutex> guard(accessStateMutex_);
    accessChanged_.wait(guard, [this] { return !writerActive_ && queuedWriterCount_ == 0; });
    ++readerCount_;
}
void WriterPriorityLock::unlockRead() {
    lock_guard<mutex> guard(accessStateMutex_);
    --readerCount_;
    if (readerCount_ == 0) accessChanged_.notify_all();
}
void WriterPriorityLock::lockWrite() {
    unique_lock<mutex> guard(accessStateMutex_);
    ++queuedWriterCount_;
    accessChanged_.wait(guard, [this] { return !writerActive_ && readerCount_ == 0; });
    --queuedWriterCount_;
    writerActive_ = true;
}
void WriterPriorityLock::unlockWrite() {
    lock_guard<mutex> guard(accessStateMutex_);
    writerActive_ = false;
    accessChanged_.notify_all();
}
