#pragma once
#include <cassert>
#include <cstddef>
#include <cstdint>
#include <memory>
#include <new>


class Arena {
public:
  static constexpr size_t DEFAULT_SIZE = 4 * 1024 * 1024;

  explicit Arena(size_t capacity = DEFAULT_SIZE)
      : buf_(static_cast<uint8_t *>(
            ::operator new(capacity, std::align_val_t{64}))),
        capacity_(capacity), used_(0) {}

  ~Arena() { ::operator delete(buf_, std::align_val_t{64}); }

  Arena(const Arena &) = delete;
  Arena &operator=(const Arena &) = delete;

  template <typename T> [[nodiscard]] T *alloc(size_t count = 1) {
    constexpr size_t align = alignof(T);
    size_t offset = (used_ + align - 1) & ~(align - 1);
    size_t needed = offset + sizeof(T) * count;
    assert(needed <= capacity_ && "Arena overflow");
    used_ = needed;
    return reinterpret_cast<T *>(buf_ + offset);
  }

  void reset() noexcept { used_ = 0; }
  size_t used() const noexcept { return used_; }
  size_t capacity() const noexcept { return capacity_; }

private:
  uint8_t *buf_;
  size_t capacity_;
  size_t used_;
};
