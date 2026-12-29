# All the toys

One page that lists every techno and audio-visual thing lf1m has made, with Claude, GPT, Gemini or anything else:
https://bbs.floatbbs.net/tm/toys/

- **FM-1 sketches add themselves.** The page reads `../sketch/`, the list `tools/sketch_index.sh` remakes at every
  publish, each time it opens. Nothing to run, from any branch. In `toys.json`'s `sketches`, a `line` stands in for the
  sketch's own when that one is behind, and `links` adds to its card. A phone or coffee table version is linked by itself.
- **Every page leads back here.** `tools/way_back.py` puts "All the toys" at the top of a page without touching its
  firmware. Sketch publishes run it; for a page made another way: `python3 tools/way_back.py site site/NAME`.
- **Everything else** is one entry in `toys.json`. `by`, `when` and `says` are optional: fill them only from a source
  that shows them. `says` is lf1m's own words. The page is public: nothing about anyone's life, health or work.
- **`wait`** on an entry is how long the picture waits after the start, in milliseconds, for a page that begins empty.
- **Signed-in-only pieces** go in the `private` section: a name, a neutral line and the link (lf1m's choice, 2026-12-22).
- **Things with no page** go in the `missing` section, without a `url`.

After changing `toys.json` or `page.html`, on the machine that serves `site/`:

    python3 tools/toys.py site/toys                                                   # remake the page
    node tools/toys_check.mjs site/toys https://bbs.floatbbs.net/tm/toys/ [id ...]    # load the links, take pictures
    python3 tools/toys.py site/toys                                                   # again, with what the check found

A link that fails its check moves to the last section by itself.
