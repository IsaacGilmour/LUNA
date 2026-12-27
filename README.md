# Moonwake for Pebble Round 2

Moonwake fills Gabbro's 260 × 260 round screen with the Moon. The watch
calculates the phase in UTC, reverses the ink at the curved shadow edge and
rotates the lunar view 180° for southern latitudes. This is a conventional
hemisphere view. The Moon's tilt in the local sky will vary.

* The date sits between sunrise on the left and sunset on the right. A sun
  moves along the arc once a minute. The solid segment shows elapsed daylight
  and the dotted segment shows remaining daylight. At night the arc is dotted
  and the sun disappears. If the location is unknown or the sun never crosses
  the horizon, only the date and weekday remain in this area.
* The Roboto clock follows the system 12/24-hour setting. Small event times
  use `a` and `p` in 12-hour mode. All times use the watch's time zone.
  The current lunar phase and illuminated percentage appear under the clock.
* HIGH and LOW show the next estimated high and low water within 24 hours,
  including events after midnight. The chevron over the waves points up
  when high water comes next and down when low water comes next. A dash
  means one event is missing. Without either event the tide row disappears.
* The battery symbol and percentage replace the weekday only below 15%
  reported charge. The date stays in place.

## Lunar calendar

The first line below the tides gives the next full moon and its local date.
On that date it shows the month's name and the local time of full moon,
even after the peak has passed. January through December use Wolf, Snow,
Worm, Pink, Flower, Strawberry, Buck, Sturgeon, Harvest, Hunter, Beaver
and Cold. September uses the fixed monthly name Harvest.

A **Blue Moon** is the second full moon in one local calendar month. It
appears as Blue Moon in the upcoming list. On the day itself, the phase
line says Blue Moon while the calendar still shows the monthly name and
time. For example, 31 December 2028 in the UK is both a Cold Moon and a
Blue Moon, with a lunar eclipse that day.

The last line shows the next solar or lunar eclipse worldwide, including
penumbral lunar eclipses. It reads “today” on the local date of greatest
eclipse. Visibility at the wearer's location is not calculated. The offline
tables in `src/c/calendar_data.h` cover events from 2001 through the
signed 32-bit watch time limit in January 2038.

**Use official local tide tables for navigation.** Moonwake estimates turns
from hourly modelled sea levels on a roughly 8 km grid. Harbour geometry,
estuaries, weather and small or double tides can significantly affect the
result. The times are interpolated estimates, even when shown to the minute.

## Location, connectivity and power

Allow Location and Internet in the Pebble app to see all four events.
PebbleKit JS requests a single phone position when the face opens, on
reconnection and when the watch changes day or UTC offset. It accepts a
fix up to 15 minutes old. After travelling, reopen the face to refresh
the location. There is no continuous tracking, timer polling or worker.

Only coordinates rounded to 0.01° are sent to the watch and to
`marine-api.open-meteo.com` over HTTPS. The phone fits peaks and troughs
to hourly sea levels, rejects model cells over 25 km away and sends up to
16 upcoming turns. The watch saves the last fix and forecast. A temporary
location failure leaves that cache intact. A new fix without a forecast
keeps old tides only at the same rounded coordinates. Denying location
clears the cache. The time and lunar phase always work offline.

## Sources

* The 2-bit surface resource in `resources/lunar.bin` is an orthographic
  projection of the near side from [NASA's CGI Moon Kit](https://science.nasa.gov/svs/cgi-moon-kit/)
  (Ernie Wright, NASA's Scientific Visualization Studio, LRO/LROC).
  Rows contain 65 bytes, with the leftmost sample in the low two bits.
* The lunar calculation uses the short phase-angle series from Jean Meeus,
  *Astronomical Algorithms*. The solar calculation follows
  [NOAA's solar equations](https://gml.noaa.gov/grad/solcalc/solareqns.PDF)
  with a 90.833° zenith and a level horizon.
* The calendar uses the full moon column from [NASA's phase tables](https://eclipse.gsfc.nasa.gov/phase/phases2001.html)
  and Fred Espenak and Jean Meeus's NASA catalogues of
  [solar](https://eclipse.gsfc.nasa.gov/SEcat5/SE2001-2100.html) and
  [lunar](https://eclipse.gsfc.nasa.gov/LEcat5/LE2001-2100.html) eclipses.
  Eclipse times are converted from dynamical to universal time using
  each record's ΔT. The watch converts these instants to local dates.
* [Open-Meteo Marine Weather API](https://open-meteo.com/en/docs/marine-weather-api)
  data is used under [CC BY 4.0](https://creativecommons.org/licenses/by/4.0/).
  Tide estimates use Météo-France SMOC currents and tides, generated using
  E.U. Copernicus Marine Service Information
  ([moi-00017](https://doi.org/10.48670/moi-00017),
  [moi-00016](https://doi.org/10.48670/moi-00016)).

## Start an independent watchface

Moonwake already has its own UUID. To create a different face, run the
following from the original template root in WSL with Python 3.9+ and Git 2.28+.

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

Use Pebble SDK 4.44, Bash, Node.js, a host C compiler and a graphical WSL session.
The VS Code WSL tasks add ~/.local/bin to PATH. IntelliSense expects the
C/C++ extension and the SDK under ~/.local/share/pebble-sdk/SDKs/current.
Build once to generate the SDK headers.

```sh
mkdir -p build
cc -std=c11 -Wall -Wextra -Werror -DHOST_TEST -Isrc/c tests/format.c src/c/format.c src/c/almanac.c -lm -o build/test-format
TZ=UTC build/test-format && node tests/tides.js
# Optional coastal example for the emulator (Portsmouth)
pebble emu-set-location --emulator gabbro 50.78 -1.10
pebble build && pebble install --emulator gabbro
# Once the face is visible
pebble screenshot --no-open --emulator gabbro preview.png
```

Ctrl+Shift+B builds and runs on the emulator. In Terminal → Run Task,
choose Pebble: Run Unit Tests or Pebble: Build, Run and Preview.
Inspect preview.png at 100% for alignment and clipping. Check midnight,
both clock formats and low/full charge. Separate tasks build, capture,
stream emulator logs, clean and analyse memory.

Edit src/c/main.c for lifecycle and services, view.c for layout, format.c
for text and almanac.c for astronomy and event selection. Phone-side code
lives in src/pkjs. Extend tests/format.c and tests/tides.js as appropriate.
See AGENTS.md and .agents/skills/pebble-watchface/SKILL.md for the workflow.

## Optional physical testing

Only after explicit approval, connect the intended watch in the Pebble
mobile app, enable Dev Connection and select Pebble: Check Account Login.
Use pebble login in WSL if necessary with the same account as the phone.
Select Pebble: Install on Physical Watch manually to build and install via
CloudPebble. Physical Watch Logs and Physical Watch Screenshot are separate
tasks. The latter writes physical-preview.png. Neither preview is tracked.
