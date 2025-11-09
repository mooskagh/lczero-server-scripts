#include "csrc/stats/stats.h"

#include <vector>

namespace {
std::vector<std::unique_ptr<StatsCollector>> collectors;
}

void StatsManager::RegisterCollector(
    std::unique_ptr<StatsCollector> collector) {
  collectors.push_back(std::move(collector));
}

void StatsManager::ProcessChunk(
    std::span<const lczero::V6TrainingData> data_chunk) {
  for (const auto& collector : collectors) {
    collector->ProcessChunk(data_chunk);
  }
}
