# Coffee table mode

A toy with one big dial and four buttons, for leaving on the table: https://bbs.floatbbs.net/tm/coffee/
(`?toy=platter` opens on that one). The ask came from a friend of lf1m's who found the toys' own pages confusing, and
from lf1m's own "coffee-table tweaks" (2026-12-23). The five controls are those of a Philips Hue tap dial switch.

- **Dial:** from far off to close up. It moves some twenty of the toy's values at once. In the middle the toy is as it is on its own page.
- **Tap a button:** another mood, slid over to. The mood that is on, tapped again: other bars or another buzz, same sounds.
  SINE WALL has moods of its own (its sound EIGHT MOODS; by itself it stays in THE WALL): its buttons are Still, Morning, Engine and Wire, and it goes on to others by itself
  (no button is lit in the four without one). Built from the sources before that, it has the four older sounds.
- **Hold a button:** lean on it. SINE WALL loses its kick, PLATTER is held to the red line. Let go: back on the beat.
- **Left alone** for 45 seconds, the dial wanders slowly round where the hand left it. Right down stays right down.

Nothing in a toy's sources or firmware changes: `coffee.h` and the toy's `web.c` are compiled into a browser build of their
own (fm1-base's `APP_WEB`), and this page has its own copy of each toy. A new build of the toy reaches it when it is built again.

## Another toy

Write `toys/NAME/web.c` (copy PLATTER's: which four sounds, what the dial moves, what may only change on the one, what a held button
does) and give it an entry in `TOYS` in `index.html`.

## Build, check, publish

    coffee/build.sh                                         # build/coffee/site
    node coffee/tests/check.mjs build/coffee/site platter   # without ears: every quarter of the dial another sound, no clipping...
    node coffee/tests/table.mjs build/coffee/site platter 2 # what the dial does, in numbers
    coffee/publish.sh ~/projects/techno-firmware/site       # on float-box, from a worktree of its own

## A real dial

The page answers to `window.coffee`: `turn(-1..1)`, `tap(0..3)`, `lean(true | false)`, and `event(message)`, which takes what Zigbee2MQTT
says about a Hue tap dial switch as it is (`{ action: "dial_rotate_right_step", action_step_size: 16 }`, `{ action: "button_2_press_release" }`).
Something still has to carry the messages from the hub to the page; that is not here, and no real switch has been tried.
