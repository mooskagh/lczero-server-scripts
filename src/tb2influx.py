#!/usr/bin/env python3
import argparse
import configparser
import time
from pathlib import Path
from typing import Any, Optional
from urllib.parse import urlparse

import tensorflow as tf  # type: ignore[import-untyped]
from influxdb import InfluxDBClient  # type: ignore[import-not-found, import-untyped]
from tqdm import tqdm  # type: ignore[import-untyped]


def parse_config(config_path: str) -> tuple[dict[str, str], dict[str, str]]:
    config = configparser.ConfigParser()
    config.read(config_path)

    metrics_config = dict(config["metrics"]) if "metrics" in config else {}
    metrics = {v: k for k, v in metrics_config.items()}
    level_to_tag = (
        dict(config["dataset_level_to_tag"]) if "dataset_level_to_tag" in config else {}
    )

    return metrics, level_to_tag


def parse_run_tags(run_path: str, level_to_tag: dict[str, str]) -> dict[str, str]:
    parts = run_path.strip("/").split("/")
    tags = {}

    for i, part in enumerate(parts):
        level_key = f"level{i}"
        if level_key in level_to_tag:
            tags[level_to_tag[level_key]] = part

    return tags


def read_tensorboard_data(
    logdir: str, period_hours: Optional[float] = None
) -> list[tuple[str, dict[str, list[tuple[int, float, float]]]]]:
    logdir_path = Path(logdir).expanduser()
    runs_data = []

    cutoff_time = None
    if period_hours is not None:
        cutoff_time = time.time() - (period_hours * 3600)

    run_paths = list(logdir_path.rglob("events.out.tfevents.*"))

    for run_path in tqdm(run_paths, desc="Reading TensorBoard runs", unit="run"):
        run_dir = run_path.parent
        relative_path = run_dir.relative_to(logdir_path)

        run_scalars: dict[str, list[tuple[int, float, float]]] = {}

        try:
            for event in tf.compat.v1.train.summary_iterator(str(run_path)):
                if not event.summary.value:
                    continue

                if cutoff_time is not None and event.wall_time < cutoff_time:
                    continue

                for value in event.summary.value:
                    if value.HasField("simple_value"):
                        if value.tag not in run_scalars:
                            run_scalars[value.tag] = []
                        run_scalars[value.tag].append(
                            (event.step, value.simple_value, event.wall_time)
                        )
                    elif value.tensor.ByteSize():
                        t = tf.make_ndarray(value.tensor)
                        if t.ndim == 0:
                            if value.tag not in run_scalars:
                                run_scalars[value.tag] = []
                            run_scalars[value.tag].append(
                                (event.step, float(t), event.wall_time)
                            )
        except tf.errors.DataLossError as e:
            print(f"Warning: Skipping corrupted file {run_path}: {e}")
            continue

        runs_data.append((str(relative_path), run_scalars))

    return runs_data


def write_to_influxdb(
    client: InfluxDBClient,
    database: str,
    runs_data: list[tuple[str, dict[str, list[tuple[int, float, float]]]]],
    metrics_mapping: dict[str, str],
    level_to_tag: dict[str, str],
    measurement: str,
    ensure_monotonic: bool,
    overwrite: bool,
) -> None:
    client.switch_database(database)

    for run_path, scalars in tqdm(runs_data, desc="Writing to InfluxDB", unit="run"):
        tags = parse_run_tags(run_path, level_to_tag)

        time_data: dict[float, dict[str, Any]] = {}

        for tb_metric, data_points in scalars.items():
            influx_field = metrics_mapping.get(tb_metric, tb_metric)

            for step, value, wall_time in data_points:
                if wall_time not in time_data:
                    time_data[wall_time] = {"step": step}
                time_data[wall_time][influx_field] = value

        if ensure_monotonic:
            sorted_times = sorted(time_data.keys())
            max_step_seen = -1
            filtered_data = {}

            for wall_time in sorted_times:
                current_step = time_data[wall_time]["step"]

                if current_step < max_step_seen:
                    tag_filter = " AND ".join(f"{k}='{v}'" for k, v in tags.items())
                    query = f'SELECT step FROM "{measurement}"'
                    if tag_filter:
                        query += f" WHERE {tag_filter}"
                    query += f" AND step >= {current_step}"

                    existing = client.query(query)
                    if len(list(existing.get_points())) > 0:
                        delete_query = f'DELETE FROM "{measurement}"'
                        if tag_filter:
                            delete_query += f" WHERE {tag_filter}"
                        delete_query += f" AND step >= {current_step}"
                        client.query(delete_query)
                    continue

                max_step_seen = max(max_step_seen, current_step)
                filtered_data[wall_time] = time_data[wall_time]

            time_data = filtered_data

        points: list[dict[str, Any]] = []
        for wall_time, fields in time_data.items():
            point = {
                "measurement": measurement,
                "tags": tags,
                "time": int(wall_time),
                "fields": fields,
            }
            points.append(point)

        if points:
            client.write_points(points, time_precision="s")


def main() -> None:
    parser = argparse.ArgumentParser(description="Migrate TensorBoard data to InfluxDB")
    parser.add_argument(
        "--tensorboard-logdir",
        required=True,
        help="TensorBoard logdir path",
    )
    parser.add_argument(
        "--influxdb-url",
        default="http://localhost:8086",
        help="InfluxDB URL",
    )
    parser.add_argument(
        "--influxdb-database",
        required=True,
        help="InfluxDB database name",
    )
    parser.add_argument(
        "--config-file", required=True, help="Path to configuration file"
    )
    parser.add_argument(
        "--measurement", required=True, help="InfluxDB measurement name"
    )
    parser.add_argument(
        "--ensure-monotonic",
        action="store_true",
        help="Skip backwards steps and delete existing data for re-runs",
    )
    parser.add_argument(
        "--period-hours",
        type=float,
        help="Only process data from the last N hours (useful for frequent runs)",
    )
    parser.add_argument(
        "--overwrite",
        action="store_true",
        help="Overwrite existing data points",
    )

    args = parser.parse_args()

    metrics_mapping, level_to_tag = parse_config(args.config_file)

    runs_data = read_tensorboard_data(args.tensorboard_logdir, args.period_hours)

    parsed = urlparse(args.influxdb_url)
    client = InfluxDBClient(host=parsed.hostname, port=parsed.port or 8086)
    write_to_influxdb(
        client,
        args.influxdb_database,
        runs_data,
        metrics_mapping,
        level_to_tag,
        args.measurement,
        args.ensure_monotonic,
        args.overwrite,
    )

    print(f"Successfully migrated {len(runs_data)} runs to InfluxDB")


if __name__ == "__main__":
    main()
