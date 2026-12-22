#include "karatsuba.hpp"
#include "limb_buffer.hpp"
#include "ADS_metrics.hpp"
#include "multiply.hpp"
#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <random>
#include <string>
#include <vector>

namespace {

LimbBuffer make_random(std::size_t n, std::mt19937_64& rng) {
    LimbBuffer b(n);
    b.resize(n);
    for (std::size_t i = 0; i < n; ++i) {
        b.data()[i] = rng();
    }
    return b;
}

std::string csv_escape(const std::string& s) {
    bool needs_quote = false;
    for (char c : s) {
        if (c == ',' || c == '"' || c == '\n' || c == '\r') {
            needs_quote = true;
            break;
        }
    }
    if (!needs_quote) {
        return s;
    }
    std::string out = "\"";
    for (char c : s) {
        if (c == '"') {
            out += "\"\"";
        } else {
            out += c;
        }
    }
    out += '"';
    return out;
}

std::string trim_val(const std::string& line) {
    const auto pos = line.find(':');
    if (pos == std::string::npos) {
        return "";
    }
    const std::string raw = line.substr(pos + 1);
    const auto first = raw.find_first_not_of(" \t");
    if (first == std::string::npos) {
        return "";
    }
    const auto last = raw.find_last_not_of(" \t\r\n");
    return raw.substr(first, last - first + 1);
}

std::string detect_cpu() {
    const std::string arch =
#if defined(__x86_64__) || defined(_M_X64)
        "x86_64";
#elif defined(__aarch64__) || defined(_M_ARM64)
        "arm64";
#else
        "unknown-arch";
#endif
#if defined(__linux__)
    std::ifstream in("/proc/cpuinfo");
    std::string line;
    std::string model_name, vendor, family, model, cores, mhz;
    while (std::getline(in, line)) {
        if (model_name.empty() && line.rfind("model name", 0) == 0) {
            model_name = trim_val(line);
        } else if (vendor.empty() && line.rfind("vendor_id", 0) == 0) {
            vendor = trim_val(line);
        } else if (family.empty() && line.rfind("cpu family", 0) == 0) {
            family = trim_val(line);
        } else if (model.empty() && line.rfind("model", 0) == 0 && line.rfind("model name", 0) != 0) {
            model = trim_val(line);
        } else if (cores.empty() && line.rfind("cpu cores", 0) == 0) {
            cores = trim_val(line);
        } else if (mhz.empty() && line.rfind("cpu MHz", 0) == 0) {
            mhz = trim_val(line);
        }
    }
    if (!model_name.empty() && model_name != "unknown") {
        return model_name;
    }
    std::string desc = vendor.empty() ? arch : vendor;
    if (!family.empty()) {
        desc += " family " + family;
    }
    if (!model.empty()) {
        desc += " model " + model;
    }
    desc += " (" + arch;
    if (!cores.empty()) {
        desc += ", " + cores + " cores";
    }
    if (!mhz.empty()) {
        desc += ", " + mhz + " MHz";
    }
    desc += ")";
    return desc;
#else
    return arch;
#endif
}

std::string compiler_id() {
#if defined(__clang__)
    return std::string("clang ") + __clang_version__;
#elif defined(__GNUC__)
    return std::string("gcc ") + __VERSION__;
#elif defined(_MSC_VER)
    return "msvc " + std::to_string(_MSC_VER);
#else
    return "unknown";
#endif
}

template <typename Fn>
double median_us(Fn&& fn, std::size_t reps, heritage::MultiplicationMetrics& out_metrics) {
    {
        heritage::MultiplicationMetrics warm;
        (void)fn(warm);
    }
    std::vector<double> samples;
    samples.reserve(reps);
    for (std::size_t i = 0; i < reps; ++i) {
        heritage::MultiplicationMetrics m;
        (void)fn(m);
        samples.push_back(m.elapsed_us);
        if (i == 0) {
            out_metrics = m;
        }
    }
    std::sort(samples.begin(), samples.end());
    const std::size_t mid = samples.size() / 2;
    if (samples.size() % 2 == 1) {
        return samples[mid];
    }
    return 0.5 * (samples[mid - 1] + samples[mid]);
}

std::size_t reps_for(std::size_t na, std::size_t nb) noexcept {
    const std::size_t prod = na * nb;
    if (prod <= 64ULL * 64ULL) {
        return 51;
    }
    if (prod <= 512ULL * 512ULL) {
        return 15;
    }
    if (prod <= 1024ULL * 1024ULL) {
        return 7;
    }
    return 5;
}

}

int main(int argc, char** argv) {
    const char* out_path = (argc > 1) ? argv[1] : "bench.csv";
    const char* flags =
#ifdef BENCH_FLAGS
        BENCH_FLAGS;
#else
        "unknown";
#endif

    const std::string comp = csv_escape(compiler_id());
    const std::string flg = csv_escape(flags);
    const std::string cpu = csv_escape(detect_cpu());

    std::FILE* fp = std::fopen(out_path, "w");
    if (fp == nullptr) {
        std::fprintf(stderr, "Cannot open %s for writing\n", out_path);
        return 1;
    }

    std::fprintf(fp,
                 "na,nb,algo,threshold,limb_ops,alloc_count,peak_aux_bytes,max_depth,median_us,compiler,flags,cpu\n");

    struct Case {
        std::size_t na;
        std::size_t nb;
    };
    const Case cases[] = {
        {16, 16}, {32, 32}, {64, 64}, {128, 128},
        {256, 256}, {512, 512}, {1024, 1024}, {2048, 2048},
        {32, 512}, {64, 512}, {100, 37}, {200, 513}
    };

    std::mt19937_64 rng(2026);
    for (const Case& c : cases) {
        const LimbBuffer a = make_random(c.na, rng);
        const LimbBuffer b = make_random(c.nb, rng);
        const std::size_t reps = reps_for(c.na, c.nb);

        heritage::MultiplicationMetrics ms;
        const double ts = median_us(
            [&](heritage::MultiplicationMetrics& m) { return multiply(a, b, m); }, reps, ms);
        std::fprintf(fp, "%zu,%zu,schoolbook,0,%llu,%zu,%zu,%zu,%.2f,%s,%s,%s\n",
                     c.na, c.nb,
                     static_cast<unsigned long long>(ms.limb_ops),
                     ms.alloc_count, ms.peak_aux_bytes, ms.max_depth, ts,
                     comp.c_str(), flg.c_str(), cpu.c_str());

        heritage::MultiplicationMetrics mk;
        const double tk = median_us(
            [&](heritage::MultiplicationMetrics& m) { return karatsuba(a, b, m, kKaratsubaThreshold); },
            reps, mk);
        std::fprintf(fp, "%zu,%zu,karatsuba,%zu,%llu,%zu,%zu,%zu,%.2f,%s,%s,%s\n",
                     c.na, c.nb, kKaratsubaThreshold,
                     static_cast<unsigned long long>(mk.limb_ops),
                     mk.alloc_count, mk.peak_aux_bytes, mk.max_depth, tk,
                     comp.c_str(), flg.c_str(), cpu.c_str());

        std::printf("%4zu x %-4zu | school: %9llu ops %8.2f us | kara(thr=%zu): %9llu ops %8.2f us %6zu B peak %4zu allocs\n",
                    c.na, c.nb,
                    static_cast<unsigned long long>(ms.limb_ops), ts,
                    kKaratsubaThreshold,
                    static_cast<unsigned long long>(mk.limb_ops), tk,
                    mk.peak_aux_bytes, mk.alloc_count);
    }

    std::fclose(fp);
    std::printf("Wrote %s\n", out_path);
    return 0;
}
