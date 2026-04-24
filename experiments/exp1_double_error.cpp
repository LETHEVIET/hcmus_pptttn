// =============================================================
// Experiment 1 — Accumulated rounding error: float vs double vs mpfr
// Slide: "Giới hạn của kiểu double trong C++"
//
// What it does:
//   Sums 1/3 incrementally and records the absolute error at
//   checkpoints (1, 10, 100, 1K, 10K, 100K, 1M) for three types:
//     - float
//     - double
//     - mpfr_float_50 (Boost.Multiprecision, 50 decimal digits)
//
// Outputs:
//   1. Human-readable summary to stdout.
//   2. results/exp1_error.csv (n, float_err, double_err, mp50_err)
//      consumed by plot.py to draw the error-accumulation chart.
//
// Build:
//   g++ -O2 -std=c++17 exp1_double_error.cpp -lmpfr -lgmp -o exp1_double_error
// Run:
//   ./exp1_double_error
// =============================================================
#include <boost/multiprecision/mpfr.hpp>
#include <iostream>
#include <iomanip>
#include <fstream>
#include <filesystem>
#include <cmath>

using namespace boost::multiprecision;

typedef number<mpfr_float_backend<50>> mp50;

struct Snapshot {
    int    n;
    double err_float;
    double err_double;
    double err_mp50;
};

int main() {
    std::vector<Snapshot> data;
    const int N = 1'000'000;

    float  sf = 0.0f;
    double sd = 0.0;
    mp50   sm = 0;

    int checkpoints[] = {1, 10, 100, 1000, 10000, 100000, 1000000};
    int next_ck = 0;

    for (int i = 1; i <= N; ++i) {
        sf += 1.0f / 3.0f;
        sd += 1.0 / 3.0;
        sm += mp50(1) / mp50(3);

        if (next_ck < 7 && i == checkpoints[next_ck]) {
            float  exact_f = static_cast<float>(i) / 3.0f;
            double exact_d = static_cast<double>(i) / 3.0;
            mp50   exact_m = mp50(i) / mp50(3);

            data.push_back({
                i,
                static_cast<double>(std::abs(sf - exact_f)),
                std::abs(sd - exact_d),
                static_cast<double>(abs(sm - exact_m))
            });
            ++next_ck;
        }
    }

    // Print summary
    std::cout << std::setprecision(20);
    std::cout << "=== Accumulated error after 1M additions of 1/3 ===\n\n";
    std::cout << "float  error: " << data.back().err_float << "\n";
    std::cout << "double error: " << data.back().err_double << "\n";
    std::cout << "mp50   error: " << data.back().err_mp50  << "\n";

    double eps = 1.0;
    while (1.0 + eps / 2.0 != 1.0) eps /= 2.0;
    std::cout << "\nMachine epsilon (double): " << eps << "\n";

    // CSV for plotting
    std::filesystem::create_directory("results");
    std::ofstream csv("results/exp1_error.csv");
    csv << "n,float_err,double_err,mp50_err\n";
    for (const auto& row : data) {
        csv << row.n << ","
            << row.err_float << ","
            << row.err_double << ","
            << row.err_mp50 << "\n";
    }
    csv.close();
    std::cout << "\nWrote results/exp1_error.csv\n";
    return 0;
}
