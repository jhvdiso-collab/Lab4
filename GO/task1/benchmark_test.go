package main

import "testing"

func TestAllLocksProtectGeneratedText(t *testing.T) {
	tests := []struct {
		name string
		lock Locker
	}{
		{"mutex", &MutexLocker{}}, {"semaphore", NewSemaphoreLocker()},
		{"spinlock", &SpinLocker{}}, {"monitor", NewMonitorLocker()},
	}
	for _, test := range tests {
		t.Run(test.name, func(t *testing.T) {
			result := benchmarkLock(test.name, test.lock, 4, 500)
			if !result.Valid || result.Operations != 2000 {
				t.Fatalf("invalid benchmark result: %+v", result)
			}
		})
	}
}
func TestReusableBarrier(t *testing.T) {
	result := benchmarkBarrier(4, 10)
	if result.Completed != 40 {
		t.Fatalf("completed=%d, want 40", result.Completed)
	}
}
