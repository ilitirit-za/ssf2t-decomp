#!/usr/bin/env python3
"""sync.py: the uploaded replays (tools/replay-upload's bucket) brought down, checked and kept in a database.

Each object not seen before is downloaded (gzipped, as uploaded) into the archive's objects/ folder with its upload
metadata (the sender's address and country, its hash, the page's build). Each replay not yet checked, or checked by
an older checker, is played again by ssf2t_replay_check (tools/replay_check.cpp): the series anew from its record's
seed with player 1's inputs, player 2's and the state hashes held against the file's, the results its own. Its
status (verified, rejected, unverifiable), the results and every match and round go into replays.db.

The archive and the database hold people's addresses and the game's play: they are kept outside the repository.

Credentials: an R2 API token with read access to the bucket, in ~/.config/ssf2t/r2.ini:
    [r2]
    account_id = ...
    access_key_id = ...
    secret_access_key = ...
    bucket = ssf2t-replays

Before anything is written, the database is copied to backups/replays-YYYYMMDD-HHMMSS-mmm.db (SQLite's own backup,
whole even while it is in use), the newest BACKUPS_KEPT kept.

Usage: sync.py [--archive DIR] [--recheck] [--no-download]
"""

import argparse
import configparser
import glob
import datetime
import gzip
import json
import os
import sqlite3
import subprocess
import sys
import tempfile

HERE = os.path.dirname(os.path.abspath(__file__))
REPO = os.path.abspath(os.path.join(HERE, "..", ".."))
ARCHIVE = os.path.expanduser("~/.local/share/ssf2t-replays")
CREDENTIALS = os.path.expanduser("~/.config/ssf2t/r2.ini")
CHECKER = os.path.join(REPO, "build", "bin", "ssf2t_replay_check")
ASSETS = os.path.expanduser("~/.local/share/ssf2t-decomp/ssf2t/assets")
MODELS = os.path.join(REPO, "ports", "web", "neural")
STAGE_PACK = os.path.expanduser("~/.local/share/ssf2t-decomp/ssf2t/assets-web/stage_poc.bin")
BACKUPS_KEPT = 10

SCHEMA = """
CREATE TABLE IF NOT EXISTS series (
    key TEXT PRIMARY KEY,            -- the object's name in the bucket (replays/<sha256>.ssf2trp.gz)
    uploaded TEXT, size INTEGER,     -- the upload's time (UTC, ISO) and the gzipped size
    ip TEXT, country TEXT, sender TEXT, page TEXT,    -- the sender's address, country, keyed hash; the page's build
    metadata TEXT,                   -- all the object's metadata, as JSON
    status TEXT,                     -- verified, rejected, unverifiable; NULL not yet checked
    problems TEXT,                   -- what the check found, as a JSON list
    checker TEXT, checked TEXT,      -- the checker's build and when it ran
    player_name TEXT, player_id TEXT, ai_version TEXT, ai_seed TEXT, app_version TEXT, stage TEXT,
    made INTEGER, frames INTEGER, hashes_checked INTEGER,
    first_to INTEGER, winner INTEGER,             -- 1 the player, 2 the AI
    games_player INTEGER, games_ai INTEGER, rounds_player INTEGER, rounds_ai INTEGER,
    series_frames INTEGER, series_ms INTEGER      -- the series' fight time, as the result screen shows it
);
CREATE TABLE IF NOT EXISTS matches (
    key TEXT REFERENCES series(key), number INTEGER, winner INTEGER,
    rounds_player INTEGER, rounds_ai INTEGER, frames INTEGER,
    PRIMARY KEY (key, number)
);
CREATE TABLE IF NOT EXISTS rounds (
    key TEXT REFERENCES series(key), match INTEGER, number INTEGER, winner INTEGER,   -- winner 0 a drawn round
    ending TEXT, fight_frames INTEGER, life_player INTEGER, life_ai INTEGER, clock INTEGER,
    PRIMARY KEY (key, match, number)
);
CREATE INDEX IF NOT EXISTS series_scores ON series (status, ai_version, first_to, winner);
"""


def bucket():
    import boto3
    if not os.path.exists(CREDENTIALS):
        sys.exit("no credentials: %s (see sync.py's notes)" % CREDENTIALS)
    text = open(CREDENTIALS).read()
    config = configparser.ConfigParser()
    # (the [r2] line may be left out: the file is then all of it)
    config.read_string(text if text.lstrip().startswith("[") else "[r2]\n" + text)
    r2 = config["r2"]
    client = boto3.client("s3", endpoint_url="https://%s.r2.cloudflarestorage.com" % r2["account_id"],
                          aws_access_key_id=r2["access_key_id"], aws_secret_access_key=r2["secret_access_key"],
                          region_name="auto")
    return client, r2.get("bucket", "ssf2t-replays")


def checker_version():
    """the checker's own version (its CHECK_VERSION): a replay checked by an older one is checked again"""
    return "v" + subprocess.run([CHECKER, "--version"], capture_output=True, text=True, check=True).stdout.strip()


