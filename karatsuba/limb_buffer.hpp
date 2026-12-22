#pragma once
#include <cstddef>
#include <cstdint>

class LimbBuffer {
public:
    explicit LimbBuffer(std::size_t cap);
    ~LimbBuffer();

    LimbBuffer(const LimbBuffer& other);
    LimbBuffer& operator=(const LimbBuffer& other);
    LimbBuffer(LimbBuffer&& other) noexcept;
    LimbBuffer& operator=(LimbBuffer&& other) noexcept;

    std::uint64_t* data() noexcept { return limbs_; }
    const std::uint64_t* data() const noexcept { return limbs_; }
    std::size_t length() const noexcept { return length_; }
    std::size_t capacity() const noexcept { return capacity_; }

    void resize(std::size_t new_len);

private:
    std::uint64_t* limbs_;
    std::size_t capacity_;
    std::size_t length_;
};
