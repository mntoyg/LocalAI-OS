# API Overview

The runtime scheduler-plugin API is the versioned C interface in
`LocalAIOS/include/plugin/PluginApi.h`. The host entry point is
`localaios_get_scheduler_plugin_v1`. Plugins receive a read-only READY-task
snapshot and return a candidate index. Instance ownership, library lifetime,
fallback, and trust constraints are specified in
`LocalAIOS/docs/plugin-abi.md`.

At startup, the simulator reads `config/system.yaml` from the current working
directory when the file exists. `--config <path>` selects an explicit config
file. The supported YAML keys are `scheduler.policy` (`CFS_LITE`, `FIFO`,
`PRIORITY`, or `AI_ADAPTIVE`) and `scheduler.plugin_path`. A relative plugin path
in YAML is resolved from the config file's directory. Quote plugin paths that
could otherwise parse as booleans, numbers, or null values. A plugin path
without an explicit policy selects `AI_ADAPTIVE`; combining it with another
explicit policy is an error. `AI_ADAPTIVE` requires a plugin path.

The legacy `--scheduler-plugin <library-path>` option remains supported. It
overrides YAML scheduler selection and plugin path, selects `AI_ADAPTIVE`, and
resolves relative paths from the current working directory. A missing implicit
default config retains CFS-lite. Missing explicit files, malformed YAML,
unknown keys, wrong types, and unsupported policies fail startup with an error.
If a configured plugin cannot load, the P2 CFS-lite fallback remains active.

## Scheduler lifecycle

Concurrent calls to `SchedulerV2::start()` and `SchedulerV2::stop()` are
serialized per scheduler instance. A duplicate start while the worker is
running leaves that worker active. A stop call waits for the worker to finish
before it returns. If start and stop overlap, the call that acquires the
internal lifecycle lock first runs first. Destroying a scheduler concurrently
with calls to its methods is unsupported.
