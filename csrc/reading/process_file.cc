#include "csrc/reading/process_file.h"

#include <absl/log/log.h>

#include <filesystem>
#include <vector>

#include "csrc/utils/gz.h"
#include "libs/lc0/src/trainingdata/trainingdata_v6.h"
#include "libs/lc0/src/utils/cppattributes.h"

namespace lczero {

void ProcessFile(std::string_view tar_filename, std::string filepath,
                 long offset, size_t length) {
  std::filesystem::path path(filepath);

  if (path.filename() == "LICENSE") return;

  if (path.extension() != ".gz") {
    LOG(WARNING) << "Skipping file without .gz extension: " << filepath;
    return;
  }

  FILE* file = fopen(std::string(tar_filename).c_str(), "rb");
  if (!file) {
    LOG(WARNING) << "Failed to open tar file: " << tar_filename;
    return;
  }
  FileHandle file_handle(file);

  if (fseek(file, offset, SEEK_SET) != 0) {
    LOG(WARNING) << "Failed to seek to offset " << offset
                 << " for file: " << filepath;
    return;
  }

  std::string compressed_data(length, '\0');
  if (fread(compressed_data.data(), 1, length, file) != length) {
    LOG(WARNING) << "Failed to read file: " << filepath;
    return;
  }

  std::string decompressed_data;
  try {
    decompressed_data = training::GunzipBuffer(compressed_data);
  } catch (const training::GunzipError& e) {
    LOG(WARNING) << "Failed to decompress file: " << filepath << " - "
                 << e.what();
    return;
  }

  if (decompressed_data.size() % sizeof(V6TrainingData) != 0) {
    LOG(WARNING) << "Decompressed data size is not a multiple of "
                    "V6TrainingData struct size: "
                 << filepath << " (size: " << decompressed_data.size()
                 << ", expected multiple of " << sizeof(V6TrainingData) << ")";
    return;
  }

  const V6TrainingData* data_ptr =
      reinterpret_cast<const V6TrainingData*>(decompressed_data.data());
  size_t num_samples = decompressed_data.size() / sizeof(V6TrainingData);

  std::vector<V6TrainingData> samples(data_ptr, data_ptr + num_samples);

  LOG(INFO) << "Processed " << filepath << ": " << num_samples << " samples";

  // TODO: Process samples for statistics
}

}  // namespace lczero
