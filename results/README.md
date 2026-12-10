# 측정 결과

테스트·벤치마크·프로파일 결과를 실행할 때마다 여기에 md 파일 하나로 남긴다. 메인 README의 표는 이 파일들을 요약한 것이다.

## 규칙

- 파일 이름: `YYYY-MM-DD_HHMMSS_<이름>.md` (실행 시각 순으로 정렬된다).
- 내용: 날짜, 코드 상태(커밋, 커밋 안 된 변경 여부), 환경(CPU, 커널, clocksource), 명령, **해석**, **원본 출력**.
- 원본 출력은 손대지 않는다. 숫자를 고치거나 요약하려면 해석 절에 쓴다.
- 자동 저장: `tools/save_result.sh <이름> <명령...>`이 명령을 실행하고 위 형식으로 저장한다. 해석 절은 "(작성 전)"으로 남으니 결과를 보고 채운 뒤 커밋한다.
  - `make test`, `make tsan`, `make results`(대표 측정 세트), `sudo tools/run_bt.sh`, `sudo tools/run_bt_cas.sh`(bpftrace)는 모두 이 스크립트로 저장된다.
  - 그 밖의 측정도 `tools/save_result.sh`로 감싸서 돌린다. 예: `tools/save_result.sh bench_busy taskset -c 0-9 ./bench 8 50000 1000 11`
- 대용량 원본(`perf.data` 등)은 커밋하지 않는다. 필요한 요약(`perf report` 출력)만 넣는다.

## 목록

