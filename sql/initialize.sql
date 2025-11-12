-- game_length table and indexes
CREATE TABLE game_length (
    id SERIAL PRIMARY KEY,
    time TIMESTAMPTZ NOT NULL,
    run TEXT NOT NULL,
    percentile SMALLINT NOT NULL CHECK (percentile >= 0 AND percentile <= 100),
    value INTEGER NOT NULL
);

CREATE UNIQUE INDEX game_length_time_run_percentile
    ON game_length(time, run, percentile);
CREATE INDEX game_length_run_percentile
    ON game_length(run, percentile);
CREATE INDEX game_length_time
    ON game_length(time);

-- policy_entropy table and indexes
CREATE TABLE policy_entropy (
    id SERIAL PRIMARY KEY,
    time TIMESTAMPTZ NOT NULL,
    run TEXT NOT NULL,
    le_value DOUBLE PRECISION NOT NULL,
    le_count BIGINT NOT NULL,
    percentile SMALLINT CHECK (percentile >= 0 AND percentile <= 100),
    only_percentile BOOLEAN NOT NULL
);

CREATE UNIQUE INDEX policy_entropy_time_run_value
    ON policy_entropy(time, run, le_value);
CREATE UNIQUE INDEX policy_entropy_time_run_percentile
    ON policy_entropy(time, run, percentile);
CREATE INDEX policy_entropy_run_value
    ON policy_entropy(run, le_value);
CREATE INDEX policy_entropy_run_percentile
    ON policy_entropy(run, percentile);
CREATE INDEX policy_entropy_time
    ON policy_entropy(time);

-- legal_moves table and indexes
CREATE TABLE legal_moves (
    id SERIAL PRIMARY KEY,
    time TIMESTAMPTZ NOT NULL,
    run TEXT NOT NULL,
    le_value INTEGER NOT NULL,
    le_count BIGINT NOT NULL,
    percentile SMALLINT CHECK (percentile >= 0 AND percentile <= 100),
    only_percentile BOOLEAN NOT NULL
);

CREATE UNIQUE INDEX legal_moves_time_run_value
    ON legal_moves(time, run, le_value);
CREATE UNIQUE INDEX legal_moves_time_run_percentile
    ON legal_moves(time, run, percentile);
CREATE INDEX legal_moves_run_value
    ON legal_moves(run, le_value);
CREATE INDEX legal_moves_run_percentile
    ON legal_moves(run, percentile);
CREATE INDEX legal_moves_time
    ON legal_moves(time);

-- move_stats table and indexes
CREATE TABLE move_stats (
    id SERIAL PRIMARY KEY,
    time TIMESTAMPTZ NOT NULL,
    run TEXT NOT NULL,
    position INTEGER NOT NULL,
    move_idx INTEGER NOT NULL,
    count BIGINT NOT NULL,
    frequency DOUBLE PRECISION NOT NULL
);

CREATE UNIQUE INDEX move_stats_time_run_position_move
    ON move_stats(time, run, position, move_idx);
CREATE INDEX move_stats_run_position_move
    ON move_stats(run, position, move_idx);
CREATE INDEX move_stats_time
    ON move_stats(time);

-- game_outcomes table and indexes
CREATE TABLE game_outcomes (
    id SERIAL PRIMARY KEY,
    time TIMESTAMPTZ NOT NULL,
    run TEXT NOT NULL,
    white BIGINT NOT NULL,
    draw BIGINT NOT NULL,
    black BIGINT NOT NULL
);

CREATE UNIQUE INDEX game_outcomes_time_run
    ON game_outcomes(time, run);
CREATE INDEX game_outcomes_run
    ON game_outcomes(run);
CREATE INDEX game_outcomes_time
    ON game_outcomes(time);

-- nodes_per_move table and indexes
CREATE TABLE nodes_per_move (
    id SERIAL PRIMARY KEY,
    time TIMESTAMPTZ NOT NULL,
    run TEXT NOT NULL,
    percentile SMALLINT NOT NULL CHECK (percentile >= 0 AND percentile <= 100),
    value INTEGER NOT NULL
);

CREATE UNIQUE INDEX nodes_per_move_time_run_percentile
    ON nodes_per_move(time, run, percentile);
CREATE INDEX nodes_per_move_run_percentile
    ON nodes_per_move(run, percentile);
CREATE INDEX nodes_per_move_time
    ON nodes_per_move(time);

-- percentile_metrics table and indexes
CREATE TABLE percentile_metrics (
    id SERIAL PRIMARY KEY,
    time TIMESTAMPTZ NOT NULL,
    run TEXT NOT NULL,
    metric TEXT NOT NULL,
    percentile SMALLINT NOT NULL CHECK (percentile >= 0 AND percentile <= 100),
    value DOUBLE PRECISION NOT NULL
);

CREATE UNIQUE INDEX percentile_metrics_time_run_metric_percentile
    ON percentile_metrics(time, run, metric, percentile);
CREATE INDEX percentile_metrics_run_metric_percentile
    ON percentile_metrics(run, metric, percentile);
CREATE INDEX percentile_metrics_time
    ON percentile_metrics(time);
