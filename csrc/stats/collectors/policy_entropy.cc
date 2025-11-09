#include "csrc/stats/collectors/policy_entropy.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <span>
#include <vector>

#include "absl/algorithm/container.h"
#include "absl/synchronization/mutex.h"
#include "csrc/pgsql.h"

PolicyEntropy::~PolicyEntropy() = default;

void PolicyEntropy::ProcessChunk(
    std::span<const lczero::V6TrainingData> data_chunk) {
  absl::MutexLock lock(&mutex_);

  for (const auto& data : data_chunk) {
    double entropy = 0.0;
    for (int i = 0; i < 1858; ++i) {
      const float p = data.probabilities[i];
      if (p > 0.0f) entropy -= p * std::log2(p);
    }
    raw_values_.push_back(entropy);
  }
}

void PolicyEntropy::Finalize(std::string_view run, absl::Time timestamp) {
  using lczero::training::PgCopyWriter;
  using lczero::training::PgValue;

  std::vector<double> values;
  {
    absl::MutexLock lock(&mutex_);
    values = std::move(raw_values_);
  }

  if (values.empty()) return;

  std::sort(values.begin(), values.end());

  const size_t total_count = values.size();

  // Build vector of percentile values.
  const std::array<int, 11> percentiles = {0,  1,  5,  10, 25, 50,
                                           75, 90, 95, 99, 100};
  std::vector<double> percentile_values;
  for (int p : percentiles) {
    if (p == 0)
      percentile_values.push_back(values.front());
    else if (p == 100)
      percentile_values.push_back(values.back());
    else {
      const size_t idx = (total_count * p + 99) / 100 - 1;
      percentile_values.push_back(values[idx]);
    }
  }

  // Fixed buckets: 0, then powers of sqrt(2) from 2^-8 to 2^3, then infinity.
  std::vector<double> buckets = {0.0};
  for (int i = -16; i <= 6; ++i) buckets.push_back(std::pow(2.0, i / 2.0));
  buckets.push_back(std::numeric_limits<double>::infinity());

  const std::array<std::string, 6> columns = {"timestamp",  "run",
                                              "le_value",   "le_count",
                                              "percentile", "only_percentile"};
  PgCopyWriter writer("policy_entropy", columns);

  size_t percentile_idx = 0;

  for (const double bucket : buckets) {
    // Output missed percentiles before this bucket.
    while (percentile_idx < percentile_values.size() &&
           percentile_values[percentile_idx] < bucket) {
      const size_t le_count =
          absl::c_upper_bound(values, percentile_values[percentile_idx]) -
          values.begin();
      writer.AddRow({PgValue(timestamp), run, percentile_values[percentile_idx],
                     le_count, percentiles[percentile_idx], true});
      ++percentile_idx;
    }

    const size_t le_count =
        absl::c_upper_bound(values, bucket) - values.begin();

    // Check if this bucket matches the next percentile.
    std::optional<int> percentile;
    if (percentile_idx < percentile_values.size() &&
        percentile_values[percentile_idx] == bucket) {
      percentile = percentiles[percentile_idx];
      ++percentile_idx;
    }

    writer.AddRow(
        {PgValue(timestamp), run, bucket, le_count, percentile, false});
  }

  // Output any remaining percentiles.
  while (percentile_idx < percentile_values.size()) {
    const size_t le_count =
        absl::c_upper_bound(values, percentile_values[percentile_idx]) -
        values.begin();
    writer.AddRow({PgValue(timestamp), run, percentile_values[percentile_idx],
                   le_count, percentiles[percentile_idx], true});
    ++percentile_idx;
  }
}