def backup(db, archive):
    """the database as it is now, copied to backups/ with the time in its name; the newest BACKUPS_KEPT kept"""
    folder = os.path.join(archive, "backups")
    os.makedirs(folder, exist_ok=True)
    stamp = datetime.datetime.now().strftime("%Y%m%d-%H%M%S-%f")[:-3]    # (to the millisecond: two runs never share one)
    path = os.path.join(folder, "replays-%s.db" % stamp)
    copy = sqlite3.connect(path)
    with copy:
        db.backup(copy)
    copy.close()
    kept = sorted(glob.glob(os.path.join(folder, "replays-*.db")))
    for old in kept[:-BACKUPS_KEPT]:
        os.remove(old)
    return path, min(len(kept), BACKUPS_KEPT)


def download(db, archive):
    client, name = bucket()
    known = {row[0] for row in db.execute("SELECT key FROM series")}
    fresh = 0
    for page in client.get_paginator("list_objects_v2").paginate(Bucket=name, Prefix="replays/"):
        for item in page.get("Contents", []):
            key = item["Key"]
            if key in known:
                continue
            path = os.path.join(archive, "objects", os.path.basename(key))
            client.download_file(name, key, path)
            meta = client.head_object(Bucket=name, Key=key).get("Metadata", {})
            db.execute("INSERT INTO series (key, uploaded, size, ip, country, sender, page, metadata) "
                       "VALUES (?, ?, ?, ?, ?, ?, ?, ?)",
                       (key, meta.get("uploaded") or item["LastModified"].isoformat(), item["Size"], meta.get("ip"),
                        meta.get("country"), meta.get("sender"), meta.get("page"), json.dumps(meta, sort_keys=True)))
            fresh += 1
    db.commit()
    return fresh


def check(db, archive, recheck):
    version = checker_version()
    rows = db.execute("SELECT key FROM series WHERE status IS NULL OR checker IS NOT ?" + ("" if not recheck else " OR 1"),
                      (version,)).fetchall()
    tally = {}
    for (key,) in rows:
        path = os.path.join(archive, "objects", os.path.basename(key))
        with tempfile.NamedTemporaryFile(suffix=".ssf2trp") as unpacked:
            unpacked.write(gzip.decompress(open(path, "rb").read()))
            unpacked.flush()
            done = subprocess.run([CHECKER, "--assets", ASSETS, "--models", MODELS, "--stage-pack", STAGE_PACK,
                                   unpacked.name], capture_output=True, text=True)
        try:
            found = json.loads(done.stdout.strip().splitlines()[-1])
        except (ValueError, IndexError):
            found = {"status": "unverifiable", "problems": ["the checker gave no answer: " + done.stderr[-300:]]}
        record = found.get("record", {})
        results = found.get("results", {})
        games = results.get("games", [None, None])
        rounds = results.get("rounds", [None, None])
        db.execute("UPDATE series SET status=?, problems=?, checker=?, checked=?, player_name=?, player_id=?, "
                   "ai_version=?, ai_seed=?, app_version=?, stage=?, made=?, frames=?, hashes_checked=?, first_to=?, "
                   "winner=?, games_player=?, games_ai=?, rounds_player=?, rounds_ai=?, series_frames=?, series_ms=? "
                   "WHERE key=?",
                   (found.get("status"), json.dumps(found.get("problems", [])), version,
                    datetime.datetime.now(datetime.timezone.utc).isoformat(timespec="seconds"),
                    found.get("player"), record.get("player_id"), record.get("ai_version"), record.get("ai_seed"),
                    record.get("app_version"), record.get("stage"), found.get("made"), found.get("frames"),
                    found.get("hashes_checked"), results.get("first_to"), results.get("winner"), games[0], games[1],
                    rounds[0], rounds[1], results.get("series_frames"), results.get("series_ms"), key))
        db.execute("DELETE FROM matches WHERE key=?", (key,))
        db.execute("DELETE FROM rounds WHERE key=?", (key,))
        for number, match in enumerate(found.get("matches", []), 1):
            db.execute("INSERT INTO matches VALUES (?, ?, ?, ?, ?, ?)",
                       (key, number, match["winner"], match["rounds"][0], match["rounds"][1], match["frames"]))
        for one in found.get("rounds", []):
            db.execute("INSERT INTO rounds VALUES (?, ?, ?, ?, ?, ?, ?, ?, ?)",
                       (key, one["match"], one["number"], one["winner"], one["ending"], one["fight_frames"],
                        one["life"][0], one["life"][1], one["clock"]))
        db.commit()
        tally[found.get("status")] = tally.get(found.get("status"), 0) + 1
    return tally


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--archive", default=ARCHIVE)
    ap.add_argument("--recheck", action="store_true", help="check every replay again")
    ap.add_argument("--no-download", action="store_true", help="only check what is already here")
    args = ap.parse_args()
    os.makedirs(os.path.join(args.archive, "objects"), exist_ok=True)
    if not os.path.exists(CHECKER):
        sys.exit("no checker: build ssf2t_replay_check (%s)" % CHECKER)
    db = sqlite3.connect(os.path.join(args.archive, "replays.db"))
    path, kept = backup(db, args.archive)
    print("backed up to %s (%d kept)" % (path, kept))
    db.executescript(SCHEMA)
    fresh = 0 if args.no_download else download(db, args.archive)
    tally = check(db, args.archive, args.recheck)
    print("%d downloaded; checked: %s" % (fresh, ", ".join("%s %d" % kv for kv in sorted(tally.items())) or "none"))


if __name__ == "__main__":
    main()
