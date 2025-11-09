#include <absl/flags/flag.h>
#include <absl/flags/parse.h>
#include <absl/log/globals.h>
#include <absl/log/initialize.h>
#include <absl/log/log.h>

#include <cstdlib>
#include <thread>

#include "csrc/reading/process_file.h"
#include "csrc/reading/tar_reader.h"
#include "csrc/stats/collectors/chunk_size_histogram.h"
#include "csrc/stats/stats.h"

ABSL_FLAG(std::string, input_tar, "", "Path to input tar file");
ABSL_FLAG(int, threads, 0,
          "Number of threads (0 = hardware concurrency default)");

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
  if (num_threads <= 0) {
    num_threads = std::thread::hardware_concurrency();
  }

  LOG(INFO) << "Processing tar file: " << input_tar << " with " << num_threads
            << " threads";

  StatsManager stats_manager;
  stats_manager.RegisterCollector(std::make_unique<ChunkSizeHistogram>());

  try {
    lczero::TarReader reader(input_tar, num_threads);
    reader.Process([&stats_manager](std::string_view tar_filename,
                                    std::string filepath, long offset,
                                    size_t length) {
      auto result = lczero::ProcessFile(tar_filename, filepath, offset, length);
      if (result.has_value()) stats_manager.ProcessChunk(result.value());
    });
    LOG(INFO) << "Processing complete";
  } catch (const std::exception& e) {
    LOG(ERROR) << "Error processing tar file: " << e.what();
    return EXIT_FAILURE;
  }

  return EXIT_SUCCESS;
}
