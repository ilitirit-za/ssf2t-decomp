# Replay uploads

A Cloudflare Worker that keeps the browser build's replays (ports/web) in an R2 bucket, for analysis and training.

At the end of each series, the page gzips its replay and sends it to `POST /upload`. The Worker (`src/index.js`)
refuses anything over 2 MB, anything that is not gzip, anything over 16 MB unpacked, and anything that is not a
replay. It keeps the rest as `replays/<SHA-256 of the replay>.ssf2trp.gz`, so the same replay sent twice is kept
once. Each object's metadata holds the replay's names, its record (the `META` block: winner, games, rounds, series
length, stage, ai_version, app_version; each as `r_` and its name), the page's build, the upload time, and `sender`.

The sender's address (`ip`, as Cloudflare gives it in `CF-Connecting-IP`) and `country` are kept too, and
`sender`, an HMAC of the address under the secret `IP_KEY`. An address is refused by adding its `sender` to
`BLOCKED` in `wrangler.toml`, then deploying. The address is personal data: keep the bucket private. Each address may send 4 uploads a minute. Browsers may send only from the pages
in `ALLOWED_ORIGINS`.

## Privacy

Whoever runs the Worker is collecting personal data from the page's players, and is responsible for it. Each upload
keeps the sender's IP address, its country and an HMAC of the address, beside the replay, which holds the name the
player typed and a random player id the page keeps in the browser. Before turning uploads on:

- tell the players, on the page, that their replays and addresses are kept, what for, for how long, and how to ask
  for them to be removed (the laws where you and your players are, as the GDPR, may require this);
- keep the bucket private, and the R2 API tokens to yourself;
- remove what you no longer need. Without `ip` and `country` kept (delete them from `src/index.js`'s metadata),
  `sender` still lets an address be blocked without the address itself being kept.

Uploads are off unless the page is built with `SSF2T_WEB_UPLOAD_URL`.

## Set up

```
npm install
npx wrangler login
npx wrangler r2 bucket create ssf2t-replays
openssl rand -hex 32 | npx wrangler secret put IP_KEY
npx wrangler deploy
```

The deploy prints the Worker's address. Build the page to send there:

```
cmake build-wasm -DSSF2T_WEB_UPLOAD_URL=https://ssf2t-replays.<account>.workers.dev/upload
cmake --build build-wasm --target ssf2t_web
```

Add the page's own address (where it is served from) to `ALLOWED_ORIGINS`, then deploy again.

## Test

`npm test` runs the Worker against a bucket kept in memory. `npx wrangler dev` runs it locally with a local bucket
(`.wrangler/`) and the key in `.dev.vars` (`IP_KEY=...`, not committed).

## Getting the replays

`npx wrangler r2 object get ssf2t-replays/replays/<id>.ssf2trp.gz --remote --file out.gz` fetches one. For many,
use R2's S3-compatible API with an R2 API token (the dashboard's R2 > Manage API tokens), with `boto3` or
`rclone`. Each replay is checked before training by playing it against its state hashes.
