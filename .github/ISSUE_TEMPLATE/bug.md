---
name: Bug
about: Something that is broken or does not work as it should
title: ""
labels: ["type:bug"]
---

<!--
Title: say what goes wrong and when, e.g. "Window sizes are wrong on Linux after fullscreen".
Also set:
- Labels: layer: or area:, priority:, and platform: if it only happens on one system
- Milestone: the one it has to be fixed in
-->

## What happens
<!-- What you see, and what should happen instead. -->

**How often:** <!-- Always, sometimes or only once -->
**Version:** <!-- The commit, from "git rev-parse --short HEAD", and Debug or Release -->
**System:** <!-- Operating system, processor, graphics card and driver. Most of it is in the log. -->

## How to make it happen
1. 
2. 

## Log
<!--
The newest log is in %APPDATA%\ProjectEclipse\logs on Windows, and in
~/.local/share/ProjectEclipse/logs on Linux. Paste the lines around the problem, or the output
of the failing test.

Everyone can read this issue, so remove your user name from paths. Never attach a crash file
(.dmp or crash.txt). Only write that you have one.
-->
```text

```

## Tips
<!-- Anything that helps to find the cause, such as when it still worked. Delete this if empty. -->

## Acceptance criteria
- [ ] The steps above no longer cause the problem
- [ ] A test fails without the fix and passes with it, or the pull request says why there is none
