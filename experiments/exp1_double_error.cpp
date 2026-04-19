// =============================================================
// Experiment 1 — Accumulated rounding error: float vs double
// Slide: "Giới hạn của kiểu double trong C++"
//
// What it does:
//   Sums 1/3 one million times using float and double, then
//   compares the result to the exact rational value 10^6/3.
//   Also computes the machine epsilon for double empirically.
//
// Build:
//   g++ -O2 -std=c++17 exp1_double_error.cpp -o exp1_double_error
// Run:
//   ./exp1_double_error
// =============================================================
#include <iostream>
#include <iomanip>
#include <cmath>

int main() {
    // Sum 1/3 one million times
    double s = 0.0;
    for (int i = 0; i < 1000000; i++)
        s += 1.0 / 3.0;

    double exact = 1000000.0 / 3.0;
    double error = std::abs(s - exact);

    std::cout << std::setprecision(20);
    std::cout << "Sum of 1/3 x 1,000,000 times:\n";
    std::cout << "  Result : " << s << "\n";
    std::cout << "  Exact  : " << exact << "\n";
    std::cout << "  Error  : " << error << "\n";
    std::cout << "  Rel err: " << error / exact << "\n";

    // Machine epsilon
    double eps = 1.0;
    while (1.0 + eps/2.0 != 1.0) eps /= 2.0;
    std::cout << "\nMachine epsilon (double): " << eps << "\n";

    // float
    float sf = 0.0f;
    for (int i = 0; i < 1000000; i++)
        sf += 1.0f / 3.0f;
    float ef = 1000000.0f / 3.0f;
    std::cout << "\nSame test with float:\n";
    std::cout << "  Error  : " << std::abs(sf - ef) << "\n";

    return 0;
}
