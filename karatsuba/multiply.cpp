#include "multiply.hpp"
#include <algorithm>
#include <cstdint>

namespace {

struct U128 {
    std::uint64_t lo;
    std::uint64_t hi;
};

constexpr U128 mul64(std::uint64_t a, std::uint64_t b) noexcept {
    constexpr std::uint64_t kLoMask = 0xFFFFFFFFULL;
    const std::uint64_t a_lo = a & kLoMask;
    const std::uint64_t a_hi = a >> 32;
    const std::uint64_t b_lo = b & kLoMask;
    const std::uint64_t b_hi = b >> 32;

    const std::uint64_t p0 = a_lo * b_lo;
    const std::uint64_t p1 = a_lo * b_hi;
    const std::uint64_t p2 = a_hi * b_lo;
    const std::uint64_t p3 = a_hi * b_hi;

    const std::uint64_t mid = (p0 >> 32) + (p1 & kLoMask) + (p2 & kLoMask);
    const std::uint64_t lo = (p0 & kLoMask) | (mid << 32);
    const std::uint64_t hi = p3 + (p1 >> 32) + (p2 >> 32) + (mid >> 32);
    return {lo, hi};
}

}

void schoolbook_raw(const std::uint64_t* x, std::size_t na,
                    const std::uint64_t* y, std::size_t nb,
                    std::uint64_t* r, heritage::MultiplicationMetrics& m) {
    for (std::size_t i = 0; i < na; ++i) {
        std::uint64_t carry = 0;
        for (std::size_t j = 0; j < nb; ++j) {
            const U128 p = mul64(x[i], y[j]);
            const std::uint64_t s1 = p.lo + r[i + j];
            const std::uint64_t c1 = (s1 < p.lo) ? 1 : 0;
            const std::uint64_t s2 = s1 + carry;
            const std::uint64_t c2 = (s2 < s1) ? 1 : 0;
            r[i + j] = s2;
            carry = p.hi + c1 + c2;
            ++m.limb_ops;
        }
        r[i + nb] = carry;
    }
}

LimbBuffer multiply(const LimbBuffer& a, const LimbBuffer& b, heritage::MultiplicationMetrics& m) {
    heritage::ScopedTimer timer(m.elapsed_us);
    const std::size_t na = a.length();
    const std::size_t nb = b.length();

    if (na == 0 || nb == 0) {
        return LimbBuffer(1);
    }

    const std::size_t total = na + nb;
    LimbBuffer result(total);
    result.resize(total);
    ++m.alloc_count;
    m.peak_aux_bytes = std::max(m.peak_aux_bytes, total * sizeof(std::uint64_t));

    schoolbook_raw(a.data(), na, b.data(), nb, result.data(), m);

    std::uint64_t* r = result.data();
    std::size_t len = total;
    while (len > 0 && r[len - 1] == 0) {
        --len;
    }
    result.resize(len);
    return result;
}
