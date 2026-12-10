// 다른 로깅 라이브러리를 examples/cmp_bench.c 의 latency 와 똑같은 방법으로 재는 C++ 하네스.
// cmp_bench.c 의 lat_worker / run_latency 를 옮긴 것이다. 한쪽을 바꾸면 다른 쪽도 같이 바꾼다.
//   - 스레드 1개, 4개. 반복마다 모든 스레드를 합쳐 20줄 (4스레드면 스레드당 5줄).
//   - 반복 사이에 2000~2200µs 바쁜 대기. 대기 순서는 스레드마다 고정 시드(splitmix64).
//   - 한 반복의 줄들을 lfence+rdtsc 로 감싸 재고 줄 수로 나눈 값이 표본 하나.
//   - 백분위 50/75/90/95/99/99.9/최악 (nearest rank). 출력 표 형식도 cmp_bench 와 같다(cmp_ab.sh 가 읽음).
//   - 메인 스레드 CPU 0, 작업 스레드 i(1부터) → CPU i % ncpu. 로깅 스레드는 각 라이브러리 쪽에서 CPU 5 에 둔다.
#pragma once

#include <pthread.h>
#include <sched.h>
#include <time.h>
#include <unistd.h>
#include <x86intrin.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <string>
#include <thread>
#include <vector>

#define ITERATIONS 10000
#define MESSAGES_PER_ITERATION 20
static constexpr int THREAD_LIST_COUNT[] = {1, 4};

namespace hpb
{
constexpr int64_t MIN_WAIT_NS = 2000000;
constexpr int64_t MAX_WAIT_NS = 2200000;

inline void pin_self(int cpu)
{
  long n = sysconf(_SC_NPROCESSORS_ONLN);
  cpu_set_t set;
  CPU_ZERO(&set);
  CPU_SET(cpu % (n > 0 ? n : 1), &set);
  pthread_setaffinity_np(pthread_self(), sizeof set, &set);
}

inline int64_t mono_ns()
{
  timespec ts;
  clock_gettime(CLOCK_MONOTONIC, &ts);
  return int64_t(ts.tv_sec) * 1000000000LL + ts.tv_nsec;
}

inline uint64_t ser_rdtsc()
{
  _mm_lfence();
  uint64_t t = __rdtsc();
  _mm_lfence();
  return t;
}

inline double calibrate_ns_per_tick()
{
  int64_t n0 = mono_ns();
  uint64_t t0 = __rdtsc();
  timespec ts{0, 200 * 1000 * 1000};
  nanosleep(&ts, nullptr);
  int64_t n1 = mono_ns();
  uint64_t t1 = __rdtsc();
  return double(n1 - n0) / double(t1 - t0);
}

inline uint64_t next_rand(uint64_t& s)
{
  uint64_t z = (s += 0x9e3779b97f4a7c15ULL);
  z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
  z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
  return z ^ (z >> 31);
}

inline void busy_wait(uint64_t& rng)
{
  int64_t d = MIN_WAIT_NS + int64_t(next_rand(rng) % uint64_t(MAX_WAIT_NS - MIN_WAIT_NS + 1));
  int64_t end = mono_ns() + d;
  while (mono_ns() < end)
  {
  }
}
} // namespace hpb

// on_start / on_exit: 스레드마다 시작·끝에 한 번 (cmp_bench 처럼 "preallocate" 한 줄 + flush, 끝에 flush)
// log_fn(iteration, i, double)
template <typename OnStart, typename LogFn, typename OnExit>
void run_benchmark(char const* name, int thread_count, size_t iterations, size_t messages_per_iteration,
                   OnStart on_start, LogFn log_fn, OnExit on_exit)
{
  hpb::pin_self(0);
  static double const ns_per_tick = hpb::calibrate_ns_per_tick();
  std::printf("running for %d thread(s)\n", thread_count);

  std::atomic<int> started{0};
  std::vector<std::vector<uint64_t>> lat(thread_count, std::vector<uint64_t>(iterations));
  std::vector<std::thread> th;
  for (int t = 0; t < thread_count; ++t)
  {
    size_t const msgs = messages_per_iteration / thread_count + (size_t(t) < messages_per_iteration % thread_count);
    th.emplace_back(
      [&, t, msgs]()
      {
        int const thread_num = t + 1;
        hpb::pin_self(thread_num);
        on_start();
        started.fetch_add(1);
        while (started.load() != thread_count)
        {
        }
        uint64_t rng = 0x51ee50a7u + uint64_t(thread_num);
        for (size_t it = 0; it < iterations; ++it)
        {
          double const d = double(it) + 0.1 * double(it);
          uint64_t const t0 = hpb::ser_rdtsc();
          for (size_t i = 0; i < msgs; ++i)
            log_fn(it, i, d);
          uint64_t const t1 = hpb::ser_rdtsc();
          lat[t][it] = uint64_t(double(t1 - t0) / double(msgs) * ns_per_tick);
          hpb::busy_wait(rng);
        }
        on_exit();
      });
  }
  for (auto& x : th)
    x.join();

  std::vector<uint64_t> all;
  all.reserve(iterations * thread_count);
  for (auto& v : lat)
    all.insert(all.end(), v.begin(), v.end());
  std::sort(all.begin(), all.end());
  size_t const n = all.size();
  auto pct = [&](double p)
  {
    size_t k = size_t(std::ceil(double(n) * p));
    return (unsigned long)all[k == 0 ? 0 : k - 1];
  };
  std::printf("Thread Count %d - Total messages %zu - %s\n", thread_count, iterations * messages_per_iteration, name);
  std::printf(" |  50th | 75th | 90th | 95th | 99th | 99.9th | Worst |\n");
  std::printf(" |  %lu  |  %lu  |  %lu  |  %lu  |  %lu  |  %lu  |  %lu  |\n\n", pct(0.5), pct(0.75), pct(0.9),
              pct(0.95), pct(0.99), pct(0.999), (unsigned long)all[n - 1]);
}
