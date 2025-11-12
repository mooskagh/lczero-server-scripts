#include <absl/flags/flag.h>
#include <absl/flags/parse.h>
#include <absl/log/globals.h>
#include <absl/log/initialize.h>
#include <absl/log/log.h>
#include <absl/strings/str_cat.h>
#include <absl/strings/str_format.h>
#include <absl/time/time.h>

#include <cstdlib>
#include <filesystem>
#include <optional>
#include <regex>
#include <string_view>
#include <thread>

#include "csrc/reading/process_file.h"
#include "csrc/reading/tar_reader.h"
#include "csrc/stats/collectors/game_length.h"
#include "csrc/stats/collectors/game_outcomes.h"
#include "csrc/stats/collectors/legal_moves.h"
#include "csrc/stats/collectors/move_stats.h"
#include "csrc/stats/collectors/nodes_per_move.h"
#include "csrc/stats/collectors/percentile_metrics.h"
#include "csrc/stats/collectors/policy_entropy.h"
#include "csrc/stats/stats.h"

ABSL_FLAG(std::string, input_tar, "", "Path to input tar file");
ABSL_FLAG(int, threads, 0,
          "Number of threads (0 = hardware concurrency default)");
ABSL_FLAG(std::string, run, "", "Training run identifier (required)");
ABSL_FLAG(std::string, timestamp, "",
          "Timestamp in ISO format (extracted from tar filename if not "
          "provided)");

namespace {
std::optional<absl::Time> ParseTimestampString(std::string_view ts) {
  if (ts.size() != 13 || ts[8] != '-') return std::nullopt;
  int year = std::stoi(std::string(ts.substr(0, 4)));
  int month = std::stoi(std::string(ts.substr(4, 2)));
  int day = std::stoi(std::string(ts.substr(6, 2)));
  int hour = std::stoi(std::string(ts.substr(9, 2)));
  int minute = std::stoi(std::string(ts.substr(11, 2)));
  absl::CivilSecond cs(year, month, day, hour, minute, 0);
  return absl::FromCivil(cs, absl::UTCTimeZone());
}

std::optional<absl::Time> ExtractAndParseTimestamp(std::string_view input_tar) {
  std::string filename = std::filesystem::path(input_tar).filename();
  std::regex timestamp_regex(R"((\d{8}-\d{4}))");
  std::smatch match;
  if (std::regex_search(filename, match, timestamp_regex)) {
    std::string extracted_ts = match[1].str();
    LOG(INFO) << "Extracted timestamp from filename: " << extracted_ts;
    auto timestamp = ParseTimestampString(extracted_ts);
    if (timestamp) {
      LOG(INFO) << "Parsed timestamp: "
                << absl::FormatTime(*timestamp, absl::UTCTimeZone());
    }
    return timestamp;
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

  std::string timestamp_str = absl::GetFlag(FLAGS_timestamp);
  absl::Time timestamp;
  if (timestamp_str.empty()) {
    auto parsed_timestamp = ExtractAndParseTimestamp(input_tar);
    if (parsed_timestamp) {
      timestamp = *parsed_timestamp;
    } else {
      LOG(ERROR) << "Timestamp not provided and could not be extracted from "
                    "tar filename";
      return EXIT_FAILURE;
    }
  } else {
    auto parsed_timestamp = ParseTimestampString(timestamp_str);
    if (parsed_timestamp) {
      timestamp = *parsed_timestamp;
    } else {
      LOG(ERROR) << "Timestamp flag must be in format YYYYMMDD-HHMM";
      return EXIT_FAILURE;
    }
  }

  int num_threads = absl::GetFlag(FLAGS_threads);
  if (num_threads <= 0) num_threads = std::thread::hardware_concurrency();

  LOG(INFO) << "Processing tar file: " << input_tar << " with " << num_threads
            << " threads";

  try {
    StatsManager stats_manager(run, timestamp);
    stats_manager.RegisterCollector(std::make_unique<GameLength>());
    stats_manager.RegisterCollector(std::make_unique<PolicyEntropy>());
    stats_manager.RegisterCollector(std::make_unique<LegalMoves>());
    stats_manager.RegisterCollector(std::make_unique<MoveStats>());
    stats_manager.RegisterCollector(std::make_unique<GameOutcomes>());
    stats_manager.RegisterCollector(std::make_unique<NodesPerMove>());
    stats_manager.RegisterCollector(std::make_unique<PercentileMetrics>());

    lczero::TarReader reader(input_tar, num_threads);
    reader.Process([&stats_manager](std::string_view tar_filename,
                                    std::string filepath, long offset,
                                    size_t length) {
      auto result = lczero::ProcessFile(tar_filename, filepath, offset, length);
      if (result.has_value()) stats_manager.ProcessChunk(result.value());
    });
    LOG(INFO) << "Processing complete";
    stats_manager.Finalize();
  } catch (const std::exception& e) {
    LOG(ERROR) << "Error: " << e.what();
    return EXIT_FAILURE;
  }

  return EXIT_SUCCESS;
}