package main

import (
	"encoding/csv"
	"fmt"
	"io"
	"os"
	"strings"
	"sync"
)

type Store struct {
	Locality string
	Street   string
	House    string
	ID       string
}

func LoadStores(csvPath string) ([]Store, error) {
	file, loadErr := os.Open(csvPath)
	if loadErr != nil {
		return nil, fmt.Errorf("не удалось открыть %q: %w", csvPath, loadErr)
	}
	defer file.Close()
	reader := csv.NewReader(file)
	reader.Comma = ';'
	reader.TrimLeadingSpace = true
	reader.FieldsPerRecord = 4
	header, loadErr := reader.Read()
	if loadErr != nil {
		return nil, fmt.Errorf("не удалось прочитать заголовок CSV: %w", loadErr)
	}
	if len(header) != 4 || strings.TrimSpace(strings.ToLower(header[0])) != "locality" {
		return nil, fmt.Errorf("ожидался заголовок locality;street;house;id")
	}
	var storeList []Store
	lineNumber := 1
	for {
		record, readErr := reader.Read()
		if readErr == io.EOF {
			break
		}
		if readErr != nil {
			return nil, fmt.Errorf("ошибка CSV около строки %d: %w", lineNumber+1, readErr)
		}
		lineNumber++
		for i := range record {
			record[i] = strings.TrimSpace(record[i])
		}
		for i, value := range record {
			if value == "" {
				return nil, fmt.Errorf("пустое поле %d в строке %d", i+1, lineNumber)
			}
		}
		storeList = append(storeList, Store{Locality: record[0], Street: record[1], House: record[2], ID: record[3]})
	}
	if len(storeList) == 0 {
		return nil, fmt.Errorf("CSV не содержит записей")
	}
	return storeList, nil
}
func storeHasMatch(storeList []Store, index int) bool {
	currentStore := storeList[index]
	for _, otherStore := range storeList {
		if currentStore.Street == otherStore.Street && currentStore.Locality != otherStore.Locality {
			return true
		}
	}
	return false
}
func FindMatchingStoresSequential(storeList []Store) []int {
	matchedIndexes := make([]int, 0)
	for i := range storeList {
		if storeHasMatch(storeList, i) {
			matchedIndexes = append(matchedIndexes, i)
		}
	}
	return matchedIndexes
}
func FindMatchingStoresParallel(storeList []Store, goroutineCount int) []int {
	if len(storeList) == 0 {
		return nil
	}
	if goroutineCount < 1 {
		goroutineCount = 1
	}
	if goroutineCount > len(storeList) {
		goroutineCount = len(storeList)
	}
	storeJobs := make(chan int)
	matchFlags := make([]bool, len(storeList))
	var workersDone sync.WaitGroup
	workersDone.Add(goroutineCount)
	for worker := 0; worker < goroutineCount; worker++ {
		go func() {
			defer workersDone.Done()
			for index := range storeJobs {
				matchFlags[index] = storeHasMatch(storeList, index)
			}
		}()
	}
	for i := range storeList {
		storeJobs <- i
	}
	close(storeJobs)
	workersDone.Wait()
	matchedIndexes := make([]int, 0)
	for i, matched := range matchFlags {
		if matched {
			matchedIndexes = append(matchedIndexes, i)
		}
	}
	return matchedIndexes
}
func PrintStores(storeList []Store, matchedIndexes []int) {
	if len(matchedIndexes) == 0 {
		fmt.Println("Нет совпадений.")
		return
	}
	for _, index := range matchedIndexes {
		store := storeList[index]
		fmt.Printf("%s %s, %s, %s\n", store.ID, store.Locality, store.Street, store.House)
	}
}
