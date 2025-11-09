#include "csrc/stats/collectors/chunk_size.h"

#include <algorithm>
#include <array>
#include <iostream>
#include <numeric>
#include <string>
#include <vector>

#include "absl/synchronization/mutex.h"
#include "csrc/pgsql.h"

ChunkSize::~ChunkSize() = default;

void ChunkSize::ProcessChunk(
    std::span<const lczero::V6TrainingData> data_chunk) {
  absl::MutexLock lock(&mutex_);
  const size_t size = data_chunk.size();
  if (size >= histogram_.size()) histogram_.resize(size + 1);
  ++histogram_[size];
}

void ChunkSize::Finalize(std::string_view run, absl::Time timestamp) {
  using lczero::training::PgCopyWriter;
  using lczero::training::PgValue;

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

  const size_t max_size = std::min(histogram.size() - 1, size_t{450});
  const size_t total_count = cumulative.back();

  // Output PostgreSQL COPY commands.
  const std::array<std::string, 6> columns = {"timestamp",  "run",
                                              "le_value",   "le_count",
                                              "percentile", "only_percentile"};
  PgCopyWriter writer("chunk_size", columns);

  // Percentiles to track.
  const std::array<int, 11> percentiles = {0,  1,  5,  10, 25, 50,
                                           75, 90, 95, 99, 100};
  size_t next_percentile_idx = 0;

  for (size_t value = 0; value <= max_size; ++value) {
    const size_t cumulative_count = cumulative[value];

    // Check if we crossed the next percentile boundary.
    std::optional<int> percentile;
    if (next_percentile_idx < percentiles.size()) {
      const int p = percentiles[next_percentile_idx];
      const size_t target_count = (total_count * p + 99) / 100;
      if (cumulative_count >= target_count) {
        percentile = p;
        ++next_percentile_idx;
      }
    }

    writer.AddRow(
        {PgValue(timestamp), run, value, cumulative_count, percentile, false});
  }
}