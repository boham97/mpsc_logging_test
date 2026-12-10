#!/bin/bash
# 비교할 로깅 라이브러리를 받아 build/ref/ 에 빌드한다 (cmp_bench 와 같은 머신에서 나란히 돌리려고).
# 공유 MPSC 큐를 쓰는 라이브러리만 비교한다. Quill 은 스레드별 SPSC 큐라 비교하지 않는다.
#   build/ref/spdlog_hot      tools/ref/hot_path_bench.h(cmp_bench latency 와 같은 하네스) + spdlog 비동기 로거
#   build/ref/spdlog_throughput  같은 조건의 spdlog 비동기 처리량
#   build/ref/spdlog_bench    spdlog bench/bench.cpp 원본 그대로
# 버전은 아래 태그로 고정한다. 헤더 전용이라 cmake 없이 g++ 로 바로 빌드한다.
set -e
cd "$(dirname "$0")/.."
SPDLOG_TAG=v1.17.0
CXX=${CXX:-g++}
CXXFLAGS=${CXXFLAGS:--O3 -DNDEBUG -std=c++17}
R=build/ref
mkdir -p $R
[ -d $R/spdlog ] || git clone -q -c advice.detachedHead=false --depth 1 -b $SPDLOG_TAG https://github.com/gabime/spdlog $R/spdlog
$CXX $CXXFLAGS -Itools/ref -I$R/spdlog/include -o $R/spdlog_hot tools/ref/spdlog_hot.cpp -pthread &
$CXX $CXXFLAGS -I$R/spdlog/include -o $R/spdlog_throughput tools/ref/spdlog_throughput.cpp -pthread &
$CXX $CXXFLAGS -I$R/spdlog/include -o $R/spdlog_bench $R/spdlog/bench/bench.cpp -pthread &
wait
echo "spdlog $SPDLOG_TAG ($(git -C $R/spdlog rev-parse --short HEAD)), $($CXX --version | head -1), $CXXFLAGS"
