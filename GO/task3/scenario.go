package main

import (
	"fmt"
	"sync"
	"sync/atomic"
	"time"
)

type ScenarioConfig struct {
	Readers    int
	Writers    int
	Iterations int
	Delay      time.Duration
}
type ScenarioResult struct {
	ReadOperations  int64
	WriteOperations int64
	FinalValue      int64
	ReadChecksum    int64
	Violations      int64
	Elapsed         time.Duration
	Valid           bool
}

func pauseIfNeeded(delay time.Duration) {
	if delay > 0 {
		time.Sleep(delay)
	}
}
func runScenario(lock RWLock, settings ScenarioConfig) ScenarioResult {
	var counterValue int64
	var readOperations, writeOperations, readChecksum int64
	var readingCount, writingActive, conflictCount int64
	startSignal := make(chan struct{})
	var workersDone sync.WaitGroup
	workersDone.Add(settings.Readers + settings.Writers)
	startTime := time.Now()
	for i := 0; i < settings.Readers; i++ {
		go func() {
			defer workersDone.Done()
			<-startSignal
			for j := 0; j < settings.Iterations; j++ {
				lock.RLock()
				atomic.AddInt64(&readingCount, 1)
				if atomic.LoadInt64(&writingActive) != 0 {
					atomic.AddInt64(&conflictCount, 1)
				}
				observedValue := counterValue
				atomic.AddInt64(&readChecksum, observedValue)
				pauseIfNeeded(settings.Delay)
				atomic.AddInt64(&readingCount, -1)
				lock.RUnlock()
				atomic.AddInt64(&readOperations, 1)
			}
		}()
	}
	for i := 0; i < settings.Writers; i++ {
		go func() {
			defer workersDone.Done()
			<-startSignal
			for j := 0; j < settings.Iterations; j++ {
				lock.Lock()
				if atomic.SwapInt64(&writingActive, 1) != 0 || atomic.LoadInt64(&readingCount) != 0 {
					atomic.AddInt64(&conflictCount, 1)
				}
				counterValue++
				pauseIfNeeded(settings.Delay)
				atomic.StoreInt64(&writingActive, 0)
				lock.Unlock()
				atomic.AddInt64(&writeOperations, 1)
			}
		}()
	}
	close(startSignal)
	workersDone.Wait()
	statistics := ScenarioResult{
		ReadOperations:  atomic.LoadInt64(&readOperations),
		WriteOperations: atomic.LoadInt64(&writeOperations),
		FinalValue:      counterValue,
		ReadChecksum:    atomic.LoadInt64(&readChecksum),
		Violations:      atomic.LoadInt64(&conflictCount),
		Elapsed:         time.Since(startTime),
	}
	expectedReadCount := int64(settings.Readers) * int64(settings.Iterations)
	expectedWriteCount := int64(settings.Writers) * int64(settings.Iterations)
	statistics.Valid = statistics.ReadOperations == expectedReadCount && statistics.WriteOperations == expectedWriteCount && statistics.FinalValue == expectedWriteCount && statistics.Violations == 0
	return statistics
}
func printScenarioResult(statistics ScenarioResult) {
	fmt.Printf("Чтений: %d\n", statistics.ReadOperations)
	fmt.Printf("Записей: %d\n", statistics.WriteOperations)
	fmt.Printf("Счётчик: %d\n", statistics.FinalValue)
	fmt.Printf("Сумма чтений: %d\n", statistics.ReadChecksum)
	fmt.Printf("Конфликтов: %d\n", statistics.Violations)
	fmt.Printf("Время: %.3f мс\n", float64(statistics.Elapsed)/float64(time.Millisecond))
	if statistics.Valid {
		fmt.Println("Проверка: OK")
	} else {
		fmt.Println("Проверка: ОШИБКА")
	}
}
