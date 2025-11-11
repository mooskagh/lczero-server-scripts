#pragma once

#include <span>
#include <vector>

#include "absl/synchronization/mutex.h"
#include "csrc/stats/stats.h"

class NodesPerMove : public StatsCollector {
 public:
  ~NodesPerMove() override;
  void ProcessChunk(
      std::span<const lczero::V6TrainingData> data_chunk) override;
  void Finalize(std::string_view run, absl::Time timestamp) override;

 private:
  absl::Mutex mutex_;
  std::vector<uint32_t> raw_values_;
};
