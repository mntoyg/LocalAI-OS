# Runtime Scheduler Plugin ABI V1

## Contract

Runtime scheduler plugins use the C-compatible declarations in
`include/plugin/PluginApi.h`. The exported entry point is
`localaios_get_scheduler_plugin_v1`. It returns a static
`LocalAIOSPluginApiV1` descriptor with ABI version 1 and its structure size.
The host rejects a missing entry point, a null descriptor, another ABI version,
an undersized descriptor, or a missing callback.

The host calls `create` once after validating the descriptor. The callback
receives the host ABI version and structure size, and returns an opaque plugin
instance owned by the plugin. A null instance rejects initialization. The host
calls `destroy` exactly once for a successfully created instance, before it
unloads the library.

For each scheduling decision, the host passes an immutable snapshot containing
only READY candidates. Each candidate contains a 32-bit PID, 32-bit priority,
and signed 64-bit vruntime. The array and its contents are owned by the host and
remain valid only for the duration of `select`. The plugin returns a zero status
and an index into that array. The host maps the index back to its own task
objects. The plugin never receives task pointers or ownership of scheduler
state. Empty candidate lists do not call the plugin and return no selection.

Callbacks must return promptly and must not throw exceptions across the ABI.
This is an in-process extension boundary, not a sandbox. The plugin and its
dependencies must be trusted. A crash or a callback that never returns can
terminate or stall the simulator.

## Failure behavior and lifetime

The host loads a plugin when constructing `SchedulerV2` with
`SchedulerPolicy::AI_ADAPTIVE` and a library path. It keeps the instance and
library loaded for that scheduler's lifetime. There is no hot reload. Scheduler
shutdown joins its worker before destroying the plugin instance and unloading
the library.

Load, ABI, initialization, callback-status, callback-exception, or result-index
failures are reported to standard error. A plugin that fails during startup is
rejected. A plugin that fails during selection is disabled. In both cases the
scheduler uses CFS-lite for the remaining lifetime. A valid selection must be
less than the number of READY candidates.

V1 is shared by Windows and Linux builds. Windows uses the native dynamic
library loader and Linux uses `dlopen`/`dlsym`. Breaking ABI changes require a
new ABI version and entry point. The existing C++ `AIPlugin` interface is not
the runtime ABI.

## Example

Build the sample module with CMake, then launch the simulator with
`LocalAIOS --scheduler-plugin <path-to-module>`. The sample chooses the READY
candidate with the highest numeric priority and keeps the first candidate on a
tie.
