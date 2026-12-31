# Core (Layer 1)

The shared services that every other part uses, such as logging, events and the
entity component system. They are written once here and reused everywhere.

## Interface

Public headers are in `include/eclipse/core/`.

| Header | What it does |
| --- | --- |
| `log.h` | Log messages with a level and a channel, and where they go |
| `log_outputs.h` | Where log messages can go, such as the log file and the terminal |

## Rules

- Depends only on Platform, never on a higher layer.
- Only services that every part needs belong here, not game rules.
- Global variables that can change are allowed only for Core's services.
- Everything is in the `eclipse::core` namespace.
- Changes to a public header need a review from the team lead.