#include "limb_buffer.hpp"
#include <algorithm>
#include <utility>

LimbBuffer::LimbBuffer(std::size_t cap)
    : limbs_(new std::uint64_t[cap]()), capacity_(cap), length_(0) {}

LimbBuffer::~LimbBuffer() {
    delete[] limbs_;
}

LimbBuffer::LimbBuffer(const LimbBuffer& other)
    : limbs_(new std::uint64_t[other.capacity_]()),
      capacity_(other.capacity_),
      length_(other.length_) {
    if (length_ > 0) {
        std::copy(other.limbs_, other.limbs_ + length_, limbs_);
    }
}

LimbBuffer& LimbBuffer::operator=(const LimbBuffer& other) {
    if (this != &other) {
        LimbBuffer tmp(other);
        std::swap(limbs_, tmp.limbs_);
        std::swap(capacity_, tmp.capacity_);
        std::swap(length_, tmp.length_);
    }
    return *this;
}

LimbBuffer::LimbBuffer(LimbBuffer&& other) noexcept
    : limbs_(other.limbs_), capacity_(other.capacity_), length_(other.length_) {
    other.limbs_ = nullptr;
    other.capacity_ = 0;
    other.length_ = 0;
}

LimbBuffer& LimbBuffer::operator=(LimbBuffer&& other) noexcept {
    if (this != &other) {
        delete[] limbs_;
        limbs_ = other.limbs_;
        capacity_ = other.capacity_;
        length_ = other.length_;
        other.limbs_ = nullptr;
        other.capacity_ = 0;
        other.length_ = 0;
    }
    return *this;
}

void LimbBuffer::resize(std::size_t new_len) {
    if (new_len > capacity_) {
        std::uint64_t* bigger = new std::uint64_t[new_len]();
        if (length_ > 0) {
            std::copy(limbs_, limbs_ + length_, bigger);
        }
        delete[] limbs_;
        limbs_ = bigger;
        capacity_ = new_len;
    }
    if (new_len > length_) {
        std::fill(limbs_ + length_, limbs_ + new_len, std::uint64_t{0});
    }
    length_ = new_len;
}
