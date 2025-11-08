#!/usr/bin/env python3
import argparse
import configparser
from pathlib import Path
from typing import Any
from urllib.parse import urlparse

import tensorflow as tf  # type: ignore[import-untyped]
from influxdb import InfluxDBClient  # type: ignore[import-not-found, import-untyped]
from tqdm import tqdm  # type: ignore[import-untyped]


def parse_config(config_path: str) -> tuple[dict[str, str], dict[str, str]]:
    config = configparser.ConfigParser()
    config.read(config_path)

    metrics = dict(config["metrics"]) if "metrics" in config else {}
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
    logdir: str,
) -> list[tuple[str, dict[str, list[tuple[int, float]]]]]:
    logdir_path = Path(logdir).expanduser()
    runs_data = []

    run_paths = list(logdir_path.rglob("events.out.tfevents.*"))

    for run_path in tqdm(run_paths, desc="Reading TensorBoard runs", unit="run"):
        run_dir = run_path.parent
        relative_path = run_dir.relative_to(logdir_path)

        run_scalars: dict[str, list[tuple[int, float]]] = {}

        try:
            for event in tf.compat.v1.train.summary_iterator(str(run_path)):
                if not event.summary.value:
                    continue

                for value in event.summary.value:
                    if value.HasField("simple_value"):
                        if value.tag not in run_scalars:
                            run_scalars[value.tag] = []
                        run_scalars[value.tag].append((event.step, value.simple_value))
                    elif value.tensor.ByteSize():
                        t = tf.make_ndarray(value.tensor)
                        if t.ndim == 0:
                            if value.tag not in run_scalars:
                                run_scalars[value.tag] = []
                            run_scalars[value.tag].append((event.step, float(t)))
        except tf.errors.DataLossError as e:
            print(f"Warning: Skipping corrupted file {run_path}: {e}")
            continue

        runs_data.append((str(relative_path), run_scalars))

    return runs_data


def write_to_influxdb(
    client: InfluxDBClient,
    database: str,
    runs_data: list[tuple[str, dict[str, list[tuple[int, float]]]]],
    metrics_mapping: dict[str, str],
    level_to_tag: dict[str, str],
    overwrite: bool,
) -> None:
    client.switch_database(database)

    for run_path, scalars in tqdm(runs_data, desc="Writing to InfluxDB", unit="run"):
        tags = parse_run_tags(run_path, level_to_tag)

        for tb_metric, data_points in scalars.items():
            influx_metric = metrics_mapping.get(tb_metric, tb_metric)

            points: list[dict[str, Any]] = []
            for step, value in data_points:
                point = {
                    "measurement": influx_metric,
                    "tags": tags,
                    "time": step,
                    "fields": {"value": value},
                }
                points.append(point)

            if not overwrite:
                tag_filter = " AND ".join(f"{k}='{v}'" for k, v in tags.items())
                query = f'SELECT * FROM "{influx_metric}"'
                if tag_filter:
                    query += f" WHERE {tag_filter}"
                existing_points = client.query(query)
                existing_times = {p["time"] for p in existing_points.get_points()}
                points = [p for p in points if p["time"] not in existing_times]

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
        "--overwrite",
        action="store_true",
        help="Overwrite existing data points",
    )

    args = parser.parse_args()

    metrics_mapping, level_to_tag = parse_config(args.config_file)

    runs_data = read_tensorboard_data(args.tensorboard_logdir)

    parsed = urlparse(args.influxdb_url)
    client = InfluxDBClient(host=parsed.hostname, port=parsed.port or 8086)
    write_to_influxdb(
        client,
        args.influxdb_database,
        runs_data,
        metrics_mapping,
        level_to_tag,
        args.overwrite,
    )

    print(f"Successfully migrated {len(runs_data)} runs to InfluxDB")


if __name__ == "__main__":
    main()
