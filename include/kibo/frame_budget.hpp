#pragma once
#include <chrono>
#include <cstddef>

namespace kibo {
template <typename Key>
class FrameWorkCursor {
public:
    template <typename Collection>
    auto Next(Collection& collection) {
        auto it = started_ ? collection.upper_bound(last_) : collection.begin();
        if (it == collection.end()) it = collection.begin();
        if (it != collection.end()) {
            last_ = it->first;
            started_ = true;
        }
        return it;
    }

    void Reset() noexcept { started_ = false; }

private:
    Key last_{};
    bool started_{};
};

// Cooperative budget. A managed call already in progress cannot be preempted.
class FrameBudget {
public:
    explicit FrameBudget(std::size_t steps, std::chrono::microseconds time = std::chrono::microseconds{750})
        : remaining_(steps), deadline_(std::chrono::steady_clock::now() + time) {}
    bool Take() {
        if (!remaining_ || (started_ && std::chrono::steady_clock::now() >= deadline_)) return false;
        started_ = true;
        --remaining_;
        return true;
    }
private:
    std::size_t remaining_;
    std::chrono::steady_clock::time_point deadline_;
    bool started_{};
};

class FrameWorkRequest {
public:
    bool Start() noexcept {
        if (pending_) return false;
        pending_ = true;
        return true;
    }

    bool Finish(bool work_remains) noexcept {
        if (!pending_ || work_remains) return false;
        pending_ = false;
        return true;
    }

    void Cancel() noexcept { pending_ = false; }
    bool Pending() const noexcept { return pending_; }

private:
    bool pending_{};
};
}
