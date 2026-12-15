package main

import (
	"fmt"
	"math/rand"
	"runtime"
	"sync"
	"sync/atomic"
	"time"
)

type LockBenchmarkResult struct {
	Name       string
	Operations int
	Elapsed    time.Duration
	Valid      bool
}
type CoordinationBenchmarkResult struct {
	Name      string
	Completed int
	Elapsed   time.Duration
}

func benchmarkLock(name string, lock Locker, goroutineCount, symbolsPerGoroutine int) LockBenchmarkResult {
	expectedSymbols := goroutineCount * symbolsPerGoroutine
	generatedText := make([]byte, 0, expectedSymbols)
	startSignal := make(chan struct{})
	var workersDone sync.WaitGroup
	workersDone.Add(goroutineCount)
	for workerIndex := 0; workerIndex < goroutineCount; workerIndex++ {
		go func(id int) {
			defer workersDone.Done()
			random := rand.New(rand.NewSource(time.Now().UnixNano() + int64(id+1)*7919))
			<-startSignal
			for i := 0; i < symbolsPerGoroutine; i++ {
				symbol := byte(random.Intn(94) + 33)
				lock.Lock()
				generatedText = append(generatedText, symbol)
				lock.Unlock()
			}
		}(workerIndex)
	}
	startTime := time.Now()
	close(startSignal)
	workersDone.Wait()
	elapsedTime := time.Since(startTime)
	isValid := len(generatedText) == expectedSymbols
	for _, symbol := range generatedText {
		if symbol < 33 || symbol > 126 {
			isValid = false
			break
		}
	}
	return LockBenchmarkResult{Name: name, Operations: len(generatedText), Elapsed: elapsedTime, Valid: isValid}
}
func benchmarkBarrier(goroutineCount, phaseCount int) CoordinationBenchmarkResult {
	barrier := NewBarrier(goroutineCount + 1)
	var workersDone sync.WaitGroup
	workersDone.Add(goroutineCount)
	for i := 0; i < goroutineCount; i++ {
		go func() {
			defer workersDone.Done()
			for round := 0; round < phaseCount; round++ {
				barrier.Wait()
			}
		}()
	}
	startTime := time.Now()
	for round := 0; round < phaseCount; round++ {
		barrier.Wait()
	}
	workersDone.Wait()
	return CoordinationBenchmarkResult{Name: "Barrier", Completed: goroutineCount * phaseCount, Elapsed: time.Since(startTime)}
}
func benchmarkSpinWait(goroutineCount int) CoordinationBenchmarkResult {
	var releaseSignal atomic.Bool
	var readyCount, finishedCount atomic.Int32
	var workersDone sync.WaitGroup
	workersDone.Add(goroutineCount)
	for i := 0; i < goroutineCount; i++ {
		go func() {
			defer workersDone.Done()
			readyCount.Add(1)
			for !releaseSignal.Load() {
				runtime.Gosched()
			}
			finishedCount.Add(1)
		}()
	}
	for int(readyCount.Load()) != goroutineCount {
		runtime.Gosched()
	}
	startTime := time.Now()
	releaseSignal.Store(true)
	for int(finishedCount.Load()) != goroutineCount {
		runtime.Gosched()
	}
	workersDone.Wait()
	return CoordinationBenchmarkResult{Name: "SpinWait", Completed: goroutineCount, Elapsed: time.Since(startTime)}
}
func printLockResult(measurement LockBenchmarkResult) {
	status := "ОШИБКА"
	if measurement.Valid {
		status = "OK"
	}
	fmt.Printf("%s: %d операций, %.3f мс, %s\n", measurement.Name, measurement.Operations, float64(measurement.Elapsed)/float64(time.Millisecond), status)
}
func printCoordinationResult(measurement CoordinationBenchmarkResult) {
	label := "горутин"
	if measurement.Name == "Barrier" {
		label = "прохождений"
	}
	fmt.Printf("%s: %s: %d, %.3f мс\n", measurement.Name, label, measurement.Completed, float64(measurement.Elapsed)/float64(time.Millisecond))
}
