"""
Tells the friends' Discord that a new build is on itch, with the patch notes they have not seen yet (2026-12-06).

    python Tools/announce_discord.py <build stamp>            # post, then remember what was announced
    python Tools/announce_discord.py <build stamp> --dry-run  # print what it would post, change nothing

publish_itch.ps1 runs this after a successful push. Files beside this script:
  discord_webhook.txt   the channel's webhook URL. Secret (anyone with it can post there), so it is gitignored.
  discord_role.txt      optional: the ID of the role to ping (e.g. @crawlers). Empty or missing = no ping.
  discord_last_note.txt the newest patch-note id already announced. Only newer notes are posted.

Notes come from Content/DCC/Data/PatchNotes.json (the main menu's NOTES), newest first, ids sort by date.
"""
import json
import sys
import time
import urllib.error
import urllib.request
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parent
NOTES = ROOT / "Content" / "DCC" / "Data" / "PatchNotes.json"
ITCH_PAGE = "https://zoebubble.itch.io/dungeon-crawler-denver"
COLOUR = 0xF2A33A                 # the HUD's amber
MESSAGE_BUDGET = 5600             # Discord allows 6000 characters of embeds per message; keep a margin
DESC_LIMIT = 4000                 # and 4096 per embed description


def read(name):
    p = HERE / name
    return p.read_text(encoding="utf-8").strip() if p.exists() else ""


def new_notes(last_id):
    notes = json.loads(NOTES.read_text(encoding="utf-8"))["notes"]
    return [n for n in notes if n["id"] > last_id] if last_id else notes[:1]


def embed_for(note):
    text = "\n".join(f"• {line}" for line in note["lines"])
    if len(text) > DESC_LIMIT:
        text = text[:DESC_LIMIT - 40].rsplit("\n", 1)[0] + "\n• ...and more under NOTES in the main menu."
    return {"title": note["title"], "description": text, "color": COLOUR}


def size(e):
    return len(e["title"]) + len(e["description"])


def messages(stamp, notes, role):
    """Oldest note first, packed into as few posts as Discord's limits allow. Only the first post pings."""
    ping = f"<@&{role}> " if role else ""
    head = (f"{ping}**Dungeon Crawler Denver build {stamp} is on itch.** "
            f"Open the itch app to update; everyone needs the same build to play together.\n{ITCH_PAGE}")
    posts, batch, used = [], [], 0
    for e in (embed_for(n) for n in reversed(notes)):
        if batch and (used + size(e) > MESSAGE_BUDGET or len(batch) == 10):
            posts.append(batch)
            batch, used = [], 0
        batch.append(e)
        used += size(e)
    if batch:
        posts.append(batch)
    if not posts:
        posts = [[]]
    out = []
    for i, embeds in enumerate(posts):
        body = {"username": "The System", "embeds": embeds,
                "allowed_mentions": {"parse": [], "roles": [role] if (role and i == 0) else []}}
        if i == 0:
            body["content"] = head
        out.append(body)
    return out


def post(url, body):
    data = json.dumps(body).encode("utf-8")
    for attempt in range(4):
        req = urllib.request.Request(url + "?wait=true", data=data, method="POST",
                                     headers={"Content-Type": "application/json", "User-Agent": "DCD-release-notes/1.0"})
        try:
            with urllib.request.urlopen(req, timeout=30) as r:
                return r.status
        except urllib.error.HTTPError as e:
            if e.code == 429:   # rate limited: Discord says how long to wait
                wait = float(json.loads(e.read() or b"{}").get("retry_after", 2))
                time.sleep(wait + 0.5)
                continue
            raise RuntimeError(f"Discord refused the post: {e.code} {e.read()[:300]!r}")
    raise RuntimeError("Discord kept rate-limiting the post")


def main():
    args = [a for a in sys.argv[1:] if not a.startswith("--")]
    dry = "--dry-run" in sys.argv
    if not args:
        print(__doc__)
        return 2
    stamp = args[0]
    url, role, last = read("discord_webhook.txt"), read("discord_role.txt"), read("discord_last_note.txt")
    notes = new_notes(last)
    bodies = messages(stamp, notes, role)
    if dry:
        print(json.dumps(bodies, indent=2, ensure_ascii=False))
        print(f"\n{len(bodies)} post(s), {len(notes)} note(s), ping role: {role or 'none'}")
        return 0
    if not url:
        print("No Tools/discord_webhook.txt, so nothing was posted.")
        return 1
    for b in bodies:
        post(url, b)
        time.sleep(1.0)
    if notes:
        (HERE / "discord_last_note.txt").write_text(notes[0]["id"] + "\n", encoding="utf-8")
    print(f"Announced build {stamp} on Discord: {len(bodies)} post(s), {len(notes)} note(s).")
    return 0


if __name__ == "__main__":
    sys.exit(main())
