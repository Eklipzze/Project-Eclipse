# Platform (Layer 0)

Hides every difference between Windows and Linux, so no code above this layer
contains operating-system-specific code (NF-01).

## Interface

Public headers are in `include/eclipse/platform/`.

| Header | What it does |
| --- | --- |
| `os_info.h` | Name of the operating system |

## Rules

- Depends only on SDL3 and the operating system, never on a higher layer.
- Public headers do not include or mention SDL. Only files in `src/` use it.
- Does not call OpenGL. Only the Render Device does.
- Everything is in the `eclipse::platform` namespace.
- Changes to a public header need a review from the team lead.
