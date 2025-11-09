#pragma once

#include <cstddef>
#include <optional>
#include <string>
#include <vector>

#include "csrc/reading/tar_reader.h"
#include "libs/lc0/src/trainingdata/trainingdata_v6.h"

namespace lczero {

std::optional<std::vector<V6TrainingData>> ProcessFile(
    std::string_view tar_filename, std::string filepath, long offset,
    size_t length);

}  // namespace lczero
