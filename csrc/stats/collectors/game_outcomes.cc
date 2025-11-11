#include "stats/collectors/game_outcomes.h"

#include "pgsql.h"

void GameOutcomes::ProcessChunk(
    std::span<const lczero::V6TrainingData> data_chunk) {
  if (data_chunk.empty()) return;
  const auto& position = data_chunk[0];
  if (position.result_d > 0.5f) {
    draw_.fetch_add(1, std::memory_order_relaxed);
  } else if (position.result_q > 0.0f) {
    white_.fetch_add(1, std::memory_order_relaxed);
  } else {
    black_.fetch_add(1, std::memory_order_relaxed);
  }
}

void GameOutcomes::Finalize(std::string_view run, absl::Time timestamp) {
  using lczero::training::PgCopyWriter;
  using lczero::training::PgValue;
  const std::array<std::string, 5> columns = {"time", "run", "white", "draw",
                                              "black"};
  PgCopyWriter writer("game_outcomes", columns);
  writer.AddRow(
      {PgValue(timestamp), run, white_.load(), draw_.load(), black_.load()});
}
