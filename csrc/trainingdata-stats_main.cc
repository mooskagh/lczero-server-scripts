#include <absl/flags/flag.h>
#include <absl/flags/parse.h>
#include <absl/log/globals.h>
#include <absl/log/initialize.h>
#include <absl/log/log.h>

#include <cstdlib>
#include <thread>

#include "csrc/reading/process_file.h"
#include "csrc/reading/tar_reader.h"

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

  try {
    lczero::TarReader reader(input_tar, num_threads);
    reader.Process(lczero::ProcessFile);
    LOG(INFO) << "Processing complete";
  } catch (const std::exception& e) {
    LOG(ERROR) << "Error processing tar file: " << e.what();
    return EXIT_FAILURE;
  }

  return EXIT_SUCCESS;
}
