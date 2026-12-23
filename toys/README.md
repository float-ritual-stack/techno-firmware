# All the toys

One page that lists every techno and audio-visual thing lf1m has made, with Claude, GPT, Gemini or anything else:
https://bbs.floatbbs.net/tm/toys/

- **FM-1 sketches add themselves.** The page reads `../sketch/`, the list `tools/sketch_index.sh` remakes at every
  publish, each time it opens. Nothing to run, from any branch.
- **Everything else** is one entry in `toys.json`. `by`, `when` and `says` are optional: fill them only from a source
  that shows them. `says` is lf1m's own words. The page is public: nothing about anyone's life, health or work.
- **Held:** sections marked `held` (signed-in-only pieces, things with no page) and the quotes stay off the page
  unless `tools/toys.py` gets `--held`. Use it only once lf1m has said yes to naming them in public.
- **Things with no page** go in the `missing` section, without a `url`.

After changing `toys.json` or `page.html`, on the machine that serves `site/`:

    python3 tools/toys.py site/toys                                                   # remake the page
    node tools/toys_check.mjs site/toys https://bbs.floatbbs.net/tm/toys/ [id ...]    # load the links, take pictures
    python3 tools/toys.py site/toys                                                   # again, with what the check found

A link that fails its check moves to the last section by itself.
