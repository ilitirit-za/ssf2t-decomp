#!/usr/bin/env python3
"""report.py: the high-score tables and the AI's statistics, from sync.py's database, as the page's STATS shows them.

High scores, for each setting (first to 5, first to 10) and each AI model (the newest first: a score is against one
AI, so none are put together across them): the series the player won, verified only, each player once (by player_id: their best series, under the name they
last played by), ranked by fewest rounds lost, then fastest time (the series' fight time, as the result screen
shows it), then the earliest; the top 20. The AI's statistics, for each model: series and players, the
series and rounds the AI won, its perfects, rounds a series and the fastest clear for each setting, and how the
rounds ended.

Writes stats.json (names, a short form of the player's id, their country as their most recent upload had it,
rounds lost, time, date; no addresses), and prints the same. With --publish it is put in the bucket too, as stats.json, where the replay Worker serves it
to the page (GET /stats.json), which fetches it as the game loads.

The tables count only the series played since the stats were last cleared (--reset: from now on), a time kept in
the archive as stats-since; the replays themselves are all kept.

Usage: report.py [--archive DIR] [--out FILE] [--top N] [--reset] [--publish]
"""

import argparse
import datetime
import json
import os
import sqlite3

ARCHIVE = os.path.expanduser("~/.local/share/ssf2t-replays")
SETTINGS = (5, 10)
LIFE_FULL = 144
SINCE = 0      # (series played before this, seconds since 1970, left out: main reads it from the archive's stats-since)


def clock(ms):
    """m:ss.mmm, or h:mm:ss.mmm from an hour (the browser's clockText)"""
    whole = max(0, int(round(ms)))
    seconds = whole // 1000
    hours, minutes = seconds // 3600, seconds // 60 % 60
    rest = "%02d.%03d" % (seconds % 60, whole % 1000)
    return ("%d:%02d:%s" % (hours, minutes, rest)) if hours else "%d:%s" % (minutes, rest)


def model_order(name):
    """a model's place, the newest last: yyMMdd.own-opponent.kind.vN (or the older yyMMdd.own-opponent.vN) by its
    day, then its number that day"""
    parts = name.split(".")
    number = parts[-1][1:] if len(parts) >= 3 and parts[-1][:1] == "v" else ""
    return (parts[0], int(number) if number.isdigit() else 0, name)


def board(db, first_to, model, names, countries, top):
    where, values = "status='verified' AND first_to=? AND winner=1 AND ai_version=? AND made>=?", [first_to, model, SINCE]
    best = {}
    for player_id, key, name, lost, ms, made in db.execute(
            "SELECT player_id, key, player_name, rounds_ai, series_ms, made FROM series WHERE " + where +
            " ORDER BY rounds_ai, series_ms, made", values):
        who = player_id or key    # (a series from before player ids: its own entry)
        if who not in best:
            best[who] = {"name": names.get(player_id, name), "player": (player_id or "")[:8],
                         "country": countries.get(player_id or key, ""), "rounds_lost": lost,
                         "time_ms": ms, "time": clock(ms),
                         "date": datetime.datetime.fromtimestamp(made, datetime.timezone.utc).strftime("%Y-%m-%d")}
    entries = list(best.values())[:top]
    for rank, entry in enumerate(entries, 1):
        entry["rank"] = rank
    return entries


