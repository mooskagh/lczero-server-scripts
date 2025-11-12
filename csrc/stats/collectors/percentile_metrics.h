#pragma once

#include <array>
#include <functional>
#include <span>
#include <string>
#include <vector>

#include "absl/synchronization/mutex.h"
#include "csrc/stats/stats.h"

class PercentileMetrics : public StatsCollector {
 public:
  PercentileMetrics();
  ~PercentileMetrics() override;
  void ProcessChunk(
      std::span<const lczero::V6TrainingData> data_chunk) override;
  void Finalize(std::string_view run, absl::Time timestamp) override;

 private:
  struct MetricDef {
    std::string name;
    std::function<float(const lczero::V6TrainingData&)> extractor;
  };

  static constexpr size_t kNumMetrics = 26;
  static const std::array<MetricDef, kNumMetrics> kMetrics;

  absl::Mutex mutex_;
  std::array<std::vector<float>, kNumMetrics> raw_values_;
};
