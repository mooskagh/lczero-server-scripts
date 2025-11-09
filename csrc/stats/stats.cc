#include "csrc/stats/stats.h"

#include <pqxx/connection>
#include <utility>
#include <vector>

namespace {
std::vector<std::unique_ptr<StatsCollector>> collectors;
}

StatsManager::StatsManager(std::unique_ptr<pqxx::connection> conn,
                           std::string_view run, std::string_view timestamp)
    : conn_(std::move(conn)), run_(run), timestamp_(timestamp) {}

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

void StatsManager::Finalize() {
  for (const auto& collector : collectors) {
    collector->Finalize(*conn_, timestamp_, run_);
  }
}
