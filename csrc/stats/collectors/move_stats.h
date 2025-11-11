#pragma once

#include <array>
#include <atomic>
#include <span>

#include "csrc/stats/stats.h"

class MoveStats : public StatsCollector {
 public:
  ~MoveStats() override;
  void ProcessChunk(
      std::span<const lczero::V6TrainingData> data_chunk) override;
  void Finalize(std::string_view run, absl::Time timestamp) override;

 private:
  std::array<std::atomic<uint64_t>, 1858> move_counts_{};
};
