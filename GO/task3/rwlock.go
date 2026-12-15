package main

import "sync"

type RWLock interface {
	RLock()
	RUnlock()
	Lock()
	Unlock()
}

// ReaderPriorityLock позволяет новым читателям присоединяться к активным читателям.
type ReaderPriorityLock struct {
	resourceMutex    sync.Mutex
	readerCountMutex sync.Mutex
	readerCount      int
}

func (rw *ReaderPriorityLock) RLock() {
	rw.readerCountMutex.Lock()
	defer rw.readerCountMutex.Unlock()
	rw.readerCount++
	if rw.readerCount == 1 {
		rw.resourceMutex.Lock()
	}
}
func (rw *ReaderPriorityLock) RUnlock() {
	rw.readerCountMutex.Lock()
	defer rw.readerCountMutex.Unlock()
	rw.readerCount--
	if rw.readerCount == 0 {
		rw.resourceMutex.Unlock()
	}
}
func (rw *ReaderPriorityLock) Lock()   { rw.resourceMutex.Lock() }
func (rw *ReaderPriorityLock) Unlock() { rw.resourceMutex.Unlock() }

// WriterPriorityLock блокирует новых читателей, если писатель уже ожидает.
type WriterPriorityLock struct {
	accessStateMutex  sync.Mutex
	accessChanged     *sync.Cond
	readerCount       int
	queuedWriterCount int
	writerActive      bool
}

func NewWriterPriorityLock() *WriterPriorityLock {
	rw := &WriterPriorityLock{}
	rw.accessChanged = sync.NewCond(&rw.accessStateMutex)
	return rw
}
func (rw *WriterPriorityLock) RLock() {
	rw.accessStateMutex.Lock()
	defer rw.accessStateMutex.Unlock()
	for rw.writerActive || rw.queuedWriterCount > 0 {
		rw.accessChanged.Wait()
	}
	rw.readerCount++
}
func (rw *WriterPriorityLock) RUnlock() {
	rw.accessStateMutex.Lock()
	defer rw.accessStateMutex.Unlock()
	rw.readerCount--
	if rw.readerCount == 0 {
		rw.accessChanged.Broadcast()
	}
}
func (rw *WriterPriorityLock) Lock() {
	rw.accessStateMutex.Lock()
	defer rw.accessStateMutex.Unlock()
	rw.queuedWriterCount++
	for rw.writerActive || rw.readerCount > 0 {
		rw.accessChanged.Wait()
	}
	rw.queuedWriterCount--
	rw.writerActive = true
}
func (rw *WriterPriorityLock) Unlock() {
	rw.accessStateMutex.Lock()
	defer rw.accessStateMutex.Unlock()
	rw.writerActive = false
	rw.accessChanged.Broadcast()
}
