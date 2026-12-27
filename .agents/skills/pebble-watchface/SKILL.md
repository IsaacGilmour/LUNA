---
name: pebble-watchface
description: Use for designing, coding, building and visually testing this Pebble Round 2 watchface.
---
Project adaptation of the workflow described at https://github.com/coredevices/pebble-watchface-agent-skill

Read AGENTS.md. Check API signatures and platform support via https://developer.repebble.com/llms.txt and the installed Gabbro headers.
Plan around the circular edge and widest text. Use native C and system fonts.
Run the README checks after each change. Inspect actual emulator captures at 260 by 260 for clipping, contrast and alignment. Exercise 12/24-hour settings, midnight and low/full charge. Correct issues and repeat. If blocked, record failures and leave visual verification pending.
Never publish or deploy to hardware without explicit approval.
