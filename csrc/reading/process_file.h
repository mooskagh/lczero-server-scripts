#pragma once

#include <cstddef>
#include <string>

#include "csrc/reading/tar_reader.h"

namespace lczero {

void ProcessFile(std::string_view tar_filename, std::string filepath,
                 long offset, size_t length);

}  // namespace lczero
