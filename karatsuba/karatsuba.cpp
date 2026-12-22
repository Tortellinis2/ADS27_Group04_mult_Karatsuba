#include "karatsuba.hpp"
#include "multiply.hpp"
#include <algorithm>
#include <cassert>
#include <cstdint>
#include <utility>

namespace {

using u64 = std::uint64_t;

struct AuxTracker {
    std::size_t live{0};
    std::size_t peak{0};

    void add(std::size_t bytes) noexcept {
        live += bytes;
        if (live > peak) {
            peak = live;
        }
    }

    void sub(std::size_t bytes) noexcept {
        assert(bytes <= live);
        live -= bytes;
    }
};

struct TrackedBuf {
    LimbBuffer buf;
    AuxTracker* tracker;
    std::size_t bytes;

    TrackedBuf(std::size_t n, heritage::MultiplicationMetrics& m, AuxTracker& t)
        : buf(n), tracker(&t), bytes(n * sizeof(u64)) {
        buf.resize(n);
        ++m.alloc_count;
        tracker->add(bytes);
    }

    ~TrackedBuf() {
        if (tracker != nullptr) {
            tracker->sub(bytes);
        }
    }

    TrackedBuf(const TrackedBuf&) = delete;
    TrackedBuf& operator=(const TrackedBuf&) = delete;

    TrackedBuf(TrackedBuf&& other) noexcept
        : buf(std::move(other.buf)), tracker(other.tracker), bytes(other.bytes) {
        other.tracker = nullptr;
        other.bytes = 0;
    }

