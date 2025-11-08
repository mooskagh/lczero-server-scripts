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

check: check-python
