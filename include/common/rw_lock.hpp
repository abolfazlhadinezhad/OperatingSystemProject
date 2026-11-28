#pragma once
#include "common/logger.hpp"
#include <shared_mutex>
#include <string>
namespace library {
// SharedLockable wrapper: the actual exclusion is std::shared_mutex, with observable events.
class RWLock {
    std::shared_mutex mutex_;
    std::string table_;
public:
    explicit RWLock(std::string table) : table_(std::move(table)) {}
    void lock() {
        if (!mutex_.try_lock()) { log_event(table_, "WRITE_LOCK_CONTENDED"); mutex_.lock(); }
        try { log_event(table_, "WRITE_LOCK_ACQUIRED"); } catch (...) { mutex_.unlock(); throw; }
    }
    void unlock() noexcept { mutex_.unlock(); try { log_event(table_, "WRITE_LOCK_RELEASED"); } catch (...) {} }
    void lock_shared() {
        if (!mutex_.try_lock_shared()) { log_event(table_, "READ_LOCK_CONTENDED"); mutex_.lock_shared(); }
        try { log_event(table_, "READ_LOCK_ACQUIRED"); } catch (...) { mutex_.unlock_shared(); throw; }
    }
    void unlock_shared() noexcept { mutex_.unlock_shared(); try { log_event(table_, "READ_LOCK_RELEASED"); } catch (...) {} }
};
}
