#pragma once

#include <cstddef>
#include <cstdio>
#include <filesystem>
#include <functional>
#include <string>

#include "csrc/utils/thread_pool.h"

namespace lczero {

class FileHandle {
 public:
  FileHandle() = default;
  explicit FileHandle(FILE* file) : file_(file) {}

  ~FileHandle() {
    if (file_) fclose(file_);
  }

  FileHandle(const FileHandle&) = delete;
  FileHandle& operator=(const FileHandle&) = delete;

  FileHandle(FileHandle&& other) noexcept : file_(other.file_) {
    other.file_ = nullptr;
  }

  FileHandle& operator=(FileHandle&& other) noexcept {
    if (this != &other) {
      if (file_) fclose(file_);
      file_ = other.file_;
      other.file_ = nullptr;
    }
    return *this;
  }

  FileHandle Clone() const;

  FILE* get() const { return file_; }
  explicit operator bool() const { return file_ != nullptr; }

 private:
  FILE* file_ = nullptr;
};

class TarReader {
 public:
  using Callback =
      std::function<void(std::string_view tar_filename, std::string filepath,
                         long offset, size_t length)>;

  TarReader(const std::filesystem::path& tar_path, size_t num_threads);
  ~TarReader();

  void Process(Callback callback);

  TarReader(const TarReader&) = delete;
  TarReader& operator=(const TarReader&) = delete;
  TarReader(TarReader&&) = delete;
  TarReader& operator=(TarReader&&) = delete;

 private:
  std::string tar_path_;
  FILE* file_;
  ThreadPool thread_pool_;
};

}  // namespace lczero
