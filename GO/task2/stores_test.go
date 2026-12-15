package main

import (
	"reflect"
	"testing"
)

func TestMainDataset(t *testing.T) {
	stores, err := LoadStores("stores.csv")
	if err != nil {
		t.Fatal(err)
	}
	if len(stores) != 9 {
		t.Fatalf("loaded %d stores, want 9", len(stores))
	}
	sequential := FindMatchingStoresSequential(stores)
	parallel := FindMatchingStoresParallel(stores, 4)
	if !reflect.DeepEqual(sequential, parallel) {
		t.Fatalf("results differ: %v vs %v", sequential, parallel)
	}
	if len(sequential) != 7 {
		t.Fatalf("found %d stores, want 7", len(sequential))
	}
}
func TestSameTownDatasetHasNoCrossLocalityMatches(t *testing.T) {
	stores, err := LoadStores("stores_same_town.csv")
	if err != nil {
		t.Fatal(err)
	}
	result := FindMatchingStoresParallel(stores, 3)
	if len(result) != 0 {
		t.Fatalf("found %d stores, want 0", len(result))
	}
}
