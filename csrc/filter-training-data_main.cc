#include <absl/flags/flag.h>
#include <absl/flags/parse.h>
#include <absl/log/globals.h>
#include <absl/log/initialize.h>
#include <absl/log/log.h>
#include <absl/synchronization/mutex.h>

#include <atomic>
#include <cstdlib>
#include <thread>

#include "csrc/reading/process_file.h"
#include "csrc/reading/tar_reader.h"
#include "csrc/utils/training_data_printer.h"
#include "trainingdata/trainingdata_v6.h"

ABSL_FLAG(std::string, input_tar, "", "Path to input tar file");
ABSL_FLAG(int, threads, 0,
          "Number of threads (0 = hardware concurrency default)");

namespace {
// Predicate to check if a training data entry matches filter criteria.
// TODO: Replace this with actual filtering logic.
bool MatchesPredicate(const lczero::V6TrainingData& entry) {
  return entry.best_q - entry.played_q < -1.9f;
}

std::atomic<bool> g_found{false};
absl::Mutex g_output_mutex;
}  // namespace

int main(int argc, char* argv[]) {
  absl::InitializeLog();
  absl::SetStderrThreshold(absl::LogSeverityAtLeast::kInfo);
  absl::ParseCommandLine(argc, argv);

  std::string input_tar = absl::GetFlag(FLAGS_input_tar);
  if (input_tar.empty()) {
    LOG(ERROR) << "Required flag --input_tar not provided";
    return EXIT_FAILURE;
  }

  int num_threads = absl::GetFlag(FLAGS_threads);
  if (num_threads <= 0) num_threads = std::thread::hardware_concurrency();

  LOG(INFO) << "Filtering tar file: " << input_tar << " with " << num_threads
            << " threads";

  try {
    lczero::TarReader reader(input_tar, num_threads);
    reader.Process([](std::string_view tar_filename, std::string filepath,
                      long offset, size_t length) {
      if (g_found.load(std::memory_order_relaxed)) return;

      auto result = lczero::ProcessFile(tar_filename, filepath, offset, length);
      if (!result.has_value()) return;

      const auto& chunk = result.value();
      for (size_t i = 0; i < chunk.size(); ++i) {
        if (MatchesPredicate(chunk[i])) {
          g_found.store(true, std::memory_order_relaxed);

          absl::MutexLock lock(&g_output_mutex);
          LOG(INFO) << "Match found in " << filepath << " at entry " << i;
          lczero::training::PrintTrainingDataEntry(
              chunk[i], "Matching Training Data Entry", 10, 8);
        }
      }
    });
    LOG(INFO) << "Processing complete";
  } catch (const std::exception& e) {
    LOG(ERROR) << "Error: " << e.what();
    return EXIT_FAILURE;
  }

  return EXIT_SUCCESS;
}
