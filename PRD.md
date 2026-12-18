# Product Requirements

LocalAIOS is a C++17 operating-system simulator for exploring scheduler
policies, AI scheduling plugins, task control, and memory behavior.

The current scheduler must retain CFS-lite as its default and support the
approved FIFO and PRIORITY policies. Runtime scheduler plugins use a versioned
C ABI and may select only among READY tasks. Startup loads `config/system.yaml`
when present, supports `--config PATH`, and preserves `--scheduler-plugin PATH`
as the highest-priority startup override. Configuration accepts
`scheduler.policy` and `scheduler.plugin_path`, with strict validation and the
existing CFS-lite fallback when a configured plugin cannot load.

The simulator is intended as an engineering tool and a foundation for further
production-oriented work. Runtime plugins execute in-process and are trusted
code, so this plugin interface is not a security sandbox.
