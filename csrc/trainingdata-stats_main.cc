#include <absl/flags/flag.h>
#include <absl/flags/parse.h>
#include <absl/log/globals.h>
#include <absl/log/initialize.h>
#include <absl/log/log.h>
#include <absl/strings/str_cat.h>

#include <cstdlib>
#include <filesystem>
#include <optional>
#include <regex>
#include <string_view>
#include <thread>

#include "csrc/reading/process_file.h"
#include "csrc/reading/tar_reader.h"
#include "csrc/stats/collectors/chunk_size.h"
#include "csrc/stats/stats.h"

ABSL_FLAG(std::string, input_tar, "", "Path to input tar file");
ABSL_FLAG(int, threads, 0,
          "Number of threads (0 = hardware concurrency default)");
ABSL_FLAG(std::string, run, "", "Training run identifier (required)");
ABSL_FLAG(std::string, timestamp, "",
          "Timestamp in ISO format (extracted from tar filename if not "
          "provided)");

namespace {
std::optional<std::string> ExtractAndFormatTimestamp(
    std::string_view input_tar) {
  std::string filename = std::filesystem::path(input_tar).filename();
  std::regex timestamp_regex(R"((\d{8}-\d{4}))");
  std::smatch match;
  if (std::regex_search(filename, match, timestamp_regex)) {
    std::string extracted_ts = match[1].str();
    LOG(INFO) << "Extracted timestamp from filename: " << extracted_ts;
    // Reformat timestamp from YYYYMMDD-HHMI to YYYY-MM-DD HH:MI:00
    std::string formatted_timestamp =
        extracted_ts.substr(0, 4) + "-" + extracted_ts.substr(4, 2) + "-" +
        extracted_ts.substr(6, 2) + " " + extracted_ts.substr(9, 2) + ":" +
        extracted_ts.substr(11, 2) + ":00";
    LOG(INFO) << "Reformatted timestamp: " << formatted_timestamp;
    return formatted_timestamp;
  }
  return std::nullopt;
}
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

  std::string run = absl::GetFlag(FLAGS_run);
  if (run.empty()) {
    LOG(ERROR) << "Required flag --run not provided";
    return EXIT_FAILURE;
  }

  std::string timestamp = absl::GetFlag(FLAGS_timestamp);
  if (timestamp.empty()) {
    auto formatted_timestamp = ExtractAndFormatTimestamp(input_tar);
    if (formatted_timestamp) {
      timestamp = *formatted_timestamp;
    } else {
      LOG(ERROR) << "Timestamp not provided and could not be extracted from "
                    "tar filename";
      return EXIT_FAILURE;
    }
  }

  int num_threads = absl::GetFlag(FLAGS_threads);
  if (num_threads <= 0) num_threads = std::thread::hardware_concurrency();

  LOG(INFO) << "Processing tar file: " << input_tar << " with " << num_threads
            << " threads";

  try {
    StatsManager stats_manager(run, timestamp);
    stats_manager.RegisterCollector(std::make_unique<ChunkSize>());

    lczero::TarReader reader(input_tar, num_threads);
    reader.Process([&stats_manager](std::string_view tar_filename,
                                    std::string filepath, long offset,
                                    size_t length) {
      auto result = lczero::ProcessFile(tar_filename, filepath, offset, length);
      if (result.has_value()) stats_manager.ProcessChunk(result.value());
    });
    LOG(INFO) << "Processing complete";
  } catch (const std::exception& e) {
    LOG(ERROR) << "Error: " << e.what();
    return EXIT_FAILURE;
  }

  return EXIT_SUCCESS;
}