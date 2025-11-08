# Tensorboard to InfluxDB Migration.

* The tool will be in Python.
* Influx time is tensorboard step.
* Only scalars.
* We use `uv` (`uv add` to add modules, `uv run` to run scripts).

## Configuration format

In `configparser` format.

### Metrics section

Will have "influxdb metric" → "tensorboard metric" mappings.

E.g.

```ini
[metrics]
"grad_norm" = "grad_norm"
"loss" = "loss"
"lr" = "lr"
"loss_movesleft" = "unweighted_losses/movesleft"
"loss_policy" = "unweighted_losses/policy"
"loss_value" = "unweighted_losses/value"
```

### Dataset level to tag mapping section

```ini
[dataset_level_to_tag]
"level0" = "run"
"level1" = "dataset"
```

With this, tensorboard run named `run1/datasetA/` will have tags:

* run=run1
* dataset=datasetA

## Command line arguments

* `--tensorboard-logdir`: Tensorboard logdir path.
* `--influxdb-url`: InfluxDB URL (default: `http://localhost:8086`).
* `--influxdb-database`: InfluxDB database name.
* `--config-file`: Path to configuration file.
* `--overwrite`: Whether to overwrite existing data points in InfluxDB (default:
  False).