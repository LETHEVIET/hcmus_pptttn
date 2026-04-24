// =============================================================
// Experiment 3 — Performance benchmark: 1M sqrt(N) operations
// Slide: "So sánh hiệu năng" (bar chart)
//
// What it does:
//   Times N_OPS = 1,000,000 calls to sqrt(x) for three backends across
//   five precision levels (53/100/200/500/1000 bits):
//     - GNU MPFR raw C API          (baseline)
//     - Boost + mpfr_float          (C++ wrapper over MPFR)
//     - Boost + cpp_dec_float       (pure C++ decimal, no MPFR)
//
// Rigour notes:
//   - Warmup run discarded before timing (cache / page-fault effects).
//   - N_TRIALS timed runs per backend/precision; median reported.
//   - Input varies each iteration (x = 2 + i*1e-9) to defeat constant-folding
//     and value-caching by the backend.
//   - Accumulator escapes via volatile sink so -O2 cannot discard the loop.
//
// Outputs:
//   1. Table to stdout (human-readable).
//   2. results/benchmark.csv  (machine-readable, consumed by plot.py).
//
// Build:
//   g++ -O2 -std=c++17 exp3_benchmark.cpp -lmpfr -lgmp -o exp3_benchmark
// Run:
//   ./exp3_benchmark
// =============================================================
#include <boost/multiprecision/mpfr.hpp>
#include <boost/multiprecision/cpp_dec_float.hpp>
#include <iostream>
#include <iomanip>
#include <fstream>
#include <filesystem>
#include <chrono>
#include <algorithm>
#include <vector>
#include <mpfr.h>

using namespace boost::multiprecision;
using Clock = std::chrono::high_resolution_clock;

static double ms_since(Clock::time_point t0) {
    return std::chrono::duration<double, std::milli>(Clock::now() - t0).count();
}

constexpr int N_OPS    = 1'000'000;
constexpr int N_TRIALS = 5;
constexpr int WARMUP_OPS = 10'000;

// Prevent the optimizer from eliding computations.
static volatile double sink_d = 0.0;

// --- Raw MPFR ---
static double bench_mpfr_raw(int bits) {
    mpfr_t x, input;
    mpfr_init2(x, bits);
    mpfr_init2(input, bits);

    // warmup
    for (int i = 0; i < WARMUP_OPS; i++) {
        mpfr_set_d(input, 2.0 + i * 1e-9, MPFR_RNDN);
        mpfr_sqrt(x, input, MPFR_RNDN);
    }

    auto t0 = Clock::now();
    for (int i = 0; i < N_OPS; i++) {
        mpfr_set_d(input, 2.0 + i * 1e-9, MPFR_RNDN);
        mpfr_sqrt(x, input, MPFR_RNDN);
    }
    double elapsed = ms_since(t0);

    sink_d = mpfr_get_d(x, MPFR_RNDN);
    mpfr_clear(x);
    mpfr_clear(input);
    return elapsed;
}

// --- Boost mpfr_float ---
static double bench_boost_mpfr(int bits) {
    // mpfr_float::default_precision() expects DECIMAL DIGITS, not binary bits.
    int digits10 = static_cast<int>(bits * 0.30103) + 1;
    mpfr_float::default_precision(digits10);
    mpfr_float x, input;

    for (int i = 0; i < WARMUP_OPS; i++) {
        input = 2.0 + i * 1e-9;
        x = sqrt(input);
    }

    auto t0 = Clock::now();
    for (int i = 0; i < N_OPS; i++) {
        input = 2.0 + i * 1e-9;
        x = sqrt(input);
    }
    double elapsed = ms_since(t0);

    sink_d = x.convert_to<double>();
    return elapsed;
}

// --- Boost cpp_dec_float (compile-time precision) ---
template <unsigned D>
static double bench_cpp_dec() {
    using T = number<cpp_dec_float<D>>;
    T x, input;

    for (int i = 0; i < WARMUP_OPS; i++) {
        input = 2.0 + i * 1e-9;
        x = sqrt(input);
    }

    auto t0 = Clock::now();
    for (int i = 0; i < N_OPS; i++) {
        input = 2.0 + i * 1e-9;
        x = sqrt(input);
    }
    double elapsed = ms_since(t0);

    sink_d = x.template convert_to<double>();
    return elapsed;
}

static double dispatch_cpp_dec(int bits) {
    if (bits <= 53)  return bench_cpp_dec<16>();
    if (bits <= 100) return bench_cpp_dec<30>();
    if (bits <= 200) return bench_cpp_dec<60>();
    if (bits <= 500) return bench_cpp_dec<150>();
    return bench_cpp_dec<301>();
}

static double median(std::vector<double> v) {
    std::sort(v.begin(), v.end());
    return v[v.size() / 2];
}

int main() {
    const std::vector<int> bits_list = {53, 100, 200, 500, 1000};

    std::filesystem::create_directory("results");
    std::ofstream csv("results/benchmark.csv");
    csv << "bits,mpfr_raw_ms,boost_mpfr_ms,cpp_dec_ms,overhead_pct\n";

    std::cout << std::fixed << std::setprecision(1);
    std::cout << "Benchmark: " << N_OPS << " sqrt ops, median of "
              << N_TRIALS << " trials (ms)\n";
    std::cout << std::string(68, '-') << "\n";
    std::cout << std::setw(8) << "Bits"
              << std::setw(14) << "GNU MPFR"
              << std::setw(18) << "Boost+mpfr_float"
              << std::setw(20) << "Boost+cpp_dec_float"
              << std::setw(10) << "ovhd%" << "\n";
    std::cout << std::string(68, '-') << "\n";

    for (int bits : bits_list) {
        std::vector<double> raw_times, boost_times, dec_times;
        for (int t = 0; t < N_TRIALS; t++) {
            raw_times  .push_back(bench_mpfr_raw(bits));
            boost_times.push_back(bench_boost_mpfr(bits));
            dec_times  .push_back(dispatch_cpp_dec(bits));
        }
        double r = median(raw_times);
        double b = median(boost_times);
        double d = median(dec_times);
        double overhead = (b - r) / r * 100.0;

        std::cout << std::setw(8) << bits
                  << std::setw(14) << r
                  << std::setw(18) << b
                  << std::setw(20) << d
                  << std::setw(9)  << overhead << "%\n";
        csv << bits << "," << r << "," << b << "," << d << ","
            << overhead << "\n";
    }
    csv.close();
    std::cout << "\nWrote results/benchmark.csv\n";
    return 0;
}
