#include "csrc/stats/collectors/chunk_size_histogram.h"

#include "absl/synchronization/mutex.h"

void ChunkSizeHistogram::ProcessChunk(
    std::span<const lczero::V6TrainingData> data_chunk) {
  absl::MutexLock lock(&mutex_);
  ++histogram_[data_chunk.size()];
}

void ChunkSizeHistogram::Finalize(pqxx::connection&, std::string_view,
                                  std::string_view) {
  // Placeholder: will be implemented later.
}
