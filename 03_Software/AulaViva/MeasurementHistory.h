#pragma once
#include "AppTypes.h"
#include "Config.h"

static_assert(HISTORY_CAPACITY > 0, "HISTORY_CAPACITY must be greater than zero");

class MeasurementHistory {
 public:
  MeasurementHistory() : next_(0), count_(0) {}
  void add(const MeasurementSnapshot& sample) {
    entries_[next_] = sample;
    next_ = (next_ + 1) % HISTORY_CAPACITY;
    if (count_ < HISTORY_CAPACITY) ++count_;
  }
  size_t size() const { return count_; }
  bool getRecent(size_t index, MeasurementSnapshot& out) const {
    if (index >= count_) return false;
    const size_t newest = (next_ + HISTORY_CAPACITY - 1) % HISTORY_CAPACITY;
    const size_t slot = (newest + HISTORY_CAPACITY - index) % HISTORY_CAPACITY;
    out = entries_[slot];
    return true;
  }
 private:
  MeasurementSnapshot entries_[HISTORY_CAPACITY];
  size_t next_;
  size_t count_;
};
