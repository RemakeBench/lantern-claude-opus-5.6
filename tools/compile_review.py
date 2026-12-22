"""Compiles docs/review-<N>/part-*.md into docs/review-<N>.md with a score summary: python tools/compile_review.py N "times" """
import re, sys, glob
N = int(sys.argv[1]); when = sys.argv[2]; S = {}; parts = sorted(glob.glob(f'docs/review-{N}/part-*.md')); body = []
for p in parts:
    t = open(p).read(); body.append(f"## Part {p[-4]}\n\n{t.strip()}\n")
    for l in t.splitlines():
        c = [x.strip().strip('`*') for x in l.strip().strip('|').split('|')]
        if l.startswith('|') and len(c) >= 4 and re.fullmatch(r'[a-z_0-9]+', c[0]) and re.fullmatch(r'[0-5](\.\d+)?', c[1]): S[c[0]] = float(c[1])
want = [l.split('\t')[0] for l in open('tools/survey.tsv') if l.strip() and l[0] != '#'] + ['fx_dust_shafts', 'fx_mist']
miss = [w for w in want if w not in S]; low = {k: v for k, v in S.items() if v < 4}; ok = not low and not miss
o = [f"# Review round {N} ({when}): {'PASSED' if ok else 'FAILED'}", "", f"{len(S)} families scored, {len(S) - len(low)} at 4 or higher, mean {sum(S.values()) / len(S):.2f}." + (f" Not scored: {', '.join(miss)}." if miss else ""), ""]
if low: o += ["Below 4: " + ", ".join(f"{k} {v:g}" for k, v in sorted(low.items(), key=lambda x: x[1])) + ".", ""]
o += ["New reviewers, same brief, no access to earlier rounds. Parts below are unedited.", ""] + body
open(f'docs/review-{N}.md', 'w').write("\n".join(o)); print("\n".join(o[:6])[:3000])
