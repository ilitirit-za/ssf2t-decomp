# Replay archive

The uploaded replays (`tools/replay-upload`'s bucket) downloaded, checked by playing them again, and kept in a SQLite
database, with high-score tables and statistics made from it.

- `sync.py` downloads each new object (gzipped, as uploaded) with its metadata: the sender's address, country and
  keyed hash, the page's build. Each replay not yet checked is played again by `ssf2t_replay_check`
  (`tools/replay_check.cpp`): the browser's own series run anew from the record's `ai_seed`, with only player 1's
  inputs from the file. Player 2's inputs and the state hashes must be what that makes, so a replay whose AI was not
  the model named, drawing from that seed, is rejected at the first frame it parts. The results are the
  replaying's, and the record is checked against them. A replay from before seeds were recorded is
  `unverifiable`, never scored. What it cannot tell is whether player 1 was a person.
- `report.py` writes `stats.json`: for each AI model and setting (first to 5, first to 10), the series the
  player won, each player once (by `player_id`, their best), ranked by fewest rounds lost, then fastest time. It has
  names, a short form of the player id, their country (from their latest upload), rounds lost, time and date, and no
  addresses. With
  `--publish` it goes into the bucket as `stats.json`, which the replay Worker serves (`GET /stats.json`) to the
  page's STATS screen, fetched as the game loads and kept for a day.

Each `sync.py` run first copies the database to `backups/replays-YYYYMMDD-HHMMSS-mmm.db` (SQLite's backup, whole
even while the database is in use) and keeps the newest 10. To restore one, copy it over `replays.db`.

The archive (`~/.local/share/ssf2t-replays`: `objects/`, `replays.db`, `backups/`) holds people's addresses and the game's
data: it is not in the repository.

## Set up

1. In the Cloudflare dashboard: R2, Manage R2 API Tokens, Create API token: Object Read & Write, for the bucket
   `ssf2t-replays` only (read: the replays; write: the published `stats.json`). Keep its Access Key ID and Secret Access Key.
2. Write them to `~/.config/ssf2t/r2.ini` (readable by you only: `chmod 600`):

   ```
   [r2]
   account_id = <the account id>
   access_key_id = <Access Key ID>
   secret_access_key = <Secret Access Key>
   bucket = ssf2t-replays
   ```
3. `python3 -m venv .venv && .venv/bin/pip install -r requirements.txt`, and build `ssf2t_replay_check` (the native
   build).

## Use

```
.venv/bin/python sync.py      # download what is new and check it (--recheck: everything again)
.venv/bin/python report.py --publish    # the tables, and stats.json into the bucket
```

The database: `series` (one row a replay: the upload, the check, the results), `matches`, `rounds` (each round's
winner, ending: ko, time, draw, double ko; its time, the lives left, the clock).
