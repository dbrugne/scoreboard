#!/usr/bin/env python3
"""Renders the animations of lib/core/animations.cpp to GIFs and a page: preview/animations/index.html. Needs ffmpeg.

With the argument "right", the right team acts and the scores have two digits."""
import pathlib
import subprocess
import sys
import time

ROOT = pathlib.Path(__file__).resolve().parent.parent
OUT = ROOT / "preview" / "animations"
SCALE = 5
FPS = 25  # Must match kFrameMs in tools/animations.cpp.

# The verdicts and comments stay in the browser (localStorage); "Copy my review" puts them in the clipboard as text.
PAGE = """<!DOCTYPE html>
<html lang="en"><head><meta charset="utf-8"><title>Scoreboard animations</title>
<style>
body { background: #111; color: #eee; font: 15px/1.4 system-ui, sans-serif; margin: 24px 24px 220px; }
h1 { font-size: 22px; } h2 { margin-top: 32px; } p { color: #aaa; max-width: 70ch; }
.grid { display: grid; grid-template-columns: repeat(auto-fill, minmax(420px, 1fr)); gap: 20px; }
figure { margin: 0; background: #1c1c1c; border-radius: 8px; padding: 10px; border: 2px solid transparent; }
figure.keep { border-color: #2fbf71; } figure.drop { border-color: #d6453d; opacity: .55; }
img { width: 100%; image-rendering: pixelated; display: block; border-radius: 4px; }
figcaption { margin-top: 8px; } figcaption b { color: #ff4ba3; margin-right: 6px; } figcaption span { color: #888; float: right; }
.verdict { display: flex; gap: 8px; margin-top: 8px; }
button { flex: 1; padding: 8px; border: 1px solid #444; border-radius: 6px; background: #262626; color: #eee; font: inherit; cursor: pointer; }
figure.keep [data-verdict=keep] { background: #2fbf71; border-color: #2fbf71; color: #000; }
figure.drop [data-verdict=drop] { background: #d6453d; border-color: #d6453d; }
textarea { width: 100%; box-sizing: border-box; margin-top: 8px; min-height: 38px; padding: 8px; border: 1px solid #444; border-radius: 6px;
  background: #151515; color: #eee; font: inherit; resize: vertical; }
#bar { position: fixed; left: 0; right: 0; bottom: 0; background: #000; border-top: 1px solid #333; padding: 12px 24px; display: flex; gap: 16px; align-items: flex-start; }
#bar button { flex: none; background: #ff4ba3; border-color: #ff4ba3; color: #000; font-weight: 600; }
#bar div { flex: none; width: 190px; } #count { color: #aaa; margin-top: 8px; }
#review { margin: 0; height: 150px; font: 13px/1.4 ui-monospace, monospace; }
</style></head><body>
<h1>Scoreboard animations</h1>
<p>Each loop shows the screen before for 1 s, the animation, then the screen after for 1 s. The duration is that of the animation alone.
Mark each animation, add comments, then press "Copy my review" and paste the text in the conversation.</p>
<h2>Points</h2><div class="grid">@POINTS@</div>
<h2>Fouls</h2><div class="grid">@FOULS@</div>
<div id="bar"><div><button id="copy">Copy my review</button><div id="count"></div></div><textarea id="review" readonly></textarea></div>
<script>
const KEY = "scoreboard-animation-review";
const state = JSON.parse(localStorage.getItem(KEY) || "{}");
const figures = [...document.querySelectorAll("figure")];
const review = document.getElementById("review");

function refresh() {
  localStorage.setItem(KEY, JSON.stringify(state));
  const groups = { keep: [], drop: [], undecided: [] };
  for (const figure of figures) {
    const entry = state[figure.dataset.id] || {};
    figure.classList.toggle("keep", entry.verdict === "keep");
    figure.classList.toggle("drop", entry.verdict === "drop");
    const comment = (entry.comment || "").trim();
    groups[entry.verdict || "undecided"].push(figure.dataset.id + " " + figure.dataset.title + (comment ? ": " + comment : ""));
  }
  review.value = ["keep", "drop", "undecided"].filter(name => groups[name].length)
    .map(name => name.toUpperCase() + "\\n" + groups[name].map(line => "- " + line).join("\\n")).join("\\n\\n");
  document.getElementById("count").textContent =
    groups.keep.length + " kept, " + groups.drop.length + " dropped, " + groups.undecided.length + " undecided";
}

for (const figure of figures) {
  const id = figure.dataset.id;
  const comment = figure.querySelector("textarea");
  comment.value = (state[id] || {}).comment || "";
  comment.addEventListener("input", () => { state[id] = { ...state[id], comment: comment.value }; refresh(); });
  for (const button of figure.querySelectorAll("button")) {
    button.addEventListener("click", () => {
      const verdict = button.dataset.verdict;
      state[id] = { ...state[id], verdict: (state[id] || {}).verdict === verdict ? undefined : verdict };
      refresh();
    });
  }
}

document.getElementById("copy").addEventListener("click", async event => {
  try { await navigator.clipboard.writeText(review.value); }
  catch { review.select(); document.execCommand("copy"); }
  event.target.textContent = "Copied";
  setTimeout(() => { event.target.textContent = "Copy my review"; }, 1500);
});
refresh();
</script>
</body></html>
"""


def main():
    subprocess.run([str(ROOT / ".venv" / "bin" / "pio"), "run", "-e", "animations", "-s"], check=True, cwd=ROOT)
    subprocess.run([str(ROOT / ".pio" / "build" / "animations" / "program"), *sys.argv[1:]], check=True, cwd=ROOT)
    cards = {"point": [], "foul": []}
    stamp = int(time.time())  # Keeps the browser from showing the GIFs of an earlier run.
    for line in (OUT / "manifest.tsv").read_text().splitlines():
        ident, kind, title, duration = line.split("\t")
        raw = OUT / f"{ident}.rgb"
        subprocess.run(
            ["ffmpeg", "-v", "error", "-y", "-f", "rawvideo", "-pix_fmt", "rgb24", "-s", "128x64", "-r", str(FPS), "-i", str(raw),
             "-vf", f"scale=iw*{SCALE}:ih*{SCALE}:flags=neighbor,split[a][b];[a]palettegen=stats_mode=diff[p];[b][p]paletteuse=dither=none",
             str(OUT / f"{ident}.gif")], check=True)
        raw.unlink()
        cards[kind].append(
            f'<figure data-id="{ident}" data-title="{title}"><img src="{ident}.gif?v={stamp}" alt="{title}">'
            f'<figcaption><b>{ident}</b> {title} <span>{int(duration) / 1000:.1f} s</span></figcaption>'
            f'<div class="verdict"><button data-verdict="keep">Keep</button><button data-verdict="drop">Drop</button></div>'
            f'<textarea placeholder="Comment"></textarea></figure>')
    page = PAGE.replace("@POINTS@", "".join(cards["point"])).replace("@FOULS@", "".join(cards["foul"]))
    (OUT / "index.html").write_text(page)
    print(OUT / "index.html")


if __name__ == "__main__":
    main()
