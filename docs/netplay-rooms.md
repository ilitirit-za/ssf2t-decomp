# Netplay rooms: design note

Serverless private rooms of up to eight players (`netplay/include/netplay/room.h`). The host's game is the
authority; every match is played directly between its two players; spectators replay the players' confirmed inputs.
No server, relay or lobby of the project's exists. This note covers the wire protocol and the state machines; the
README covers use.

## One socket

The game opens one UDP socket (port 47744 when free, `udp_transport::open_preferring`) and shares it through
`mux_transport`, by the first bytes of each datagram:

| side      | recognised by                              | used by                                   |
|-----------|--------------------------------------------|-------------------------------------------|
| `room()`  | magic "S2NR" (bytes 0-3)                   | `rooms::room`                             |
| `stun()`  | cookie 0x2112A442 at bytes 4-7, first two bits zero, length matches | `stun::client`   |
| `session()` | anything else (the rollback engine's "S2NP") | the match's `session`                  |

Port mapping (PCP, NAT-PMP, UPnP) uses sockets of its own on a thread of its own: it maps the game socket's port.

## Address discovery (`discovery.h`)

1. Port mapping (`port_mapping.h`): PCP MAP, NAT-PMP external-address and map requests to the gateway's port 5351, and
   SSDP M-SEARCH to 239.255.255.250:1900, all sent together at 0, 250 and 600 ms. First PCP or NAT-PMP success wins;
   an IGD found by SSDP is used if neither answers within 300 ms of it (description over HTTP, then SOAP
   `AddPortMapping`, trying the next external port on error 718, a permanent lease on 725, then
   `GetExternalIPAddress`). At most 1 s without any router feature; renewed at half the lifetime; deleted when the
   `discovery` (its `async_port_mapping`) is destroyed.
2. STUN (`stun.h`), only when nothing was mapped and STUN is allowed: binding requests over the game socket to each
   server at 0, 300 and 900 ms, given up at 1.5 s. Server names are resolved on a thread. Two servers on different
   hosts seeing the same address: endpoint-independent mapping (`nat_kind::cone`); different: `nat_kind::symmetric`;
   the mapped address equal to a local one: `nat_kind::open`.
3. LAN: the addresses of the interfaces that route toward 8.8.8.8 and 2001:4860:4860::8888 (no datagram sent).

The candidates are: given ones, the mapped address, the STUN address, then the LAN addresses.

## Invite code (`invite_code.h`)

`ssf2t1:` + Crockford base32 of: `u8 version (1)`, `u32 game_id`, `16 bytes secret`, `u32 expiry (Unix s)`,
`u8 flags (0)`, `u8 count`, count x (`u8 family 4|6`, 4 or 16 address bytes, `u16 port`), `u32 checksum`
(SipHash-2-4 under a fixed public key, low 32 bits). Little-endian. Refusals: not_a_code, malformed, bad_checksum,
newer_version, wrong_game, expired, no_candidates.

## Room datagrams (`room_protocol.h`)

`u32 magic "S2NR"`, `u8 version (1)`, `u8 kind`, fields, `u64 tag` = SipHash-2-4(room secret, all bytes before it).
Integers little-endian; text = `u8 length` + bytes (printable only); list = `u8 count` + items; `inputs` =
`u16 frames` + frames x `frame_bytes`. `token` is the member's own 64-bit secret given in its welcome; the host sends it
back in everything it sends that member, and the member puts it in everything it sends the host.

| kind | from -> to | fields |
|------|-----------|--------|
| 1 join | member -> every host candidate | nonce u64, game_id u32, flags u8 (1: spectator only), nat u8, input_delay u8, name, candidates |
| 2 welcome | host -> joiner | nonce, member (its id), token, options u32, name (host's) |
| 3 refuse | host -> joiner | nonce, reason (1 full, 2 wrong game, 3 closed, 4 banned) |
| 4 heartbeat | member -> host | member, token |
| 5 roster | host -> all, each second and on change | token, revision u32, champion, match_id u32 (0: none), members (id, flags: 1 spectator only, 2 host, 4 playing; nat; wins u16; name), queue (ids), pairs (pair_state of each pair of members in id order: (0,1),(0,2)...) |
| 6 leave | member -> host | member, token |
| 7 closed | host -> member | token, reason (0 host left, 1 kicked) |
| 8 introduce | host -> both members of a pair | token, other, pair_key u64, candidates (the other's) |
| 9 probe / 10 probe_reply | member -> member | pair_key, member (sender), other (receiver), probe_nonce u32 (sender's ms clock, echoed: the round trip) |
| 11 pair_report | member -> host | member, token, other, reason (pair_state 2 direct / 3 failed), rtt_ms u16, via (address that answered) |
| 12 match_start | host -> each player | token, match_id, side, other (opponent), options u32, checksum_interval u8, candidates (opponent's) |
| 13 match_ack | player -> host | member, token, match_id |
| 14 match_watch | host -> every other member | token, match_id, players[2], options, checksum_interval |
| 15 stream | player -> host | member, token, match_id, start i32, frame_bytes u8, inputs (<= 120 frames), checksums (<= 8 x (frame i32, value u64)) |
| 16 stream_ack | host -> player | token, match_id, inputs_through i32, checksums_through i32 |
| 17 feed | host -> spectator | token, match_id, start, frame_bytes, inputs, checksums |
| 18 feed_ack | spectator -> host | member, token, match_id, inputs_through, checksums_through |
| 19 match_result | player -> host | member, token, match_id, reason (outcome), frames i32 (frames played), checksum u64 |
| 20 match_end | host -> all (three times) | token, match_id, winner, loser (0xFF: none), reason (outcome), frames (the last frame) |
| 21 notice | host -> all | token, reason (0 pair skipped, 1 champion steps down, 2 desync, 3 info), member, other, text |
| 22 desync_report | spectator -> host | member, token, match_id, frames (the frame that differed) |
| 23 attachment | member -> host (its own), host -> member (another's) | member, token, other (whose), total, offset, blob |
| 24 attachment_ack | either way | member, token, other (whose), offset (the bytes the receiver has) |

Outcomes: 0 side 0 won, 1 side 1 won, 2 opponent left (the sender wins), 3 desync, 4 no connection (the pair is marked
failed), 5 aborted. Pair states: 0 unknown, 1 probing, 2 direct, 3 failed, 4 self.

Reliability is by repetition: join every 250 ms until welcomed or refused (10 s: failed); introductions every 500 ms
while the pair is probing; pair reports every second until the roster shows the pair resolved; match_start every
200 ms until acknowledged (a stream also acknowledges it; 6 s: aborted); match_watch every 200 ms until a feed_ack;
stream every 50 ms while anything is unacknowledged (each datagram the oldest unacknowledged frames, so the highest
frame received acknowledges all before it); feed at once on new frames and every 200 ms while unacknowledged;
match_result every 300 ms (once the stream is acknowledged through the last frame, or after 3 s) until match_end.

## The host (`host_core`)

Members: the host itself is member 0 (its own `member_core`, joined through two in-memory queues instead of the
socket); joiners get the lowest free id 1..254. A join is checked: tag, game id, banned address, capacity (8). A
member not heard from for 6 s is removed (it loses a match it is playing). A kick sends `closed(kicked)` and bans the
member's IP address for the room's life. `leave()` on the host sends `closed(host left)` three times to everyone.

Pairs: on a join, every pair of the new member and an existing one is introduced (a random pair_key). A pair is
`direct` on the first direct report from either side, `failed` when both report failure or 10 s pass.

Queue (winner stays): eligible members (not spectator only) join the queue's end. With no match on and the
intermission (2 s) over, and not held (`hold_matches`):

1. If the champion has no possible challenger (every pair with the queue failed), it steps down to the queue's end
   (notice).
2. Order = champion (if any), then the queue. The first pair (a, b) in that order, a before b, that is `direct`
   starts; a `failed` pair is skipped with a notice (once per pair); a pair still probing stops the search (wait).
3. The champion keeps its side; otherwise the earlier is side 0. Both leave the queue; everyone else present watches.

Match states: starting (match_start until both acknowledge) -> running (stream frames logged, forwarded) -> ended.
Results: a player's `opponent_left` wins it for the sender; `no_connection` voids it and fails the pair; `desync` or
`aborted` voids it; two agreeing wins decide; disagreeing ones void it; a single win stands after 2 s. A player removed
mid-match loses. On a win: the winner's wins + 1, the winner is champion, the loser goes to the queue's end. Void: the
champion stays, the other player(s) go to the queue's end. The ended match is kept (for its spectators' feeds) until
every spectator has acknowledged its last frame, or a minute.

## A member (`member_core`)

    joining --welcome--> joined --closed / 6 s without the host--> closed
       \--refuse / 10 s--> closed (join_failed)

Joined, it sends heartbeats, applies rosters (events: member joined/left, connectivity, queue changed), probes each
introduced peer every 150 ms at all its candidates for up to 6 s (then reports failed), answers probes only for pairs
it knows (key), and once direct, probes again every 10 s to keep the NATs' mappings open.

Playing (match_start): the event `match_starting` carries the settings (its own input delay, the host's options, a
game id mixed with the match id so no earlier match's handshake is taken for this one) and the opponent's candidates
(where its probes answered first). The socket's session queue is flushed. The game makes a rollback session and
`attach`es it; the room takes its confirmed frames and checksums (`session::take_confirmed`) and streams them. The
game calls `report_result` or `report_problem`; `match_ended` comes with the host's decision.

Spectating (match_watch): `spectating` carries the settings; the game makes a `spectator_session` and `attach`es it;
fed frames go into it as they come (buffered in the room before it is attached). On `match_end` it is told the last
frame, and plays out to it.

## Attachments (`attachment.h`)

Each member's `room_config::attachment` (the window's colour sets, up to 16 KB) goes to the host in chunks of 1000
bytes, a window of four at a time, each sent again until acknowledged; the host's own member does the same through the
local queues. The host passes every whole attachment to every other member the same way, and drops a member's when it
leaves. `room::attachment_of(member)` gives it once complete. A match's rollback session also sends
`settings::attachment` straight to the opponent (`protocol.h`'s `attachment` and `attachment_ack`). Nothing waits for
them: the game runs as they come.

## Spectator engine (`spectator.h`)

Inputs fed in order (a gap refused); it starts once 15 frames are waiting, runs one frame per `advance`, two when
more than 30 wait, none when none wait; never predicts, never rolls back. After each frame that is a multiple of the
checksum interval its checksum is compared with the players' (a `desynchronized` event, reported to the host).

## The window (stage B, `ports/sdl2/netplay_room.cpp`)

The Online screen's Host a room / Join with code run discovery, then the room and its screen. Each match starts, on
every member, from one state made once per host options value: the board from its power-on (blank EEPROM) run alone
to the character choice with both players in. The frames' port state is the online match rules' plus the room's
result: in the frame showing the last round's result (gamestate 0x0E, both in, a player at two rounds won) the
winning side and the frame count are recorded (both at two: a draw, reported as `aborted`). Saved with the state, so
a rollback re-derives it; the window reports `report_result(winner, frames)` once `confirmed >= frames - 1`. The
library gained `discovery::now_doing()` (the progress line) and `room::round_trip(member)` (the latest probe round
trip; every probe reply now updates it, keep-alives included).

## Not done
- Joining a match under way (needs the game state sent to the spectator).
- A host that cannot be reached directly (no port mapping, filtering NAT) cannot be joined: there is no signalling
  channel to punch toward it.
- IPv6 pinholes (PCP for IPv6 firewalls) are not requested; IPv6 candidates are used as found.
- Nothing is encrypted.
