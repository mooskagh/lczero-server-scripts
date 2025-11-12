#include "csrc/stats/collectors/percentile_metrics.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <span>
#include <vector>

#include "absl/synchronization/mutex.h"
#include "csrc/pgsql.h"

const std::array<PercentileMetrics::MetricDef, PercentileMetrics::kNumMetrics>
    PercentileMetrics::kMetrics = {{
        {"root_q", [](const auto& d) { return d.root_q; }},
        {"best_q", [](const auto& d) { return d.best_q; }},
        {"orig_q", [](const auto& d) { return d.orig_q; }},
        {"played_q", [](const auto& d) { return d.played_q; }},
        {"root_d", [](const auto& d) { return d.root_d; }},
        {"best_d", [](const auto& d) { return d.best_d; }},
        {"orig_d", [](const auto& d) { return d.orig_d; }},
        {"played_d", [](const auto& d) { return d.played_d; }},
        {"root_m", [](const auto& d) { return d.root_m; }},
        {"best_m", [](const auto& d) { return d.best_m; }},
        {"orig_m", [](const auto& d) { return d.orig_m; }},
        {"played_m", [](const auto& d) { return d.played_m; }},
        {"policy_kld", [](const auto& d) { return d.policy_kld; }},
        {"q_diff", [](const auto& d) { return d.best_q - d.orig_q; }},
        {"q_adiff",
         [](const auto& d) { return std::abs(d.best_q - d.orig_q); }},
        {"q_pdiff", [](const auto& d) { return d.best_q - d.played_q; }},
        {"d_diff", [](const auto& d) { return d.best_d - d.orig_d; }},
        {"d_adiff",
         [](const auto& d) { return std::abs(d.best_d - d.orig_d); }},
        {"d_pdiff", [](const auto& d) { return d.best_d - d.played_d; }},
        {"m_diff", [](const auto& d) { return d.best_m - d.orig_m; }},
        {"m_adiff",
         [](const auto& d) { return std::abs(d.best_m - d.orig_m); }},
        {"m_pdiff", [](const auto& d) { return d.best_m - d.played_m; }},
        {"root_aq", [](const auto& d) { return std::abs(d.root_q); }},
        {"best_aq", [](const auto& d) { return std::abs(d.best_q); }},
        {"orig_aq", [](const auto& d) { return std::abs(d.orig_q); }},
        {"played_aq", [](const auto& d) { return std::abs(d.played_q); }},
    }};

PercentileMetrics::PercentileMetrics() = default;

PercentileMetrics::~PercentileMetrics() = default;

void PercentileMetrics::ProcessChunk(
    std::span<const lczero::V6TrainingData> data_chunk) {
  absl::MutexLock lock(&mutex_);

  for (const auto& data : data_chunk) {
    for (size_t i = 0; i < kNumMetrics; ++i) {
      const float value = kMetrics[i].extractor(data);
      if (!std::isnan(value)) raw_values_[i].push_back(value);
    }
  }
}

void PercentileMetrics::Finalize(std::string_view run, absl::Time timestamp) {
  using lczero::training::PgCopyWriter;
  using lczero::training::PgValue;

  const std::array<int, 11> percentiles = {0,  1,  5,  10, 25, 50,
                                           75, 90, 95, 99, 100};

  const std::array<std::string, 5> columns = {"time", "run", "metric",
                                              "percentile", "value"};
  PgCopyWriter writer("percentile_metrics", columns);

  for (size_t i = 0; i < kNumMetrics; ++i) {
    auto& values = raw_values_[i];
    if (values.empty()) continue;

    std::sort(values.begin(), values.end());

    const size_t total_count = values.size();

    for (int p : percentiles) {
      float value;
      if (p == 0)
        value = values.front();
      else if (p == 100)
        value = values.back();
      else {
        const size_t idx = (total_count * p + 99) / 100 - 1;
        value = values[idx];
      }
      writer.AddRow({PgValue(timestamp), PgValue(run),
                     PgValue(kMetrics[i].name), p, value});
    }
  }
}
