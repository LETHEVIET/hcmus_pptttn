// =============================================================
// Experiment 4 — Precision conversion table & API demo
// Slide: "Phân tích sai số và kiểm soát độ chính xác"
//
// What it does:
//   1. Prints the bit → decimal digit conversion table
//      (formula: d ≈ 0.30103 × p, ε_p = 2^-(p-1))
//      matching the table on slide 8.
//   2. Demonstrates runtime precision via mpfr_float::default_precision().
//   3. Demonstrates compile-time precision via mpfr_float_backend<N>.
//
// Build:
//   g++ -O2 -std=c++17 exp4_precision_table.cpp -lmpfr -lgmp -o exp4_precision_table
// Run:
//   ./exp4_precision_table
// =============================================================
#include <boost/multiprecision/mpfr.hpp>
#include <iostream>
#include <iomanip>
#include <cmath>

using namespace boost::multiprecision;

int main() {
    std::cout << "=== Precision conversion table ===\n";
    std::cout << std::setw(8)  << "Bits(p)"
              << std::setw(12) << "Digits(d)"
              << std::setw(24) << "epsilon_p = 2^-(p-1)"
              << std::setw(20) << "~10^-d\n";
    std::cout << std::string(64, '-') << "\n";

    int bits[] = {53, 100, 200, 332, 500, 1000};
    for (int p : bits) {
        int    d   = static_cast<int>(std::round(p * 0.30103));
        double eps = std::pow(2.0, -(p - 1));
        std::cout << std::setw(8)  << p
                  << std::setw(12) << d
                  << std::setw(24) << std::scientific << std::setprecision(2) << eps
                  << std::setw(20) << ("10^-" + std::to_string(d)) << "\n";
    }

    std::cout << "\n=== Runtime precision demo ===\n";
    for (int d : {30, 50, 100, 200}) {
        // default_precision() takes DECIMAL DIGITS (Digits10), not bits.
        mpfr_float::default_precision(d + 5);
        mpfr_float x = sqrt(mpfr_float(2));
        int actual_digits = (int)x.precision();
        std::cout << "Requested " << d << " digits -> "
                  << actual_digits << " digits -> sqrt(2) = "
                  << std::setprecision(d) << x << "\n\n";
    }

    std::cout << "=== Compile-time precision demo ===\n";
    {
        typedef number<mpfr_float_backend<50>>  mp50;
        typedef number<mpfr_float_backend<100>> mp100;

        mp50  a = sqrt(mp50(2));
        mp100 b = sqrt(mp100(2));

        std::cout << "50-digit sqrt(2):\n  "
                  << std::setprecision(50) << a << "\n\n";
        std::cout << "100-digit sqrt(2):\n  "
                  << std::setprecision(100) << b << "\n\n";

        // compile-time backend: template parameter is decimal digits (Digits10)
        std::cout << "mp100 precision ~ 100 decimal digits (compile-time)\n";
    }

    return 0;
}
