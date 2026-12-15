package main

import (
	"flag"
	"fmt"
	"os"
	"time"
)

func execute(title string, lock RWLock, settings ScenarioConfig) bool {
	fmt.Println("\n" + title + ":")
	statistics := runScenario(lock, settings)
	printScenarioResult(statistics)
	return statistics.Valid
}
func main() {
	readerCount := flag.Int("readers", 5, "количество читателей")
	writerCount := flag.Int("writers", 2, "количество писателей")
	operationCount := flag.Int("iterations", 100, "число операций каждого участника")
	delayMicroseconds := flag.Int("delay-us", 50, "задержка внутри критической секции в микросекундах")
	priorityMode := flag.String("mode", "both", "режим: both, readers или writers")
	flag.Parse()
	if *readerCount < 1 || *writerCount < 1 || *operationCount < 1 || *delayMicroseconds < 0 {
		fmt.Fprintln(os.Stderr, "Читатели, писатели и итерации должны быть положительными; задержка неотрицательна.")
		os.Exit(1)
	}
	if *priorityMode != "both" && *priorityMode != "readers" && *priorityMode != "writers" {
		fmt.Fprintln(os.Stderr, "Режим должен быть both, readers или writers.")
		os.Exit(1)
	}
	settings := ScenarioConfig{Readers: *readerCount, Writers: *writerCount, Iterations: *operationCount, Delay: time.Duration(*delayMicroseconds) * time.Microsecond}
	allPassed := true
	fmt.Println("Задание 3")
	fmt.Printf("Читателей: %d, писателей: %d, операций на участника: %d, задержка: %d мкс\n", *readerCount, *writerCount, *operationCount, *delayMicroseconds)
	if *priorityMode == "both" || *priorityMode == "readers" {
		if !execute("Приоритет читателей", &ReaderPriorityLock{}, settings) {
			allPassed = false
		}
	}
	if *priorityMode == "both" || *priorityMode == "writers" {
		if !execute("Приоритет писателей", NewWriterPriorityLock(), settings) {
			allPassed = false
		}
	}
	if !allPassed {
		os.Exit(2)
	}
}
