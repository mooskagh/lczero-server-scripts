#pragma once

#include <memory>
#include <span>

#include "libs/lc0/src/trainingdata/trainingdata_v6.h"

class StatsCollector {
 public:
  virtual ~StatsCollector() = default;
  virtual void ProcessChunk(
      std::span<const lczero::V6TrainingData> data_chunk) = 0;
};

class StatsManager {
 public:
  void RegisterCollector(std::unique_ptr<StatsCollector> collector);
  void ProcessChunk(std::span<const lczero::V6TrainingData> data_chunk);
};