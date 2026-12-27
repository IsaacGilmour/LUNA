# Pebble Round 2
Follow .agents/skills/pebble-watchface/SKILL.md and README.md.
Target only Gabbro, 260 × 260 round, native C. Keep lifecycle and service callbacks in main.c, layout in view.c and formatting in format.c.
Use minute ticks, event-driven battery updates and persistent text buffers. Avoid background work, polling and per-tick allocation.
Verify APIs against https://developer.repebble.com/llms.txt before coding. Build and test every change on the Gabbro emulator and inspect screenshots after graphical changes.
Track source and tests with Git. Never publish or install on hardware without explicit approval.

## VS Code workflow
Use the checked-in VS Code tasks in the WSL window for graphical development.
Run Pebble: Run Unit Tests and Pebble: Build and Run (Ctrl+Shift+B) for changes.
For visual changes use Pebble: Build, Run and Preview and inspect the root
preview.png at 260 × 260. Use Pebble: Capture Screenshot for further checks
and Pebble: View Logs for diagnostics. Keep generated outputs out of Git.
If sandbox restrictions block the SDK or GUI, keep protections enabled,
run available checks and report which VS Code checks remain pending.

Create independent faces with new-watchface.py as described in README.md. Preserve each project UUID for updates.