def stats(db, model):
    where, values = "s.status='verified' AND s.ai_version=? AND s.made>=?", [model, SINCE]
    series, players, ai_series = db.execute(
        "SELECT COUNT(*), COUNT(DISTINCT COALESCE(player_id, key)), SUM(winner=2) FROM series s WHERE " + where,
        values).fetchone()
    rounds, ai_rounds, perfects, ko, time_out, drawn = db.execute(
        "SELECT COUNT(*), SUM(r.winner=2), SUM(r.winner=2 AND r.life_ai>=?), SUM(r.ending='ko'), SUM(r.ending='time'), "
        "SUM(r.ending IN ('draw', 'double ko')) FROM rounds r JOIN series s ON s.key=r.key WHERE " + where,
        [LIFE_FULL] + values).fetchone()
    out = {"series": series, "players": players,
           "ai_series_won": round(100.0 * (ai_series or 0) / series) if series else None,
           "ai_rounds_won": round(100.0 * (ai_rounds or 0) / rounds) if rounds else None,
           "ai_perfects": round(100.0 * (perfects or 0) / rounds) if rounds else None,
           "endings": {"ko": ko or 0, "time": time_out or 0, "draw": drawn or 0}}
    for first_to in SETTINGS:
        a_series, fastest = db.execute(
            "SELECT AVG(rounds_player + rounds_ai), MIN(CASE WHEN winner=1 THEN series_ms END) FROM series s WHERE "
            + where + " AND first_to=?", values + [first_to]).fetchone()
        out["ft%d" % first_to] = {"rounds_a_series": round(a_series, 1) if a_series else None,
                                  "fastest_clear": clock(fastest) if fastest else None}
    return out


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("--archive", default=ARCHIVE)
    ap.add_argument("--out", default=os.path.join(ARCHIVE, "stats.json"))
    ap.add_argument("--publish", action="store_true", help="put it in the bucket as stats.json, for the page")
    ap.add_argument("--top", type=int, default=20)
    ap.add_argument("--reset", action="store_true", help="clear the stats: count only series played from now on")
    args = ap.parse_args()
    global SINCE
    since_file = os.path.join(args.archive, "stats-since")
    if args.reset:
        with open(since_file, "w") as f:
            f.write("%d\n" % int(datetime.datetime.now(datetime.timezone.utc).timestamp()))
    if os.path.exists(since_file):
        SINCE = int(open(since_file).read().strip() or 0)
        print("counting the series played since %s" % datetime.datetime.fromtimestamp(SINCE, datetime.timezone.utc)
              .strftime("%Y-%m-%d %H:%M:%S UTC"))
    db = sqlite3.connect(os.path.join(args.archive, "replays.db"))
    # (the name each player last played by, from all their series against anything)
    names = {player_id: name for player_id, name in
             db.execute("SELECT player_id, player_name FROM series WHERE player_id IS NOT NULL ORDER BY made")}
    # (and the country of each player's most recent upload, by player_id, or the series' own before player ids)
    countries = {who: country for who, country in
                 db.execute("SELECT COALESCE(player_id, key), country FROM series WHERE country IS NOT NULL "
                            "AND country != '' ORDER BY uploaded")}
    models = sorted((row[0] for row in db.execute(
        "SELECT DISTINCT ai_version FROM series WHERE status='verified' AND ai_version IS NOT NULL AND made>=?",
        [SINCE])),
        key=model_order, reverse=True)
    out = {"generated": datetime.datetime.now(datetime.timezone.utc).isoformat(timespec="seconds"),
           "models": models,
           "boards": {str(first_to): {model: board(db, first_to, model, names, countries, args.top) for model in models}
                      for first_to in SETTINGS},
           "stats": {model: stats(db, model) for model in models}}
    with open(args.out, "w") as f:
        json.dump(out, f, indent=1)
    counts = dict(db.execute("SELECT COALESCE(status, 'unchecked'), COUNT(*) FROM series GROUP BY status").fetchall())
    print("replays: %s" % ", ".join("%s %d" % kv for kv in sorted(counts.items())))
    for first_to in SETTINGS:
        for model in models:
            entries = out["boards"][str(first_to)][model]
            print("\n== first to %d, %s" % (first_to, model))
            for entry in entries:
                print("  %2d. %-18s %-8s %2d rounds lost  %8s  %s" % (entry["rank"], entry["name"], entry["player"],
                      entry["rounds_lost"], entry["time"], entry["date"]))
            if not entries:
                print("  (no wins yet)")
    for model in models:
        print("\n== the AI's statistics, %s: %s" % (model, json.dumps(out["stats"][model])))
    print("\nwritten to %s" % args.out)
    if args.publish:
        import sync
        client, name = sync.bucket()
        client.upload_file(args.out, name, "stats.json", ExtraArgs={"ContentType": "application/json"})
        print("published to the bucket %s as stats.json" % name)


if __name__ == "__main__":
    main()
