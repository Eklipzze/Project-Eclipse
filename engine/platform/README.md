# Platform (Layer 0)

Hides every difference between Windows and Linux, so no code above this layer
contains operating-system-specific code (NF-01).

## Interface

Public headers are in `include/eclipse/platform/`.

| Header | What it does |
| --- | --- |
| `os_info.h` | Name of the operating system |
| `result.h` | `Result<T>`: a value or an error, for functions that can fail |
| `window.h` | The game window, its display settings and its OpenGL context |
| `input.h` | Player input as game actions, and a placeholder for tests |
| `input_bindings.h` | Actions, contexts, and which key or button triggers what |
| `file_system.h` | The game's folders, and reading and writing files in them |
| `settings_file.h` | The player's `settings.txt`, and loading the key bindings from it |
| `fixed_step.h` | Splits time into equal steps, so gameplay runs at the same speed at any frame rate |
| `thread_name.h` | Names a thread, so we can find it in the debugger and in crash dumps |

## Rules

- Depends only on SDL3 and the operating system, never on a higher layer.
- Public headers do not include or mention SDL. Only files in `src/` use it.
- Does not call OpenGL. Only the Render Device does.
- Everything is in the `eclipse::platform` namespace.
- Changes to a public header need a review from the team lead.