| 파일 | 내용 |
|---|---|
| [2026-11-02_141500_tid_cost](2026-11-02_141500_tid_cost.md) | TID를 인자로 넘겨도 1ns 정도라 API 유지 |
| [2026-11-02_142500_perf_lf_drv](2026-11-02_142500_perf_lf_drv.md) | perf: LFLOG 포화 시 로깅 스레드 69%가 `snprintf`/`vsnprintf` |
| [2026-11-02_143300_bpf_offcpu](2026-11-02_143300_bpf_offcpu.md) | bpftrace 1·2차: 로깅 스레드는 잠들지 않고, 호출자는 `sched_yield` 대기 |
| [2026-11-02_145000_tsc_busy_poll](2026-11-02_145000_tsc_busy_poll.md) | TSC는 p50 개선, `busy_poll`은 1스레드 꼬리·포화 처리량 개선 |
| [2026-11-02_154000_prefix_direct](2026-11-02_154000_prefix_direct.md) | 접두어 직접 변환: LFLOG 포화 처리량 1.8 → 3.3M줄/s |
| [2026-11-02_154600_contention](2026-11-02_154600_contention.md) | 접두어 변경 후 `LFLOG_TEXT` CAS 실패 0.9 → 2.5회/호출, async 경쟁은 그대로 |
| [2026-11-02_155915_fmt_test](2026-11-02_155915_fmt_test.md) | `make test`: fmt_test 90/90 |
| [2026-11-02_155915_bench_test](2026-11-02_155915_bench_test.md) | `make test`: bench 4×5만 검증 OK |
| [2026-11-02_160105_fmt_bench](2026-11-02_160105_fmt_bench.md) | 접두어 변경 후 fmt_bench: render_record 171ns, 메시지 캐시까지 하면 77ns |
| [2026-11-02_160642_bpf_cas](2026-11-02_160642_bpf_cas.md) | bpftrace uprobe: LFLOG_TEXT CAS 실패 1.0 → 1.2회/호출(추적으로 폭 축소), 큐는 안 참, lf_drv 처리량은 약 12M줄/s에서 같음 |
| [2026-11-03_091720_cmp_bench](2026-11-03_091720_cmp_bench.md) | spdlog 공개 벤치마크 조건: `LFLOG` hot path p50 99ns(numbers)·44ns(string), 처리량 3.0M줄/s |
| [2026-11-03_093657_cmp_bench_ref](2026-11-03_093657_cmp_bench_ref.md) | 같은 머신에서 spdlog 원본과 나란히: `LFLOG` p50 은 spdlog 의 1/10(28ns); 처리량 `LFLOG` 2.98, spdlog 2.78 M줄/s |
| [2026-11-18_101741_cmp_opt](2026-11-18_101741_cmp_opt.md) | TODO 4: `-O3` 효과 없음(처리량 2.98 vs 2.97), 큐를 128MB·4GB로 키우면 처리량이 2.6·2.3으로 떨어짐; `LFLOG` 숫자 1T p50 이 이번엔 85~89ns(11-03 의 28ns 와 다름) |
| [2026-11-18_155017_fmt_bench_g](2026-11-18_155017_fmt_bench_g.md) | `%g` 하나에 `snprintf` 148~165ns(같은 정수 `%zu`의 5배). cmp 처리량 메시지 한 줄 327ns 중 156ns 가 `%g`, 포맷팅만 본 상한 3.06 M줄/s ≈ 실제 처리량 |
| [2026-11-18_155400_cmp_thr_perf](2026-11-18_155400_cmp_thr_perf.md) | perf: cmp 처리량에서 로깅 스레드 43.6% 가 `%g`(`__printf_fp`), `snprintf`류 합계 67.8%; 생산자는 96.5% `sched_yield` 대기 |
| [2026-11-18_170119_cmp_g_ab](2026-11-18_170119_cmp_g_ab.md) | `%g` 직접 변환 전후 A/B(같은 세션): `LFLOG` 처리량 2.98 → 5.27 M줄/s; hot path 두 상태(30/100ns)가 세션 중에 바뀌고 전후 빌드가 같이 따라감 |
| [2026-11-18_172345_fmt_test_g](2026-11-18_172345_fmt_test_g.md) | `log_format_g` 3,452만 개가 `snprintf("%g")`와 같음, 로거 경유 102/102 |
| [2026-11-18_172352_fmt_bench_g_direct](2026-11-18_172352_fmt_bench_g_direct.md) | `%g` 하나 165 → 15ns, cmp 처리량 메시지 한 줄 327 → 174ns |
| [2026-11-19_095237_variance_check](2026-11-19_095237_variance_check.md) | 같은 빌드 반복 5라운드: 처리량 편차 4% 안쪽, `LFLOG` 문자열 1T p50 34~182ns. 실행 안에 빠른/느린 반복이 섞이고 비율이 실행마다 다름 |
| [2026-11-19_102004_bpf_cmp_string_1](2026-11-19_102004_bpf_cmp_string_1.md) 외 2개 | bpftrace(`run_bt_cmp.sh`): `cmp_bench` 문자열 지연에서 로깅 스레드 futex 0, 호출자 off-CPU 0.5ms → 쉬는 경로·스케줄링은 원인 아님. 느린 실행에서 소비자 `write`(큐 비움) 횟수 11% 많음 |
| [2026-11-19_104852_c2c_string_1](2026-11-19_104852_c2c_string_1.md) 외 2개 | perf c2c(`run_c2c.sh`): Zen3 IBS 에서 데이터 출처 68% 해석 불가, Peer load 0, 공유 캐시 라인 0 → 이 머신에서는 c2c 로 경합을 못 봄(경합 없음이 아님) |
| [2026-11-19_105736_pmu_string_1](2026-11-19_105736_pmu_string_1.md) 외 2개 | PMU(`run_pmu.sh`): 1T 동안 CPU 1·5 가 4.33GHz 고정 → 클럭은 원인 아님. 1줄당 다른 코어 쪽 fill 호출자 1.1~1.5·로깅 1.4~1.7번. 세 실행 모두 느린 상태(p50 95~127ns)라 편차와의 관계는 아직 모름 |
| [2026-12-10_230429_harness_smoke](2026-12-10_230429_harness_smoke.md) | 새로 만든 `tools/ref/hot_path_bench.h` 동작 확인(반복 200번, 비교용 아님): spdlog async 1T p50 192·173ns 로 이전 값과 같은 크기, 표 형식이 `cmp_ab.sh` 와 맞음 |

이 날 이전의 결과(지연 백분위 표 등)는 원본 출력이 남아 있지 않고 메인 README의 표로만 남아 있다.
