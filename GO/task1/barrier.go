package main

import "sync"

// Barrier — многоразовый барьер для синхронизации участников текущей фазы.
type Barrier struct {
	stateMutex       sync.Mutex
	phaseChanged     *sync.Cond
	participantCount int
	waitingCount     int
	phaseNumber      uint64
}

func NewBarrier(participantCount int) *Barrier {
	if participantCount < 1 {
		panic("число участников барьера должно быть положительным")
	}
	barrier := &Barrier{participantCount: participantCount}
	barrier.phaseChanged = sync.NewCond(&barrier.stateMutex)
	return barrier
}
func (barrier *Barrier) Wait() {
	barrier.stateMutex.Lock()
	defer barrier.stateMutex.Unlock()
	currentPhase := barrier.phaseNumber
	barrier.waitingCount++
	if barrier.waitingCount == barrier.participantCount {
		barrier.waitingCount = 0
		barrier.phaseNumber++
		barrier.phaseChanged.Broadcast()
		return
	}
	for currentPhase == barrier.phaseNumber {
		barrier.phaseChanged.Wait()
	}
}
