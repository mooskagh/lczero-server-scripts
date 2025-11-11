#pragma once

#include <atomic>

#include "stats/stats.h"

class GameOutcomes : public StatsCollector {
 public:
  void ProcessChunk(
      std::span<const lczero::V6TrainingData> data_chunk) override;
  void Finalize(std::string_view run, absl::Time timestamp) override;

 private:
  std::atomic<uint64_t> white_{0};
  std::atomic<uint64_t> draw_{0};
  std::atomic<uint64_t> black_{0};
};
