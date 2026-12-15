package main

import (
	"flag"
	"fmt"
	"os"
	"time"
)

func sameIndexes(first, second []int) bool {
	if len(first) != len(second) {
		return false
	}
	for i := range first {
		if first[i] != second[i] {
			return false
		}
	}
	return true
}
func main() {
	csvPath := flag.String("file", "stores.csv", "путь к CSV-файлу")
	goroutineCount := flag.Int("threads", 4, "количество горутин")
	flag.Parse()
	if *goroutineCount < 1 || *goroutineCount > 256 {
		fmt.Fprintln(os.Stderr, "Количество горутин должно быть от 1 до 256.")
		os.Exit(1)
	}
	storeList, loadErr := LoadStores(*csvPath)
	if loadErr != nil {
		fmt.Fprintln(os.Stderr, "Ошибка загрузки CSV:", loadErr)
		os.Exit(1)
	}
	sequentialStartTime := time.Now()
	sequentialMatches := FindMatchingStoresSequential(storeList)
	sequentialTime := time.Since(sequentialStartTime)
	parallelStartTime := time.Now()
	parallelMatches := FindMatchingStoresParallel(storeList, *goroutineCount)
	parallelTime := time.Since(parallelStartTime)
	fmt.Println("Задание 2")
	fmt.Printf("Файл: %s, магазинов: %d\n", *csvPath, len(storeList))
	fmt.Printf("\nПоследовательно: %d\n", len(sequentialMatches))
	PrintStores(storeList, sequentialMatches)
	fmt.Printf("Время: %.6f мс\n", float64(sequentialTime)/float64(time.Millisecond))
	fmt.Printf("\nПараллельно: горутин: %d, найдено: %d\n", *goroutineCount, len(parallelMatches))
	PrintStores(storeList, parallelMatches)
	fmt.Printf("Время: %.6f мс\n", float64(parallelTime)/float64(time.Millisecond))
	if !sameIndexes(sequentialMatches, parallelMatches) {
		fmt.Fprintln(os.Stderr, "Ошибка: последовательный и параллельный результаты различаются.")
		os.Exit(2)
	}
	fmt.Println("\nРезультаты совпадают.")
}
