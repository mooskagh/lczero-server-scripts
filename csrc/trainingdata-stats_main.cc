#include <absl/flags/flag.h>
#include <absl/flags/parse.h>
#include <absl/log/globals.h>
#include <absl/log/initialize.h>
#include <absl/log/log.h>
#include <absl/strings/str_cat.h>

#include <cstdlib>
#include <filesystem>
#include <pqxx/connection>
#include <regex>
#include <thread>

#include "csrc/reading/process_file.h"
#include "csrc/reading/tar_reader.h"
#include "csrc/stats/collectors/chunk_size_histogram.h"
#include "csrc/stats/stats.h"

ABSL_FLAG(std::string, input_tar, "", "Path to input tar file");
ABSL_FLAG(int, threads, 0,
          "Number of threads (0 = hardware concurrency default)");
ABSL_FLAG(std::string, pg_host, "", "PostgreSQL host (empty for Unix socket)");
ABSL_FLAG(int, pg_port, 5432, "PostgreSQL port");
ABSL_FLAG(std::string, pg_user, "", "PostgreSQL user (empty for current user)");
ABSL_FLAG(std::string, pg_dbname, "", "PostgreSQL database name (required)");
ABSL_FLAG(std::string, run, "", "Training run identifier (required)");
ABSL_FLAG(std::string, timestamp, "",
          "Timestamp in ISO format (extracted from tar filename if not "
          "provided)");

int main(int argc, char* argv[]) {
  absl::InitializeLog();
  absl::SetStderrThreshold(absl::LogSeverityAtLeast::kInfo);
  absl::ParseCommandLine(argc, argv);

  std::string input_tar = absl::GetFlag(FLAGS_input_tar);
  if (input_tar.empty()) {
    LOG(ERROR) << "Required flag --input_tar not provided";
    return EXIT_FAILURE;
  }

  std::string pg_dbname = absl::GetFlag(FLAGS_pg_dbname);
  if (pg_dbname.empty()) {
    LOG(ERROR) << "Required flag --pg_dbname not provided";
    return EXIT_FAILURE;
  }

  std::string run = absl::GetFlag(FLAGS_run);
  if (run.empty()) {
    LOG(ERROR) << "Required flag --run not provided";
    return EXIT_FAILURE;
  }

  std::string timestamp = absl::GetFlag(FLAGS_timestamp);
  if (timestamp.empty()) {
    std::string filename = std::filesystem::path(input_tar).filename();
    std::regex timestamp_regex(R"((\d{8}-\d{4}))");
    std::smatch match;
    if (std::regex_search(filename, match, timestamp_regex)) {
      timestamp = match[1].str();
      LOG(INFO) << "Extracted timestamp from filename: " << timestamp;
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

  std::string conn_str = "dbname=" + pg_dbname;
  std::string pg_host = absl::GetFlag(FLAGS_pg_host);
  if (!pg_host.empty()) conn_str += " host=" + pg_host;
  int pg_port = absl::GetFlag(FLAGS_pg_port);
  conn_str += " port=" + std::to_string(pg_port);
  std::string pg_user = absl::GetFlag(FLAGS_pg_user);
  if (!pg_user.empty()) conn_str += " user=" + pg_user;

  try {
    auto conn = std::make_unique<pqxx::connection>(conn_str);
    StatsManager stats_manager(std::move(conn), run, timestamp);
    stats_manager.RegisterCollector(std::make_unique<ChunkSizeHistogram>());

    lczero::TarReader reader(input_tar, num_threads);
    reader.Process([&stats_manager](std::string_view tar_filename,
                                    std::string filepath, long offset,
                                    size_t length) {
      auto result = lczero::ProcessFile(tar_filename, filepath, offset, length);
      if (result.has_value()) stats_manager.ProcessChunk(result.value());
    });
    LOG(INFO) << "Processing complete";

    stats_manager.Finalize();
    LOG(INFO) << "Finalization complete";
  } catch (const std::exception& e) {
    LOG(ERROR) << "Error: " << e.what();
    return EXIT_FAILURE;
  }

  return EXIT_SUCCESS;
}
