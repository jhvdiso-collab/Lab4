package main

import (
	"flag"
	"fmt"
	"os"
)

func main() {
	goroutineCount := flag.Int("threads", 4, "количество горутин")
	symbolsPerGoroutine := flag.Int("iterations", 50000, "число символов на горутину")
	barrierPhaseCount := flag.Int("barrier-rounds", 1000, "число фаз барьера")
	flag.Parse()
	if *goroutineCount < 1 || *goroutineCount > 256 || *symbolsPerGoroutine < 1 || *barrierPhaseCount < 1 {
		fmt.Fprintln(os.Stderr, "Параметры должны быть положительными; threads не больше 256.")
		os.Exit(1)
	}
	fmt.Println("Задание 1")
	fmt.Printf("Горутин: %d, символов на горутину: %d\n\n", *goroutineCount, *symbolsPerGoroutine)
	measurements := []LockBenchmarkResult{
		benchmarkLock("Mutex", &MutexLocker{}, *goroutineCount, *symbolsPerGoroutine),
		benchmarkLock("Semaphore", NewSemaphoreLocker(), *goroutineCount, *symbolsPerGoroutine),
		benchmarkLock("SpinLock", &SpinLocker{}, *goroutineCount, *symbolsPerGoroutine),
		benchmarkLock("Monitor", NewMonitorLocker(), *goroutineCount, *symbolsPerGoroutine),
	}
	allPassed := true
	for _, measurement := range measurements {
		printLockResult(measurement)
		allPassed = allPassed && measurement.Valid
	}
	fmt.Println("\nКоординация:")
	printCoordinationResult(benchmarkBarrier(*goroutineCount, *barrierPhaseCount))
	printCoordinationResult(benchmarkSpinWait(*goroutineCount))
	if !allPassed {
		fmt.Println("Проверка: ОШИБКА")
		os.Exit(2)
	}
	fmt.Println("Проверка: OK")
}
