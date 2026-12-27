# Pebble Round 2 starter

A native C digital clock and battery percentage for Gabbro only (260 × 260 round).
The clock follows the system 12/24-hour preference. Minute ticks and battery
events update persistent buffers without polling or per-tick allocation.

## Start an independent watchface

From the template root in WSL, use Python 3.9+ and Git 2.28+.

```sh
python3 new-watchface.py ../desk-clock
cd ../desk-clock
git status
code .
```

Choose a new directory outside the template. Use 1–31 lowercase letters,
digits or hyphens, beginning with a letter. The script exports the last
committed snapshot, sets the package and display names from the directory,
generates a fresh UUID and stages the files in an independent repository
on main. No upstream history, remotes or local builds are copied. Existing
destinations are rejected. Commit template improvements before exporting.

Set the author and optional display name in package.json, then commit your
starting point with `git add package.json && git commit -m "Start watchface"`.
Keep the generated UUID for future updates. Run the generator again from
the starter for each independent project.

## Build and test

Use Pebble SDK 4.44, Bash, a host C compiler and a graphical WSL session.
The VS Code WSL tasks add ~/.local/bin to PATH. IntelliSense expects the
C/C++ extension and the SDK under ~/.local/share/pebble-sdk/SDKs/current.
Build once to generate the SDK headers.

```sh
mkdir -p build
cc -std=c11 -Wall -Wextra -Werror -DHOST_TEST -Isrc/c tests/format.c src/c/format.c -o build/test-format && build/test-format
pebble build && pebble install --emulator gabbro
# Once the face is visible
pebble screenshot --no-open --emulator gabbro preview.png
```

Ctrl+Shift+B builds and runs on the emulator. In Terminal → Run Task,
choose Pebble: Run Unit Tests or Pebble: Build, Run and Preview.
Inspect preview.png at 100% for alignment and clipping. Check midnight,
both clock formats and low/full charge. Separate tasks build, capture,
stream emulator logs, clean and analyse memory.

Edit src/c/main.c for lifecycle and services, view.c for layout and
format.c for text. Extend tests/format.c when formatting changes.
See AGENTS.md and .agents/skills/pebble-watchface/SKILL.md for the workflow.

## Optional physical testing

Only after explicit approval, connect the intended watch in the Pebble
mobile app, enable Dev Connection and select Pebble: Check Account Login.
Use pebble login in WSL if necessary with the same account as the phone.
Select Pebble: Install on Physical Watch manually to build and install via
CloudPebble. Physical Watch Logs and Physical Watch Screenshot are separate
tasks. The latter writes physical-preview.png. Neither preview is tracked.
