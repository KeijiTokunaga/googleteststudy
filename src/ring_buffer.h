#pragma once

#include <cstddef>
#include <stdexcept>
#include <vector>

namespace tutorial {

// 型パラメータ化テスト (TYPED_TEST) の題材用ジェネリッククラス
template <typename T>
class RingBuffer {
 public:
  explicit RingBuffer(std::size_t capacity) : buffer_(capacity), capacity_(capacity) {
    if (capacity == 0) {
      throw std::invalid_argument("Capacity must be greater than zero");
    }
  }

  void Push(const T& value) {
    buffer_[tail_] = value;
    tail_ = (tail_ + 1) % capacity_;
    if (size_ == capacity_) {
      // 容量を超えたら最古の要素を上書きする
      head_ = (head_ + 1) % capacity_;
    } else {
      ++size_;
    }
  }

  T Pop() {
    if (Empty()) {
      throw std::out_of_range("RingBuffer is empty");
    }
    T value = buffer_[head_];
    head_ = (head_ + 1) % capacity_;
    --size_;
    return value;
  }

  std::size_t Size() const { return size_; }
  std::size_t Capacity() const { return capacity_; }
  bool Empty() const { return size_ == 0; }
  bool Full() const { return size_ == capacity_; }

 private:
  std::vector<T> buffer_;
  std::size_t capacity_ = 0;
  std::size_t head_ = 0;
  std::size_t tail_ = 0;
  std::size_t size_ = 0;
};

}  // namespace tutorial
