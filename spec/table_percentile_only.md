# Table schema template for percentile statistics

This document describes the schema template for percentile-type statistics tables
(e.g., `policy_entropy`, `value_error`, etc.).

## Purpose

Each table stores percentile data to enable percentile trends over time.

## Schema design

For each snapshot (identified by timestamp + run), we store one row per
percentile (0, 1, 5, 10, 25, 50, 75, 90, 95, 99, 100). Each row contains the
value at that percentile boundary.

## Columns

* `id` - primary key, auto-increment integer
* `timestamp` - timestamp of the .tar file (from filename or --timestamp flag)
* `run` - training run identifier (from --run flag)
* `value` - value at the percentile boundary
* `percentile` - integer 0-100 indicating which percentile this row represents

## Indexes

* `id` - primary key
* (`timestamp`, `run`, `percentile`) - unique
* (`run`, `percentile`) - for percentile time-series queries
* `timestamp` - for efficient deletion of old data

## Example: CREATE TABLE for policy_entropy

Add this to [initialize.sql](../sql/initialize.sql):

```sql
-- policy_entropy table and indexes
CREATE TABLE policy_entropy (
    id SERIAL PRIMARY KEY,
    timestamp TIMESTAMPTZ NOT NULL,
    run TEXT NOT NULL,
    value DOUBLE PRECISION NOT NULL,
    percentile SMALLINT NOT NULL CHECK (percentile >= 0 AND percentile <= 100)
);

CREATE UNIQUE INDEX policy_entropy_timestamp_run_percentile
    ON policy_entropy(timestamp, run, percentile);
CREATE INDEX policy_entropy_run_percentile
    ON policy_entropy(run, percentile);
CREATE INDEX policy_entropy_timestamp
    ON policy_entropy(timestamp);
```

## Implementation notes

Normally, we'd go over ≈10 million items. It's better to accumulate them into a
vector of values, and then sort and calculate percentiles in Finalize().

Requirements:

* All percentiles (0, 1, 5, 10, 25, 50, 75, 90, 95, 99, 100) must be present.
* If multiple percentiles fall at the same value, each percentile still gets its
  own row in the table.
* Percentile 0 and 100 must contain the min and max values respectively.

Implementation approach:

* Sort the collected values.
* Calculate the value at each desired percentile.
* Output one row per percentile, even if multiple percentiles share the same
  value.

The "chunk" that we look into, is vector of
[`V6TrainingData`](../libs/lc0/src/trainingdata/trainingdata_v6.h).
