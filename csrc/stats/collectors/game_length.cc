#include "csrc/stats/collectors/game_length.h"

#include <algorithm>
#include <array>
#include <span>
#include <vector>

#include "absl/synchronization/mutex.h"
#include "csrc/pgsql.h"

GameLength::~GameLength() = default;

void GameLength::ProcessChunk(
    std::span<const lczero::V6TrainingData> data_chunk) {
  absl::MutexLock lock(&mutex_);
  raw_values_.push_back(data_chunk.size());
}

void GameLength::Finalize(std::string_view run, absl::Time timestamp) {
  using lczero::training::PgCopyWriter;
  using lczero::training::PgValue;

  std::vector<uint32_t> values;
  {
    absl::MutexLock lock(&mutex_);
    values = std::move(raw_values_);
  }

  if (values.empty()) return;

  std::sort(values.begin(), values.end());

  const size_t total_count = values.size();

  const std::array<int, 11> percentiles = {0,  1,  5,  10, 25, 50,
                                           75, 90, 95, 99, 100};

  const std::array<std::string, 4> columns = {"time", "run", "percentile",
                                              "value"};
  PgCopyWriter writer("game_length", columns);

  for (int p : percentiles) {
    uint32_t value;
    if (p == 0)
      value = values.front();
    else if (p == 100)
      value = values.back();
    else {
      const size_t idx = (total_count * p + 99) / 100 - 1;
      value = values[idx];
    }
    writer.AddRow({PgValue(timestamp), run, p, static_cast<int>(value)});
  }
}
