// =============================================================
// Experiment 2 — Newton–Raphson √2 with arbitrary precision
// Slide: "Ứng dụng tính toán số — Newton–Raphson"
//
// What it does:
//   Computes √2 iteratively using the formula x_{n+1} = (x_n + N/x_n)/2
//   at 100 and 200 decimal digits of precision via
//   boost::multiprecision::mpfr_float_backend.
//   Records the per-iteration residual |x_k - √2| against Boost's
//   built-in sqrt as the reference solution.
//
// Expected convergence (quadratic): each iteration doubles correct digits.
//
// Outputs:
//   1. Human-readable summary to stdout.
//   2. results/newton.csv  (iteration, error_100dps, error_200dps)
//      consumed by plot.py to draw the convergence chart.
//
// Build:
//   g++ -O2 -std=c++17 exp2_newton_sqrt.cpp -lmpfr -lgmp -o exp2_newton_sqrt
// Run:
//   ./exp2_newton_sqrt
// =============================================================
#include <boost/multiprecision/mpfr.hpp>
#include <iostream>
#include <iomanip>
#include <fstream>
#include <filesystem>
#include <vector>
#include <cmath>

using namespace boost::multiprecision;

typedef number<mpfr_float_backend<100>> mp100;
typedef number<mpfr_float_backend<200>> mp200;

// Runs Newton–Raphson for sqrt(N) and records |x_k - ref| per iteration.
// Stops when the delta falls below 10^-(Digits-5) or max_iter is reached.
template <typename T, int Digits>
std::vector<T> newton_sqrt_trace(T N, T ref, int max_iter = 300) {
    std::vector<T> errors;
    T x   = N / 2;
    T eps = pow(T(10), T(-(Digits - 5)));
    errors.push_back(abs(x - ref));
    for (int i = 0; i < max_iter; i++) {
        T xn = (x + N / x) / 2;
        T delta = abs(xn - x);
        x = xn;
        errors.push_back(abs(x - ref));
        if (delta < eps) break;
    }
    return errors;
}

// Convert an mpfr-backed value to its base-10 exponent (for CSV logging).
// Returns log10(|x|); returns a very negative number for x == 0.
template <typename T>
double log10_abs(const T& x) {
    if (x == 0) return -1e300;
    // Boost's log10 works at the backend precision; convert to double for CSV.
    return log10(x).template convert_to<double>();
}

int main() {
    std::cout << "=== Newton-Raphson sqrt(2) ===\n\n";

    // 100-dps run
    mp100 ref100 = sqrt(mp100(2));
    auto err100  = newton_sqrt_trace<mp100, 99>(mp100(2), ref100);

    // 200-dps run
    mp200 ref200 = sqrt(mp200(2));
    auto err200  = newton_sqrt_trace<mp200, 199>(mp200(2), ref200);

    std::cout << "100-dps Newton converged in " << (err100.size() - 1)
              << " iterations.\n";
    std::cout << "200-dps Newton converged in " << (err200.size() - 1)
              << " iterations.\n\n";

    std::cout << "Per-iteration error (100 dps):\n";
    std::cout << std::scientific << std::setprecision(3);
    for (size_t k = 0; k < err100.size(); k++) {
        std::cout << "  step " << std::setw(2) << k
                  << "  err = " << err100[k] << "\n";
    }

    // CSV output for plotting.
    std::filesystem::create_directory("results");
    std::ofstream csv("results/newton.csv");
    csv << "iteration,log10_err_100dps,log10_err_200dps\n";
    size_t n = std::max(err100.size(), err200.size());
    for (size_t k = 0; k < n; k++) {
        csv << k << ",";
        csv << (k < err100.size() ? log10_abs(err100[k]) : 0.0) << ",";
        csv << (k < err200.size() ? log10_abs(err200[k]) : 0.0) << "\n";
    }
    csv.close();
    std::cout << "\nWrote results/newton.csv\n";
    return 0;
}
