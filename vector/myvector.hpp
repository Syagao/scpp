#pragma once

#include <cassert>
#include <cstddef>
#include <limits>
#include <memory>
#include <stdexcept>
#include <utility>

namespace scpp {

template <class T> class myvector {
public:
  using value_type = T;
  using size_type = std::size_t;

  myvector() noexcept = default;
  myvector(const myvector &other) : myvector() {
    reserve(other.size());

    for (const T &element : other) {
      push_back(element);
    }
  }
  myvector &operator=(const myvector &other) {
    if (this == &other) {
      return *this;
    }

    myvector copy(other);
    return *this = std::move(copy);
  }

  myvector(myvector &&other) noexcept
      : first_(std::exchange(other.first_, nullptr)),
        last_(std::exchange(other.last_, nullptr)),
        end_(std::exchange(other.end_, nullptr)) {}
  myvector &operator=(myvector &&other) noexcept {
    if (this == &other) {
      return *this;
    }
    myvector incoming(std::move(other));
    std::swap(first_, incoming.first_);
    std::swap(last_, incoming.last_);
    std::swap(end_, incoming.end_);
    return *this;
  }

  ~myvector() noexcept {
    clear();
    if (first_ != nullptr) {
      alloc_.deallocate(first_, capacity());
    }
  }
  T &operator[](size_type index) noexcept {
    assert(index < size());
    return first_[index];
  }
  const T &operator[](size_type index) const noexcept {
    assert(index < size());
    return first_[index];
  }
  T *begin() noexcept { return first_; }
  T *end() noexcept { return last_; }
  const T *begin() const noexcept { return first_; }
  const T *end() const noexcept { return last_; }

  [[nodiscard]] size_type size() const noexcept {
    if (first_ == nullptr) {
      return 0;
    }
    return static_cast<size_type>(last_ - first_);
  }
  [[nodiscard]] bool empty() const noexcept { return first_ == last_; }

  [[nodiscard]] size_type capacity() const noexcept {
    if (first_ == nullptr) {
      return 0;
    }
    return static_cast<size_type>(end_ - first_);
  }
  [[nodiscard]] size_type max_size() const noexcept {
    const size_type allocator_limit =
        std::allocator_traits<std::allocator<T>>::max_size(alloc_);
    const auto difference_limit =
        static_cast<size_type>((std::numeric_limits<std::ptrdiff_t>::max)());

    return allocator_limit < difference_limit ? allocator_limit
                                              : difference_limit;
  }

  void reserve(size_type new_capacity) {
    const size_type old_capacity = capacity();
    if (new_capacity <= old_capacity) {
      return;
    }
    if (new_capacity > max_size()) {
      throw std::length_error("myvector capacity exceeded");
    }

    T *new_first = alloc_.allocate(new_capacity);
    T *new_last = new_first;
    auto cleanup = [this, &new_last, new_capacity](T *first) noexcept {
      while (new_last != first) {
        std::destroy_at(--new_last);
      }
      alloc_.deallocate(first, new_capacity);
    };

    std::unique_ptr<T, decltype(cleanup)> pending(new_first, cleanup);

    for (T *current = first_; current != last_; ++current) {
      std::construct_at(new_last, std::move_if_noexcept(*current));
      ++new_last;
    }

    while (last_ != first_) {
      std::destroy_at(--last_);
    }
    if (first_ != nullptr) {
      alloc_.deallocate(first_, old_capacity);
    }
    first_ = pending.release();
    last_ = new_last;
    end_ = new_first + new_capacity;
  }

  template <class... Args> T &emplace_back(Args &&...args) {
    if (last_ != end_) {
      T *element = std::construct_at(last_, std::forward<Args>(args)...);
      ++last_;
      return *element;
    }
    const size_type old_size = size();
    const size_type max_capacity = max_size();
    if (old_size >= max_capacity) {
      throw std::length_error("myvector capacity exceeded");
    }
    const size_type growth = old_size / 2;
    const size_type geometric_capacity =
        growth > max_capacity - old_size ? max_capacity : old_size + growth;
    const size_type required_capacity = old_size + 1;
    const size_type new_capacity = geometric_capacity < required_capacity
                                       ? required_capacity
                                       : geometric_capacity;
    T *new_first = alloc_.allocate(new_capacity);
    T *new_element = new_first + old_size;
    T *new_last = new_first;
    bool appended = false;

    auto cleanup = [this, &new_last, &appended, new_element,
                    new_capacity](T *first) noexcept {
      while (new_last != first) {
        std::destroy_at(--new_last);
      }
      if (appended) {
        std::destroy_at(new_element);
      }
      alloc_.deallocate(first, new_capacity);
    };

    std::unique_ptr<T, decltype(cleanup)> pending(new_first, cleanup);

    // 先构造追加元素，支持 v.push_back(v[0]) 恰好触发扩容。
    std::construct_at(new_element, std::forward<Args>(args)...);
    appended = true;

    for (T *current = first_; current != last_; ++current) {
      std::construct_at(new_last, std::move_if_noexcept(*current));
      ++new_last;
    }
    while (last_ != first_) {
      std::destroy_at(--last_);
    }
    if (first_ != nullptr) {
      alloc_.deallocate(first_, old_size);
    }

    first_ = pending.release();
    last_ = new_element + 1;
    end_ = new_first + new_capacity;
    return *new_element;
  }

  void push_back(const T &value) { emplace_back(value); }

  void push_back(T &&value) { emplace_back(std::move(value)); }

  void pop_back() noexcept {
    assert(!empty());
    --last_;
    std::destroy_at(last_);
  }
  void clear() noexcept {
    while (!empty()) {
      pop_back();
    }
  }
  T &at(size_type index) {
    if (index >= size()) {
      throw std::out_of_range("myvector index out of range");
    }
    return first_[index];
  }

  const T &at(size_type index) const {
    if (index >= size()) {
      throw std::out_of_range("myvector index out of range");
    }
    return first_[index];
  }

  T &front() noexcept {
    assert(!empty());
    return *first_;
  }

  const T &front() const noexcept {
    assert(!empty());
    return *first_;
  }

  T &back() noexcept {
    assert(!empty());
    return *(last_ - 1);
  }

  const T &back() const noexcept {
    assert(!empty());
    return *(last_ - 1);
  }
  T *erase(const T *pos) {
    assert(pos >= first_ && pos < last_);

    T *current = first_ + (pos - first_);
    T *result = current;

    while (current + 1 != last_) {
      *current = std::move(*(current + 1));
      ++current;
    }

    pop_back();
    return result;
  }

private:
  std::allocator<T> alloc_;
  T *first_ = nullptr;
  T *last_ = nullptr;
  T *end_ = nullptr;
};

} // namespace scpp