    TrackedBuf& operator=(TrackedBuf&& other) noexcept {
        if (this != &other) {
            if (tracker != nullptr) {
                tracker->sub(bytes);
            }
            buf = std::move(other.buf);
            tracker = other.tracker;
            bytes = other.bytes;
            other.tracker = nullptr;
            other.bytes = 0;
        }
        return *this;
    }
};

void add_into(u64* dst, std::size_t dst_len, const u64* src, std::size_t src_len,
              heritage::MultiplicationMetrics& m) {
    assert(src_len <= dst_len);
    u64 carry = 0;
    std::size_t i = 0;
    for (; i < src_len; ++i) {
        const u64 s1 = dst[i] + src[i];
        const u64 c1 = (s1 < dst[i]) ? 1 : 0;
        const u64 s2 = s1 + carry;
        const u64 c2 = (s2 < s1) ? 1 : 0;
        dst[i] = s2;
        carry = c1 + c2;
        ++m.limb_ops;
    }
    for (; carry != 0 && i < dst_len; ++i) {
        carry = (dst[i] == ~u64{0}) ? 1 : 0;
        dst[i] += 1;
        ++m.limb_ops;
    }
    assert(carry == 0);
}

void sub_from(u64* x, std::size_t x_len, const u64* y, std::size_t y_len,
              heritage::MultiplicationMetrics& m) {
    assert(y_len <= x_len);
    u64 borrow = 0;
    std::size_t i = 0;
    for (; i < y_len; ++i) {
        const u64 d = x[i] - y[i];
        const u64 b1 = (x[i] < y[i]) ? 1 : 0;
        x[i] = d - borrow;
        borrow = b1 | ((d < borrow) ? 1 : 0);
        ++m.limb_ops;
    }
    for (; borrow != 0 && i < x_len; ++i) {
        borrow = (x[i] == 0) ? 1 : 0;
        x[i] -= 1;
        ++m.limb_ops;
    }
    assert(borrow == 0);
}

void add_shifted(u64* out, std::size_t out_len, std::size_t shift,
                 const u64* src, std::size_t src_len,
                 heritage::MultiplicationMetrics& m) {
    const std::size_t room = (shift < out_len) ? out_len - shift : 0;
    const std::size_t use = std::min(src_len, room);
    for (std::size_t i = use; i < src_len; ++i) {
        assert(src[i] == 0);
    }
    if (use > 0) {
        add_into(out + shift, room, src, use, m);
    }
}

TrackedBuf karatsuba_rec(const u64* a, std::size_t na,
                         const u64* b, std::size_t nb,
                         std::size_t threshold,
                         heritage::MultiplicationMetrics& m, AuxTracker& tracker,
                         std::size_t depth) {
    if (depth > m.max_depth) {
        m.max_depth = depth;
    }

    if (na <= threshold || nb <= threshold) {
        TrackedBuf out(na + nb, m, tracker);
        schoolbook_raw(a, na, b, nb, out.buf.data(), m);
        return out;
    }

    const std::size_t half = std::max(na, nb) / 2;

    const std::size_t la = std::min(half, na);
    const std::size_t ha = na - la;
    const std::size_t lb = std::min(half, nb);
    const std::size_t hb = nb - lb;

    const u64* a_lo = a;
    const u64* a_hi = a + la;
    const u64* b_lo = b;
    const u64* b_hi = b + lb;

    const std::size_t total = na + nb;

    // Unbalanced fast paths: skip zero high half to avoid allocating z2/sa/sb.
    if (ha == 0) {
        TrackedBuf z0 = karatsuba_rec(a_lo, la, b_lo, lb, threshold, m, tracker, depth + 1);
        TrackedBuf z1 = karatsuba_rec(a_lo, la, b_hi, hb, threshold, m, tracker, depth + 1);
        TrackedBuf out(total, m, tracker);
        add_shifted(out.buf.data(), total, 0, z0.buf.data(), z0.buf.length(), m);
        add_shifted(out.buf.data(), total, half, z1.buf.data(), z1.buf.length(), m);
        return out;
    }
    if (hb == 0) {
        TrackedBuf z0 = karatsuba_rec(a_lo, la, b_lo, lb, threshold, m, tracker, depth + 1);
        TrackedBuf z1 = karatsuba_rec(a_hi, ha, b_lo, lb, threshold, m, tracker, depth + 1);
        TrackedBuf out(total, m, tracker);
        add_shifted(out.buf.data(), total, 0, z0.buf.data(), z0.buf.length(), m);
        add_shifted(out.buf.data(), total, half, z1.buf.data(), z1.buf.length(), m);
        return out;
    }

    TrackedBuf z0 = karatsuba_rec(a_lo, la, b_lo, lb, threshold, m, tracker, depth + 1);
    TrackedBuf z2 = karatsuba_rec(a_hi, ha, b_hi, hb, threshold, m, tracker, depth + 1);

    TrackedBuf z1 = [&]() {
        TrackedBuf sa(std::max(la, ha) + 1, m, tracker);
        add_into(sa.buf.data(), sa.buf.length(), a_lo, la, m);
        add_into(sa.buf.data(), sa.buf.length(), a_hi, ha, m);

        TrackedBuf sb(std::max(lb, hb) + 1, m, tracker);
        add_into(sb.buf.data(), sb.buf.length(), b_lo, lb, m);
        add_into(sb.buf.data(), sb.buf.length(), b_hi, hb, m);

        return karatsuba_rec(sa.buf.data(), sa.buf.length(),
                             sb.buf.data(), sb.buf.length(),
                             threshold, m, tracker, depth + 1);
    }();

    sub_from(z1.buf.data(), z1.buf.length(), z0.buf.data(), z0.buf.length(), m);
    sub_from(z1.buf.data(), z1.buf.length(), z2.buf.data(), z2.buf.length(), m);

    TrackedBuf out(total, m, tracker);
    add_shifted(out.buf.data(), total, 0, z0.buf.data(), z0.buf.length(), m);
    add_shifted(out.buf.data(), total, half, z1.buf.data(), z1.buf.length(), m);
    add_shifted(out.buf.data(), total, 2 * half, z2.buf.data(), z2.buf.length(), m);
    return out;
}

}

LimbBuffer karatsuba(const LimbBuffer& a, const LimbBuffer& b,
                     heritage::MultiplicationMetrics& m,
                     std::size_t threshold) {
    assert(threshold >= 4);
    const std::size_t eff_threshold = std::max<std::size_t>(threshold, 4);

    heritage::ScopedTimer timer(m.elapsed_us);
    const std::size_t na = a.length();
    const std::size_t nb = b.length();

    if (na == 0 || nb == 0) {
        return LimbBuffer(1);
    }

    AuxTracker tracker;
    LimbBuffer r = std::move(
        karatsuba_rec(a.data(), na, b.data(), nb, eff_threshold, m, tracker, 0).buf);
    assert(tracker.live == 0);
    m.peak_aux_bytes = std::max(m.peak_aux_bytes, tracker.peak);

    std::size_t len = na + nb;
    while (len > 0 && r.data()[len - 1] == 0) {
        --len;
    }
    r.resize(len);
    return r;
}
