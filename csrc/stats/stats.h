#pragma once

#include <memory>
#include <span>
#include <string_view>

#include "libs/lc0/src/trainingdata/trainingdata_v6.h"

namespace pqxx {
class connection;
}

class StatsCollector {
 public:
  virtual ~StatsCollector() = default;
  // Important! Must be thread-safe, called simultaneously from multiple
  // threads.
  virtual void ProcessChunk(
      std::span<const lczero::V6TrainingData> data_chunk) = 0;
  virtual void Finalize(pqxx::connection& conn, std::string_view timestamp,
                        std::string_view run) = 0;
};

class StatsManager {
 public:
  StatsManager(std::unique_ptr<pqxx::connection> conn, std::string_view run,
               std::string_view timestamp);
  void RegisterCollector(std::unique_ptr<StatsCollector> collector);
  void ProcessChunk(std::span<const lczero::V6TrainingData> data_chunk);
  void Finalize();

 private:
  std::unique_ptr<pqxx::connection> conn_;
  std::string run_;
  std::string timestamp_;
};