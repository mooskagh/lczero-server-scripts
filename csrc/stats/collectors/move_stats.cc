#include "csrc/stats/collectors/move_stats.h"

#include <array>
#include <atomic>
#include <numeric>

#include "csrc/pgsql.h"

MoveStats::~MoveStats() = default;

void MoveStats::ProcessChunk(
    std::span<const lczero::V6TrainingData> data_chunk) {
  for (const auto& position : data_chunk) {
    // Skip if any of planes[13]..planes[25] is non-zero.
    bool skip = false;
    for (int i = 13; i <= 25; ++i) {
      if (position.planes[i] != 0) {
        skip = true;
        break;
      }
    }
    if (skip) continue;

    // Increment counter for the played move.
    move_counts_[position.played_idx].fetch_add(1, std::memory_order_relaxed);
  }
}

void MoveStats::Finalize(std::string_view run, absl::Time timestamp) {
  using lczero::training::PgCopyWriter;
  using lczero::training::PgValue;

  // Calculate total count.
  uint64_t total_count = 0;
  for (const auto& count : move_counts_) {
    total_count += count.load(std::memory_order_relaxed);
  }

  if (total_count == 0) return;

  // Output PostgreSQL COPY commands.
  const std::array<std::string, 6> columns = {"time",     "run",   "position",
                                              "move_idx", "count", "frequency"};
  PgCopyWriter writer("move_stats", columns);

  for (size_t move_idx = 0; move_idx < move_counts_.size(); ++move_idx) {
    const uint64_t count =
        move_counts_[move_idx].load(std::memory_order_relaxed);
    if (count > 0) {
      const double frequency = static_cast<double>(count) / total_count;
      writer.AddRow({PgValue(timestamp), run, 0, move_idx, count, frequency});
    }
  }
}
