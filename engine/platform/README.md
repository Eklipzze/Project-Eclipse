# Platform (Layer 0)

Hides every difference between Windows and Linux, so no code above this layer
contains operating-system-specific code (NF-01).

## Interface

Public headers are in `include/eclipse/platform/`.

| Header | What it does |
| --- | --- |
| `os_info.h` | Name of the operating system, and the processor and memory of the computer |
| `result.h` | `Result<T>`: a value or an error, for functions that can fail |
| `window.h` | The game window, its display settings and its OpenGL context |
| `input.h` | Player input as game actions, and a placeholder for tests |
| `input_bindings.h` | Actions, contexts, and which key or button triggers what |
| `file_system.h` | The game's folders, and reading and writing files in them |
| `settings_file.h` | The player's `settings.txt`, and loading the key bindings from it |
| `fixed_step.h` | Splits time into equal steps, so gameplay runs at the same speed at any frame rate |
| `thread_name.h` | Names a thread, so we can find it in the debugger and in crash dumps |
| `crash_handler.h` | Writes a file that shows where the game crashed |
| `terminal.h` | Makes Windows terminals show the letters of every language |
| `message_box.h` | Shows an error to the player in a small window |

## Crash files

After a crash there is a file such as `2027-01-09 18-30-05 crash.dmp` in the logs folder, or
`crash.txt` on Linux. The time is when the game started, and is the same as in the name of the log.
The newest 5 are kept. An empty or incomplete crash file means that writing it took too long.

### Windows

To see the line that crashed, open the file in Visual Studio and choose **Debug with Native Only**.
Visual Studio also needs the `.pdb` file from exactly the same build, so keep the `.pdb` of every
version we give to players. It finds the file by itself on the computer that built the game.

### Linux

The report says what happened, in which thread, and which functions were running:

```text
The game crashed with SIGSEGV, it used memory that does not belong to it
Thread: ProjectEclipse

Where it was, with the newest function first:
/home/player/game/ProjectEclipse(+0x2c9c)[0x5cb9aafecc9c]
```

To see the line, give the number after the `+` to `addr2line`:

```bash
addr2line -Cfpi -e ProjectEclipse 0x2c9c
```
It needs the program file from exactly the same build, so keep the one of every version we give to
players.

### Privacy

A crash file holds the paths of the game's files, which can include the player's user name. A crash
dump also holds a small part of the game's memory. Never share one publicly.

## Rules

- Depends only on SDL3 and the operating system, never on a higher layer.
- Public headers do not include or mention SDL. Only files in `src/` use it.
- Does not call OpenGL. Only the Render Device does.
- Everything is in the `eclipse::platform` namespace.
- Changes to a public header need a review from the team lead.
