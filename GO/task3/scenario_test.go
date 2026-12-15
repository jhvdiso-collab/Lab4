package main

import (
	"testing"
	"time"
)

func checkRWScenario(t *testing.T, lock RWLock) {
	t.Helper()
	config := ScenarioConfig{Readers: 6, Writers: 3, Iterations: 80}
	result := runScenario(lock, config)
	if !result.Valid {
		t.Fatalf("scenario failed: %+v", result)
	}
	if result.ReadOperations != 480 || result.WriteOperations != 240 || result.FinalValue != 240 {
		t.Fatalf("unexpected operation counts: %+v", result)
	}
}
func TestReaderPriority(t *testing.T) { checkRWScenario(t, &ReaderPriorityLock{}) }
func TestWriterPriority(t *testing.T) { checkRWScenario(t, NewWriterPriorityLock()) }
func TestWriterPriorityWithDelay(t *testing.T) {
	config := ScenarioConfig{Readers: 4, Writers: 2, Iterations: 30, Delay: 20 * time.Microsecond}
	result := runScenario(NewWriterPriorityLock(), config)
	if !result.Valid {
		t.Fatalf("scenario failed: %+v", result)
	}
}
