#pragma once
#include <mutex>

struct Semaphore {
	int size;
	volatile int count;
	std::mutex updateMutex;

	Semaphore(int n) : size(n), count(0) {}

	void aquire() {
		while (1) {
			updateMutex.lock();
			if (count >= size) {
				updateMutex.unlock();
				continue;
			}
			++count;
			updateMutex.unlock();
			break;
		}
	}

	void release() {
		updateMutex.lock();
		if (count > 0) {
			--count;
		}
		updateMutex.unlock();
	}

};