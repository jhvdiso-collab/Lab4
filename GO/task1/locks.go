package main

import (
	"runtime"
	"sync"
	"sync/atomic"
)

type Locker interface {
	Lock()
	Unlock()
}
type MutexLocker struct{ accessMutex sync.Mutex }

func (locker *MutexLocker) Lock()   { locker.accessMutex.Lock() }
func (locker *MutexLocker) Unlock() { locker.accessMutex.Unlock() }

type SemaphoreLocker struct{ permits chan struct{} }

func NewSemaphoreLocker() *SemaphoreLocker {
	locker := &SemaphoreLocker{permits: make(chan struct{}, 1)}
	locker.permits <- struct{}{}
	return locker
}
func (locker *SemaphoreLocker) Lock()   { <-locker.permits }
func (locker *SemaphoreLocker) Unlock() { locker.permits <- struct{}{} }

type SpinLocker struct{ lockedFlag atomic.Bool }

func (locker *SpinLocker) Lock() {
	for !locker.lockedFlag.CompareAndSwap(false, true) {
		runtime.Gosched()
	}
}
func (locker *SpinLocker) Unlock() { locker.lockedFlag.Store(false) }

type MonitorLocker struct {
	accessMutex       sync.Mutex
	resourceAvailable *sync.Cond
	isOccupied        bool
}

func NewMonitorLocker() *MonitorLocker {
	locker := &MonitorLocker{}
	locker.resourceAvailable = sync.NewCond(&locker.accessMutex)
	return locker
}
func (locker *MonitorLocker) Lock() {
	locker.accessMutex.Lock()
	defer locker.accessMutex.Unlock()
	for locker.isOccupied {
		locker.resourceAvailable.Wait()
	}
	locker.isOccupied = true
}
func (locker *MonitorLocker) Unlock() {
	locker.accessMutex.Lock()
	defer locker.accessMutex.Unlock()
	locker.isOccupied = false
	locker.resourceAvailable.Signal()
}
