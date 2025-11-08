#include "csrc/reading/tar_reader.h"

#include <absl/log/log.h>
#include <unistd.h>

#include <array>
#include <cstdint>
#include <stdexcept>

namespace lczero {
namespace {

struct TarHeader {
  std::array<char, 100> name;
  std::array<uint8_t, 8> mode;
  std::array<uint8_t, 8> uid;
  std::array<uint8_t, 8> gid;
  std::array<uint8_t, 12> size;
  std::array<uint8_t, 12> mtime;
  std::array<uint8_t, 8> chksum;
  uint8_t typeflag;
  std::array<uint8_t, 100> linkname;
  std::array<uint8_t, 6> magic;
  std::array<uint8_t, 2> version;
  std::array<uint8_t, 32> uname;
  std::array<uint8_t, 32> gname;
  std::array<uint8_t, 8> devmajor;
  std::array<uint8_t, 8> devminor;
  std::array<uint8_t, 155> prefix;
  std::array<uint8_t, 12> padding;
};
static_assert(sizeof(TarHeader) == 512);

uint64_t ParseOctal(const std::array<uint8_t, 12>& octal) {
  uint64_t value = 0;
  for (uint8_t digit : octal) {
    if (!digit) break;
    value = (value << 3) + (digit - '0');
  }
  return value;
}

}  // namespace

FileHandle FileHandle::Clone() const {
  if (!file_) return FileHandle();
  int fd = fileno(file_);
  int new_fd = dup(fd);
  if (new_fd == -1) return FileHandle();
  FILE* new_file = fdopen(new_fd, "rb");
  if (!new_file) {
    close(new_fd);
    return FileHandle();
  }
  return FileHandle(new_file);
}

TarReader::TarReader(const std::filesystem::path& tar_path, size_t num_threads)
    : file_(fopen(tar_path.string().c_str(), "rb")), thread_pool_(num_threads) {
  if (!file_) {
    throw std::runtime_error("Failed to open tar file: " + tar_path.string());
  }
}

TarReader::~TarReader() {
  if (file_) fclose(file_);
}

void TarReader::Process(Callback callback) {
  while (true) {
    TarHeader header;
    if (fread(&header, sizeof(header), 1, file_) != 1) {
      LOG(WARNING) << "Truncated tar file";
      break;
    }

    if (header.name[0] == '\0') break;

    if (header.typeflag == '5') continue;
    if (header.typeflag != '0') {
      LOG(WARNING) << "Unsupported tar header type: " << header.typeflag;
      continue;
    }

    std::string filepath(header.name.data());
    const size_t file_size = ParseOctal(header.size);
    const size_t aligned_size = (file_size + 511) / 512 * 512;

    FileHandle cloned_file = FileHandle(file_).Clone();
    if (!cloned_file) {
      LOG(ERROR) << "Failed to clone file handle";
      fseek(file_, aligned_size, SEEK_CUR);
      continue;
    }

    thread_pool_.WaitForAvailableThread();
    thread_pool_.Enqueue([callback, filepath = std::move(filepath),
                          file = std::move(cloned_file), file_size]() mutable {
      callback(std::move(filepath), std::move(file), file_size);
    });

    fseek(file_, aligned_size, SEEK_CUR);
  }

  thread_pool_.WaitAll();
}

}  // namespace lczero
