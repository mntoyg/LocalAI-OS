# API Overview

The runtime scheduler-plugin API is the versioned C interface in
`LocalAIOS/include/plugin/PluginApi.h`. The host entry point is
`localaios_get_scheduler_plugin_v1`. Plugins receive a read-only READY-task
snapshot and return a candidate index. Instance ownership, library lifetime,
fallback, and trust constraints are specified in
`LocalAIOS/docs/plugin-abi.md`.

The simulator executable accepts `--scheduler-plugin <library-path>` to load a
plugin at startup. Without that option, CFS-lite remains the default.
