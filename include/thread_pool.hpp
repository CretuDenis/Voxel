#include <cstdarg>
#include <queue>
#include <thread>

template <typename ReturnType = void, typename T = void, typename... Args>
class task {
private:
  ReturnType (*func)(T t, Args... args);

public:
  task() {}
};

class thread_pool {
private:
  int m_num_threads;

public:
  thread_pool() { m_num_threads = std::thread::hardware_concurrency(); }
  thread_pool(const int &num_threads) { m_num_threads = num_threads; }
};
