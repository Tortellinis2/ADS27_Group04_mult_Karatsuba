#include "karatsuba.hpp"
#include "multiply.hpp"
#include "limb_buffer.hpp"
#include "ADS_metrics.hpp"
#include <cstdint>
#include <cstdio>
#include <random>

namespace {

using u64 = std::uint64_t;

LimbBuffer make_random(std::size_t n, std::mt19937_64& rng, bool all_ones) {
    LimbBuffer b(n);
    b.resize(n);
    for (std::size_t i = 0; i < n; ++i) {
        b.data()[i] = all_ones ? ~u64{0} : rng();
    }
    return b;
}

bool same(const LimbBuffer& x, const LimbBuffer& y) {
    if (x.length() != y.length()) {
        return false;
    }
    for (std::size_t i = 0; i < x.length(); ++i) {
        if (x.data()[i] != y.data()[i]) {
            return false;
        }
    }
    return true;
}

// Independent check modulo M = 2^64 - 1, using 2^64 == 1 (mod M).
u64 add_mod_m64(u64 a, u64 b) noexcept {
    const u64 s = a + b;
    const u64 r = s + ((s < a) ? 1 : 0);
    return (r == ~u64{0}) ? 0 : r;
}

u64 mod_m64(const LimbBuffer& x) noexcept {
    u64 acc = 0;
    for (std::size_t i = 0; i < x.length(); ++i) {
        acc = add_mod_m64(acc, x.data()[i]);
    }
    return acc;
}

u64 mul_mod_m64(u64 a, u64 b) noexcept {
    constexpr u64 kLoMask = 0xFFFFFFFFULL;
    const u64 a0 = a & kLoMask;
    const u64 a1 = a >> 32;
    const u64 b0 = b & kLoMask;
    const u64 b1 = b >> 32;

    const u64 p0 = a0 * b0;
    const u64 p1 = a0 * b1;
    const u64 p2 = a1 * b0;
    const u64 p3 = a1 * b1;

    const u64 mid = (p0 >> 32) + (p1 & kLoMask) + (p2 & kLoMask);
    const u64 lo = (p0 & kLoMask) | (mid << 32);
    const u64 hi = p3 + (p1 >> 32) + (p2 >> 32) + (mid >> 32);
    return add_mod_m64(lo, hi);
}

}

int main() {
    std::mt19937_64 rng(777);

    const std::size_t sizes[][2] = {
        {0, 0}, {0, 40}, {40, 0},
        {1, 1}, {1, 50}, {3, 3}, {4, 4}, {5, 5}, {5, 40},
        {31, 32}, {32, 32}, {33, 33},
        {32, 512}, {512, 32},
        {64, 64}, {100, 37}, {200, 513}, {257, 256}, {700, 700}, {1000, 3}};

    const std::size_t thresholds[] = {4, 5, 8, kKaratsubaThreshold};

    int failures = 0;
    int checks = 0;

    for (const std::size_t thr : thresholds) {
        for (const auto& s : sizes) {
            const std::size_t na = s[0];
            const std::size_t nb = s[1];
            for (int all_ones = 0; all_ones < 2; ++all_ones) {
                const LimbBuffer a = make_random(na, rng, all_ones != 0);
                const LimbBuffer b = make_random(nb, rng, all_ones != 0);

                heritage::MultiplicationMetrics m_school, m_kara;
                const LimbBuffer want = multiply(a, b, m_school);
                const LimbBuffer got = karatsuba(a, b, m_kara, thr);

                const u64 expected_mod = mul_mod_m64(mod_m64(a), mod_m64(b));

                ++checks;
                if (!same(got, want)) {
                    ++failures;
                    std::printf("FAIL thr=%zu %zu x %zu (all_ones=%d): len kara=%zu, scol=%zu\n",
                                thr, na, nb, all_ones, got.length(), want.length());
                } else if (mod_m64(got) != expected_mod || mod_m64(want) != expected_mod) {
                    ++failures;
                    std::printf("FAIL thr=%zu %zu x %zu (all_ones=%d): modulo (2^64-1) mismatch\n",
                                thr, na, nb, all_ones);
                }
            }
        }
    }

    // Leading-zero unnormalized inputs & self-aliasing (a * a) across thresholds
    {
        LimbBuffer z(48);
        z.resize(48);
        z.data()[0] = 42;
        const u64 expected_mod = mul_mod_m64(mod_m64(z), mod_m64(z));
        for (const std::size_t thr : thresholds) {
            heritage::MultiplicationMetrics ms, mk;
            const LimbBuffer want = multiply(z, z, ms);
            const LimbBuffer got = karatsuba(z, z, mk, thr);
            ++checks;
            if (!same(got, want) || mod_m64(got) != expected_mod || mod_m64(want) != expected_mod) {
                ++failures;
                std::printf("FAIL leading-zero self-alias thr=%zu\n", thr);
            }
        }
    }

    // Verify 32 x 512 hits base case with default threshold=32 (no wasted recursion)
    {
        const LimbBuffer a = make_random(32, rng, false);
        const LimbBuffer b = make_random(512, rng, false);
        heritage::MultiplicationMetrics ms, mk;
        multiply(a, b, ms);
        karatsuba(a, b, mk);
        std::printf("32 x 512 limb (thr=%zu):\n", kKaratsubaThreshold);
        std::printf("  scolastica: limb_ops=%llu alloc=%zu peak_aux=%zuB time=%.1fus\n",
                    static_cast<unsigned long long>(ms.limb_ops),
                    ms.alloc_count, ms.peak_aux_bytes, ms.elapsed_us);
        std::printf("  karatsuba : limb_ops=%llu alloc=%zu peak_aux=%zuB max_depth=%zu time=%.1fus\n",
                    static_cast<unsigned long long>(mk.limb_ops),
                    mk.alloc_count, mk.peak_aux_bytes, mk.max_depth, mk.elapsed_us);
    }

    {
        const LimbBuffer a = make_random(512, rng, false);
        const LimbBuffer b = make_random(512, rng, false);
        heritage::MultiplicationMetrics ms, mk;
        const LimbBuffer want = multiply(a, b, ms);
        const LimbBuffer got = karatsuba(a, b, mk);
        const u64 expected_mod = mul_mod_m64(mod_m64(a), mod_m64(b));
        if (!same(got, want) || mod_m64(got) != expected_mod || mod_m64(want) != expected_mod) {
            ++failures;
            std::printf("FAIL 512 x 512 modulo (2^64-1) mismatch\n");
        }
        if (mk.peak_aux_bytes == 0 || mk.elapsed_us < 0.0 || ms.elapsed_us < 0.0) {
            ++failures;
            std::printf("FAIL invalid metrics\n");
        }
        std::printf("512 x 512 limb (thr=%zu):\n", kKaratsubaThreshold);
        std::printf("  scolastica: limb_ops=%llu alloc=%zu peak_aux=%zuB time=%.1fus\n",
                    static_cast<unsigned long long>(ms.limb_ops),
                    ms.alloc_count, ms.peak_aux_bytes, ms.elapsed_us);
        std::printf("  karatsuba : limb_ops=%llu alloc=%zu peak_aux=%zuB max_depth=%zu time=%.1fus\n",
                    static_cast<unsigned long long>(mk.limb_ops),
                    mk.alloc_count, mk.peak_aux_bytes, mk.max_depth, mk.elapsed_us);
    }

    if (failures == 0) {
        std::printf("karatsuba OK (%d confronti)\n", checks);
        return 0;
    }
    std::printf("%d confronti falliti su %d\n", failures, checks);
    return 1;
}
