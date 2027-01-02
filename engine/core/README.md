# Core (Layer 1)

The shared services that every other part uses, such as logging, events and the
entity component system. They are written once here and reused everywhere.

## Interface

Public headers are in `include/eclipse/core/`.

| Header | What it does |
| --- | --- |
| `log.h` | Log messages with a level and a channel, and where they go |
| `log_outputs.h` | Where log messages can go, such as the log file and the terminal |
| `assert.h` | Checks for mistakes in our own code |
| `math.h` | Vectors, matrices and rotations (GLM), and the directions |
| `transform.h` | Position, rotation and scale, and combining them with a parent |
| `bounds.h` | Boxes and spheres around things, and what the camera can see |
| `random.h` | Random numbers from a seed, such as for loot and encounters |
| `memory.h` | Memory that is counted by category, and warns when one goes over its budget |

## Math rules

| What | Rule |
| --- | --- |
| Distance | 1 unit is 1 meter |
| Angles | Radians. Write `glm::radians(90.0f)` for 90 degrees |
| Directions | X is right, Y is up, and -Z is forward |
| Turning | A positive turn around Y goes from forward to the left |
| Order | In `a * b`, `b` happens first |

Always include `eclipse/core/math.h`, never GLM itself, so everyone finds these rules and the
directions. New vectors start at zero, because Core's `CMakeLists.txt` turns that on for every part
that uses Core.

Models in glTF files face +Z, so the Asset Pipeline has to turn them around.

## When to use an assertion

| What went wrong | What to use |
| --- | --- |
| A mistake in our own code, such as an index that can never be too big | `ECLIPSE_ASSERT` |
| Anything a player, mod, file or computer can cause, such as a missing file | `Result<T>`, or log it and go on |

## Rules

- Depends only on Platform, never on a higher layer.
- Only services that every part needs belong here, not game rules.
- Global variables that can change are allowed only for Core's services.
- Everything is in the `eclipse::core` namespace.
- Changes to a public header need a review from the team lead.