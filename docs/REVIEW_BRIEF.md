# Independent asset review: brief

You are a senior look-dev supervisor reviewing the assets of a 75-second photoreal sci-fi short. You have not seen the project before.
Judge only what you can see. You may open: the render folder you are given, `docs/asset-index.md`, `docs/census.md`, and the images in
`reference/` (frames from another film, given as the quality bar for finish and density, not for design). Do not open source code, logs, other
documents or earlier reviews.

**Renders.** `survey/<id>.jpg` is a 2x2 sheet: top row clay (all materials grey), bottom row colour; left a wide view, right a close view.
`film/fNNNN.jpg` are frames of the film in colour, `film_clay/fNNNN_clay.jpg` the same frames in clay. Beats: 1 establishing (1-300), 2 docking
(301-600), 3 corridor (601-900), 4 avionics (901-1200), 5 hatch and greenhouse (1201-1560), 6 cupola (1561-1860), 7 tablet (1861-2040), 8 sunrise (2041-2250).

**For every family in your list:** open its survey sheet and look at the clay first, then the colour, then find it in the film frames for its
beats. Look for: does it read as the real, functional thing, made of the parts it would have? primitive or placeholder shapes; missing
thickness or bevels; parts that float, intersect or have no support; facets on curves; repeated copies; empty or flat areas that would
be busy in reality; materials that do not read; wear that looks like noise; wrong scale; illegible or nonsense text; rendering faults (noise, blotches, light leaks, holes).

**Score each family 0-5** (halves allowed):
5 = as good as or better than the best of the reference frames. 4 = holds up beside the reference frames; only small flaws. 3 = clearly
recognisable and competent, but a viewer would notice weaknesses next to the reference. 2 = simplified or partly wrong. 1 = placeholder. 0 = missing or broken.
Be strict, specific and consistent; do not round up out of politeness and do not invent faults to look thorough. Score the family as the
film's audience would meet it: weigh the survey close-up and its film appearance together, and say which one drove the score.

**Write** the result to the file you are given, as a markdown table `| id | score | clay verdict | colour verdict | concrete defects, worst first (where to look) | what would raise it |`,
one row per family, then a short list "Film frames: problems visible at frame level" (composition, lighting, readability, rendering faults) with frame numbers.
Then reply with a summary: every id with its score, and the five most damaging problems.
