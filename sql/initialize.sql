-- chunk_size table and indexes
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

-- policy_entropy table and indexes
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

-- legal_moves table and indexes
CREATE TABLE legal_moves (
    id SERIAL PRIMARY KEY,
    timestamp TIMESTAMPTZ NOT NULL,
    run TEXT NOT NULL,
    le_value INTEGER NOT NULL,
    le_count BIGINT NOT NULL,
    percentile SMALLINT CHECK (percentile >= 0 AND percentile <= 100),
    only_percentile BOOLEAN NOT NULL
);

CREATE UNIQUE INDEX legal_moves_timestamp_run_value
    ON legal_moves(timestamp, run, le_value);
CREATE UNIQUE INDEX legal_moves_timestamp_run_percentile
    ON legal_moves(timestamp, run, percentile);
CREATE INDEX legal_moves_run_value
    ON legal_moves(run, le_value);
CREATE INDEX legal_moves_run_percentile
    ON legal_moves(run, percentile);
CREATE INDEX legal_moves_timestamp
    ON legal_moves(timestamp);
