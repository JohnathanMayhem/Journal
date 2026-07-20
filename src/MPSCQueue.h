#pragma once

#include <atomic>
#include <vector>
#include <cstddef>
#include <type_traits>
#include <utility>
#include <mutex>
#include <condition_variable>

template <class T>
class MPSCBoundedQueue {
private:
    struct Cell {
        std::atomic<size_t> sequence;
        T data;

        Cell() = default;
    };
    static constexpr size_t kHardwareInterferenceSize = 64;
    using DiffT = std::make_signed_t<size_t>;

    size_t size_;
    const size_t mask_;
    std::vector<Cell> buffer_;

    alignas(kHardwareInterferenceSize) std::atomic<size_t> enqueue_pos_;
    alignas(kHardwareInterferenceSize) size_t dequeue_pos_;

    std::mutex mutex_;
    std::condition_variable cv_not_full_;
    std::atomic<size_t> num_waiters_{0};

public:
    explicit MPSCBoundedQueue(size_t size)
        : mask_{size - 1}, buffer_(size), enqueue_pos_{0}, dequeue_pos_{0} {
        if (size & (size-1) == 0) {
            size_ = size;
        } else {
            size--;
            size |= size >> 1;
            size |= size >> 2;
            size |= size >> 4;
            size |= size >> 8;
            size |= size >> 16;
            size |= size >> 32;
            size_ = size + 1;
        }
        for (size_t i = 0; i < size_; ++i) {
            buffer_[i].sequence.store(i, std::memory_order_relaxed);
        }
    }

    void Enqueue(const T& value) {
        if (TryEnqueue(value)) {
            return;
        }

        std::unique_lock<std::mutex> lock(mutex_);
        num_waiters_.fetch_add(1, std::memory_order_relaxed);

        while (true) {
            if (TryEnqueue(value)) {
                num_waiters_.fetch_sub(1, std::memory_order_relaxed);
                return;
            }
            cv_not_full_.wait(lock);
        }
    }

    void Enqueue(const T&& value) {
        if (TryEnqueue(value)) {
            return;
        }

        std::unique_lock<std::mutex> lock(mutex_);
        num_waiters_.fetch_add(1, std::memory_order_relaxed);

        while (true) {
            if (TryEnqueue(value)) {
                num_waiters_.fetch_sub(1, std::memory_order_relaxed);
                return;
            }
            cv_not_full_.wait(lock);
        }
    }

    bool TryEnqueue(const T&& value) {
        size_t pos = enqueue_pos_.load(std::memory_order_relaxed);
        Cell* cell = nullptr;

        while (true) {
            cell = &buffer_[pos & mask_];
            size_t seq = cell->sequence.load(std::memory_order_acquire);
            DiffT dif = static_cast<DiffT>(seq - pos);

            if (dif == 0) {
                if (enqueue_pos_.compare_exchange_weak(pos, pos + 1, std::memory_order_relaxed)) {
                    break;
                }
            } else {
                if (dif < 0) {
                    return false;
                } else {
                    pos = enqueue_pos_.load(std::memory_order_relaxed);
                }
            }
        }
        cell->data = std::move(value);
        cell->sequence.store(pos + 1, std::memory_order_release);
        return true;
    }

    bool TryEnqueue(const T& value) {
        size_t pos = enqueue_pos_.load(std::memory_order_relaxed);
        Cell* cell = nullptr;

        while (true) {
            cell = &buffer_[pos & mask_];
            size_t seq = cell->sequence.load(std::memory_order_acquire);
            DiffT dif = static_cast<DiffT>(seq - pos);

            if (dif == 0) {
                if (enqueue_pos_.compare_exchange_weak(pos, pos + 1, std::memory_order_relaxed)) {
                    break;
                }
            } else {
                if (dif < 0) {
                    return false;
                } else {
                    pos = enqueue_pos_.load(std::memory_order_relaxed);
                }
            }
        }
        cell->data = value;
        cell->sequence.store(pos + 1, std::memory_order_release);
        return true;
    }

    bool Dequeue(T& data) {
        if (TryDequeue(data)) {
            if (num_waiters_.load(std::memory_order_relaxed) > 0) {
                std::lock_guard<std::mutex> lock(mutex_);
                cv_not_full_.notify_one();
            }
            return true;
        }
        return false;
    }

    bool TryDequeue(T& data) {
        size_t pos = dequeue_pos_;
        Cell* cell = &buffer_[pos & mask_];
        size_t seq = cell->sequence.load(std::memory_order_acquire);
        DiffT dif = static_cast<DiffT>(seq - (pos + 1));

        if (dif == 0) {
            dequeue_pos_ = pos + 1;
            data = std::move(cell->data);
            cell->sequence.store(pos + mask_ + 1, std::memory_order_release);
            return true;
        }
        return false;
    }
};