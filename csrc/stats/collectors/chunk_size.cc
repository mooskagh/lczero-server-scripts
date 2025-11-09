#include "csrc/stats/collectors/chunk_size.h"

#include <array>
#include <iostream>
#include <map>
#include <numeric>
#include <string>
#include <vector>

#include "absl/algorithm/container.h"
#include "absl/synchronization/mutex.h"

ChunkSize::~ChunkSize() = default;

void ChunkSize::ProcessChunk(
    std::span<const lczero::V6TrainingData> data_chunk) {
  absl::MutexLock lock(&mutex_);
  const size_t size = data_chunk.size();
  if (size >= histogram_.size()) histogram_.resize(size + 1);
  ++histogram_[size];
}

void ChunkSize::Finalize() {
  // Copy histogram data.
  std::vector<size_t> histogram;
  {
    absl::MutexLock lock(&mutex_);
    histogram = histogram_;
  }

  if (histogram.empty()) return;

  // Build cumulative counts using partial_sum.
  std::vector<size_t> cumulative(histogram.size());
  std::partial_sum(histogram.begin(), histogram.end(), cumulative.begin());

  const size_t max_size = histogram.size() - 1;
  const size_t total_count = cumulative.back();

  // Compute percentile boundaries.
  const std::array<int, 11> percentiles = {0,  1,  5,  10, 25, 50,
                                           75, 90, 95, 99, 100};
  std::map<size_t, int> value_to_percentile;
  for (int p : percentiles) {
    const size_t target_count = (total_count * p + 99) / 100;
    for (size_t value = 0; value <= max_size; ++value) {
      if (cumulative[value] >= target_count) {
        // Mark this value with this percentile if not already marked.
        if (value_to_percentile.find(value) == value_to_percentile.end())
          value_to_percentile[value] = p;
        break;
      }
    }
  }
}