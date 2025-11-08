# List available commands
default:
    @just --list

# Check if all Python files in src/ are formatted according to ruff
check-python:
    uv run ruff check src/
    uv run ruff check --select I src/
    uv run ruff format --check src/
    uv run mypy src/ --disallow-untyped-defs --disallow-incomplete-defs

# Format all Python files in src/ using ruff
format-python:
    uv run ruff check --fix --select I src/
    uv run ruff format src/
    uv run ruff check --fix src/

# Check if all C++ files in csrc/ are formatted according to clang-format
check-cpp:
    find csrc/ -name "*.cpp" -o -name "*.cc" -o -name "*.cxx" -o -name "*.h" -o -name "*.hpp" | xargs clang-format --dry-run --Werror

# Format all C++ files in csrc/ using clang-format
format-cpp:
    find csrc/ -name "*.cpp" -o -name "*.cc" -o -name "*.cxx" -o -name "*.h" -o -name "*.hpp" | xargs clang-format -i

format: format-cpp format-python

build:
    uv run meson compile -C build/release/

check: check-python check-cpp build