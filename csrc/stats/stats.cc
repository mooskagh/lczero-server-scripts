#include "csrc/stats/stats.h"

#include <utility>
#include <vector>

StatsManager::StatsManager(std::string_view run, std::string_view timestamp)
    : run_(run), timestamp_(timestamp) {}

void StatsManager::RegisterCollector(
    std::unique_ptr<StatsCollector> collector) {
  collectors_.push_back(std::move(collector));
}

void StatsManager::ProcessChunk(
    std::span<const lczero::V6TrainingData> data_chunk) {
  for (const auto& collector : collectors_) {
    collector->ProcessChunk(data_chunk);
  }
}