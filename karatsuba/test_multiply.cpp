#include "multiply.hpp"
#include "limb_buffer.hpp"
#include "ADS_metrics.hpp"
#include <cstdint>
#include <cstdio>
#include <initializer_list>
#include <random>
#include <vector>

namespace {

int failures = 0;

LimbBuffer make(std::initializer_list<std::uint64_t> limbs) {
    LimbBuffer b(limbs.size());
    b.resize(limbs.size());
    std::size_t i = 0;
    for (std::uint64_t v : limbs) {
        b.data()[i++] = v;
    }
    return b;
}

bool same_limbs(const LimbBuffer& got, const std::vector<std::uint64_t>& want) {
    if (got.length() != want.size()) {
        return false;
    }
    for (std::size_t i = 0; i < want.size(); ++i) {
        if (got.data()[i] != want[i]) {
            return false;
        }
    }
    return true;
}

void report(bool ok, const char* name) {
    if (!ok) {
        ++failures;
        std::printf("FAIL: %s\n", name);
    }
}

void test_original_cases() {
    heritage::MultiplicationMetrics m;

    LimbBuffer a = make({UINT64_MAX});
    report(same_limbs(multiply(a, a, m), {1, UINT64_MAX - 1}), "(2^64-1)^2");

    report(same_limbs(multiply(make({0}), a, m), {}), "0 * (2^64-1) = 0");
}

void test_one_limb_times_three_limbs() {
    const std::vector<std::uint64_t> want = {
        0xFFFFFFFFFFFFFFFFULL, 0xFFFFFFFFFFFFFFFEULL, 0xFFFFFFFFFFFFFFFEULL, 2};
    LimbBuffer a = make({0xFFFFFFFFFFFFFFFFULL});
    LimbBuffer b = make({1, 2, 3});
    heritage::MultiplicationMetrics m;

    report(same_limbs(multiply(a, b, m), want), "1 limb x 3 limb");
    report(same_limbs(multiply(b, a, m), want), "3 limb x 1 limb (commutativo)");
}

void test_high_limb_zero_is_trimmed() {
    heritage::MultiplicationMetrics m;

    report(same_limbs(multiply(make({2}), make({3}), m), {6}), "2 * 3 = 6 normalizzato");

    report(same_limbs(multiply(make({5, 1}), make({1}), m), {5, 1}),
           "(2^64+5) * 1 normalizzato");
}

void test_random_single_limb_vs_reference() {
    std::mt19937_64 rng(12345);
    heritage::MultiplicationMetrics m;

    for (int iter = 0; iter < 10000; ++iter) {
        const std::uint64_t x = rng();
        const std::uint64_t y = rng();

        constexpr std::uint64_t kLoMask = 0xFFFFFFFFULL;
        const std::uint64_t x0 = x & kLoMask;
        const std::uint64_t x1 = x >> 32;
        const std::uint64_t y0 = y & kLoMask;
        const std::uint64_t y1 = y >> 32;

        const std::uint64_t p0 = x0 * y0;
        const std::uint64_t p1 = x0 * y1;
        const std::uint64_t p2 = x1 * y0;
        const std::uint64_t p3 = x1 * y1;

        const std::uint64_t mid = (p0 >> 32) + (p1 & kLoMask) + (p2 & kLoMask);
        const std::uint64_t lo = (p0 & kLoMask) | (mid << 32);
        const std::uint64_t hi = p3 + (p1 >> 32) + (p2 >> 32) + (mid >> 32);

        std::vector<std::uint64_t> want;
        if (hi != 0) {
            want = {lo, hi};
        } else if (lo != 0) {
            want = {lo};
        }

        if (!same_limbs(multiply(make({x}), make({y}), m), want)) {
            ++failures;
            std::printf("FAIL: random x=%llu y=%llu\n",
                        static_cast<unsigned long long>(x),
                        static_cast<unsigned long long>(y));
            return;
        }
    }
}

}

int main() {
    test_original_cases();
    test_one_limb_times_three_limbs();
    test_high_limb_zero_is_trimmed();
    test_random_single_limb_vs_reference();

    if (failures == 0) {
        std::printf("multiply OK\n");
        return 0;
    }
    std::printf("%d test falliti\n", failures);
    return 1;
}
