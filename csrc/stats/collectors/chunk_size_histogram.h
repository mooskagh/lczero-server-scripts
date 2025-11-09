#pragma once

#include <map>
#include <span>

#include "absl/synchronization/mutex.h"
#include "csrc/stats/stats.h"

class ChunkSizeHistogram : public StatsCollector {
 public:
  void ProcessChunk(
      std::span<const lczero::V6TrainingData> data_chunk) override;
  void Finalize(pqxx::connection& conn, std::string_view timestamp,
                std::string_view run) override;

  const std::map<size_t, size_t>& GetHistogram() const { return histogram_; }

 private:
  absl::Mutex mutex_;
  std::map<size_t, size_t> histogram_;
};
