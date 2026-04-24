// =============================================================
// Experiment 2 — Newton–Raphson √2: double vs arbitrary precision
// Slide: "Ứng dụng tính toán số — Newton–Raphson"
//
// What it does:
//   Computes √2 iteratively using the formula x_{n+1} = (x_n + N/x_n)/2
//   for three precision levels and records |x_k - √2| at each step:
//     - IEEE double                     (reference: std::sqrt)
//     - mpfr_float_backend<100>         (reference: Boost sqrt @ 100 dps)
//     - mpfr_float_backend<200>         (reference: Boost sqrt @ 200 dps)
//
//   The three curves fan out at iteration ~4: double hits the machine
//   epsilon floor (~10^-16) and stops descending, while the 100- and
//   200-digit runs continue down to their respective precision floors.
//   This is the intended demonstration that arbitrary precision unlocks
//   deeper convergence observation.
//
// Expected convergence (quadratic): each iteration doubles correct digits
// until it hits the precision floor of the representation.
//
// Outputs:
//   1. Human-readable summary to stdout.
//   2. results/newton.csv
//      (iteration, log10_err_double, log10_err_100dps, log10_err_200dps)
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

// Same trace using IEEE double. Stops on exact fixed point (delta == 0),
// which double always reaches once x_k rounds to the IEEE-nearest √N.
static std::vector<double> newton_sqrt_trace_double(double N, int max_iter = 50) {
    std::vector<double> errors;
    double ref = std::sqrt(N);
    double x   = N / 2.0;
    errors.push_back(std::abs(x - ref));
    for (int i = 0; i < max_iter; i++) {
        double xn    = (x + N / x) / 2.0;
        double delta = std::abs(xn - x);
        x = xn;
        errors.push_back(std::abs(x - ref));
        if (delta == 0.0) break;
    }
    return errors;
}

// Convert an mpfr-backed value to its base-10 exponent (for CSV logging).
// Boost's log10 works at the backend precision; convert to double for CSV.
template <typename T>
double log10_abs(const T& x) {
    return log10(x).template convert_to<double>();
}

int main() {
    std::cout << "=== Newton-Raphson sqrt(2) ===\n\n";

    // double run
    auto err_d = newton_sqrt_trace_double(2.0);

    // 100-dps run
    mp100 ref100 = sqrt(mp100(2));
    auto err100  = newton_sqrt_trace<mp100, 99>(mp100(2), ref100);

    // 200-dps run
    mp200 ref200 = sqrt(mp200(2));
    auto err200  = newton_sqrt_trace<mp200, 199>(mp200(2), ref200);

    std::cout << "double  Newton converged in " << (err_d.size()   - 1)
              << " iterations.\n";
    std::cout << "100-dps Newton converged in " << (err100.size() - 1)
              << " iterations.\n";
    std::cout << "200-dps Newton converged in " << (err200.size() - 1)
              << " iterations.\n\n";

    std::cout << "Per-iteration error (double):\n";
    std::cout << std::scientific << std::setprecision(3);
    for (size_t k = 0; k < err_d.size(); k++) {
        std::cout << "  step " << std::setw(2) << k
                  << "  err = " << err_d[k] << "\n";
    }

    // CSV output for plotting.
    std::filesystem::create_directory("results");
    std::ofstream csv("results/newton.csv");
    csv << "iteration,log10_err_double,log10_err_100dps,log10_err_200dps\n";
    size_t n = std::max({err_d.size(), err100.size(), err200.size()});
    for (size_t k = 0; k < n; k++) {
        bool hasD   = k < err_d.size()   && err_d[k]   != 0.0;
        bool has100 = k < err100.size()  && err100[k]  != 0;
        bool has200 = k < err200.size()  && err200[k]  != 0;
        if (!hasD && !has100 && !has200) continue;  // skip fully-empty rows
        csv << k << ",";
        // Leave a field blank if data is missing OR error is exactly zero
        // (below the backend's representable precision).  Pandas reads an
        // empty field as NaN and matplotlib drops NaN points silently.
        if (hasD)   csv << std::log10(err_d[k]);
        csv << ",";
        if (has100) csv << log10_abs(err100[k]);
        csv << ",";
        if (has200) csv << log10_abs(err200[k]);
        csv << "\n";
    }
    csv.close();
    std::cout << "\nWrote results/newton.csv\n";
    return 0;
}
