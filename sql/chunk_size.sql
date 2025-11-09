CREATE TABLE chunk_size (
    id SERIAL PRIMARY KEY,
    timestamp TIMESTAMPTZ NOT NULL,
    run TEXT NOT NULL,
    le_value INTEGER NOT NULL,
    le_count BIGINT NOT NULL,
    percentile SMALLINT CHECK (percentile >= 0 AND percentile <= 100),
    only_percentile BOOLEAN NOT NULL
);

CREATE UNIQUE INDEX chunk_size_timestamp_run_value
    ON chunk_size(timestamp, run, le_value);
CREATE UNIQUE INDEX chunk_size_timestamp_run_percentile
    ON chunk_size(timestamp, run, percentile);
CREATE INDEX chunk_size_run_value
    ON chunk_size(run, le_value);
CREATE INDEX chunk_size_run_percentile
    ON chunk_size(run, percentile);
CREATE INDEX chunk_size_timestamp
    ON chunk_size(timestamp);
