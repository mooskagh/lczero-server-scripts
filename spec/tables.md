# Table schema template for histogram statistics

This document describes the schema template for histogram-type statistics tables
(e.g., `policy_entropy`, `value_error`, etc.).

## Purpose

Each table stores histogram data to enable:

* Histogram of a distribution at a given time.
* Heatmap (histograms plotted over time).
* Percentile trends over time.

## Schema design

For each histogram snapshot (identified by timestamp + run), we store cumulative
counts across bucket boundaries. Each row represents one bucket boundary with:
- `le_value`: upper bound of the bucket
- `le_count`: cumulative count of items ≤ `le_value` (across buckets, not time)

Rows include fixed buckets PLUS additional rows at exact percentiles (0, 1, 5,
10, 25, 50, 75, 90, 95, 99, 100). Percentile rows may share a row with fixed
buckets. Set `only_percentile` TRUE for rows that exist solely for percentile
tracking.

## Columns

* `id` - primary key, auto-increment integer
* `timestamp` - timestamp of the .tar file (from filename or --timestamp flag)
* `run` - training run identifier (from --run flag)
* `le_value` - upper bound of bucket
* `le_count` - cumulative count of items ≤ `le_value`
* `percentile` - integer 0-100 if row is at percentile boundary, else NULL
* `only_percentile` - TRUE if row exists solely for percentile tracking

## Indexes

* `id` - primary key
* (`timestamp`, `run`, `le_value`) - unique
* (`timestamp`, `run`, `percentile`) - unique
* (`run`, `le_value`) - for time-series queries
* (`run`, `percentile`) - for percentile time-series queries
* `timestamp` - for efficient deletion of old data

## Example: CREATE TABLE for policy_entropy

```sql
CREATE TABLE policy_entropy (
    id SERIAL PRIMARY KEY,
    timestamp TIMESTAMPTZ NOT NULL,
    run TEXT NOT NULL,
    le_value DOUBLE PRECISION NOT NULL,
    le_count BIGINT NOT NULL,
    percentile SMALLINT CHECK (percentile >= 0 AND percentile <= 100),
    only_percentile BOOLEAN NOT NULL
);

CREATE UNIQUE INDEX policy_entropy_timestamp_run_value
    ON policy_entropy(timestamp, run, le_value);
CREATE UNIQUE INDEX policy_entropy_timestamp_run_percentile
    ON policy_entropy(timestamp, run, percentile);
CREATE INDEX policy_entropy_run_value
    ON policy_entropy(run, le_value);
CREATE INDEX policy_entropy_run_percentile
    ON policy_entropy(run, percentile);
CREATE INDEX policy_entropy_timestamp
    ON policy_entropy(timestamp);
```
