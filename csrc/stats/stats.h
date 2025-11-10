#pragma once

#include <atomic>
#include <memory>
#include <span>
#include <string_view>
#include <vector>

#include "absl/time/time.h"
#include "libs/lc0/src/trainingdata/trainingdata_v6.h"

class StatsCollector {
 public:
  virtual ~StatsCollector() = default;
  // Important! Must be thread-safe, called simultaneously from multiple
  // threads.
  virtual void ProcessChunk(
      std::span<const lczero::V6TrainingData> data_chunk) = 0;
  // Doesn't have to be thread-safe, called once after all chunks processed.
  virtual void Finalize(std::string_view run, absl::Time timestamp) = 0;
};

class StatsManager {
 public:
  StatsManager(std::string_view run, absl::Time timestamp);
  void RegisterCollector(std::unique_ptr<StatsCollector> collector);
  void ProcessChunk(std::span<const lczero::V6TrainingData> data_chunk);
  void Finalize();

 private:
  std::string run_;
  absl::Time timestamp_;
  std::vector<std::unique_ptr<StatsCollector>> collectors_;
  std::atomic<size_t> chunk_count_{0};
};