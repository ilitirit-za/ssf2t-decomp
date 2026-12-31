/*
 * The browser build's replay uploads (ports/web): a Cloudflare Worker that keeps each gzipped .ssf2trp in R2.
 *
 * POST /upload, the body a replay gzipped (the page's CompressionStream). Refused: anything over MOST_GZIPPED bytes,
 * not gzip, over MOST_REPLAY bytes unpacked, or not a replay ("SSF2TRPL", read up to its state hashes). Kept under
 * replays/<the SHA-256 of the replay unpacked>.ssf2trp.gz, so the same replay sent again is kept once; its names and
 * its record (replay.h's "META" block: the series' result and length) are the object's metadata, with the sender's
 * address (CF-Connecting-IP, as Cloudflare gives it) and country, and the address as a keyed hash (an HMAC under the
 * secret IP_KEY), by which an address is refused (BLOCKED, the hashes separated by commas).
 *
 * GET /stats.json: the high scores and the AI's statistics (tools/replay-archive's report.py writes them into the
 * bucket), for the page's STATS; cached for a few minutes.
 *
 * Each address may send UPLOAD_LIMIT's few a minute (wrangler.toml). Only the pages in ALLOWED_ORIGINS may send from
 * a browser (CORS); a sender outside a browser is held by the checks above, and every replay kept is checked again
 * before it is trained on (its state hashes, by playing it).
 */

const MOST_GZIPPED = 2 * 1024 * 1024;
const MOST_REPLAY = 16 * 1024 * 1024;
const MAGIC = 'SSF2TRPL';

/* The replay's names and record, read as ports/sdl2/replay.cpp's replay_load does; null if it is not one */
export function readReplay(bytes) {
	let at = 0;
	const need = (count) => {
		if (at + count > bytes.length) throw new Error('cut short');
	};
	const u = (count) => {
		need(count);
		let value = 0;
		for (let index = count - 1; index >= 0; index--) value = value * 256 + bytes[at + index];
		at += count;
		return value;
	};
	const text = () => {
		const length = u(2);
		need(length);
		const got = new TextDecoder().decode(bytes.subarray(at, at + length));
		at += length;
		return got;
	};
	try {
		need(8);
		if (new TextDecoder().decode(bytes.subarray(0, 8)) !== MAGIC) return null;
		at = 8;
		const version = u(2);
		if (version < 1 || version > 3) return null;
		u(4);                                 /* the game id */
		const build = text();
		u(4);                                 /* the options */
		u(1);                                 /* the flags */
		u(4);                                 /* the frames before the match */
		const made = u(8);
		const names = [text(), text()];
		for (let side = 0; side < 2; side++) {
			const length = u(4);
			need(length);
			at += length;
		}
		const frames = u(4);
		need(frames * 4);
		at += frames * 4;
		const hashes = u(4);
		need(hashes * 12);
		at += hashes * 12;
		const record = {};
		if (bytes.length - at >= 8 && new TextDecoder().decode(bytes.subarray(at, at + 4)) === 'META') {
			at += 4;
			if (u(2) === 1) {
				const count = u(2);
				for (let index = 0; index < count; index++) {
					const name = text();
					record[name] = text();
				}
			}
		}
		return { version, build, made, names, frames, hashes, record };
	} catch (error) {
		return null;
	}
}

/* The body unpacked, or null when it is not gzip or comes to more than 'most' bytes */
async function gunzip(body, most) {
	const reader = new Blob([body]).stream().pipeThrough(new DecompressionStream('gzip')).getReader();
	const parts = [];
	let total = 0;
	try {
		for (;;) {
			const { done, value } = await reader.read();
			if (done) break;
			total += value.length;
			if (total > most) {
				await reader.cancel();
				return null;
			}
			parts.push(value);
		}
	} catch (error) {
		return null;
	}
	const out = new Uint8Array(total);
	let at = 0;
	for (const part of parts) {
		out.set(part, at);
		at += part.length;
	}
	return out;
}

function hex(buffer) {
	return [...new Uint8Array(buffer)].map((byte) => byte.toString(16).padStart(2, '0')).join('');
}

async function addressHash(address, key) {
	const hmac = await crypto.subtle.importKey('raw', new TextEncoder().encode(key), { name: 'HMAC', hash: 'SHA-256' },
		false, ['sign']);
	return hex(await crypto.subtle.sign('HMAC', hmac, new TextEncoder().encode(address))).slice(0, 32);
}

function corsHeaders(request, env) {
	const origin = request.headers.get('origin') || '';
	const allowed = (env.ALLOWED_ORIGINS || '').split(',').map((each) => each.trim()).filter(Boolean);
	if (!allowed.includes(origin)) return {};
	return {
		'access-control-allow-origin': origin,
		'access-control-allow-methods': 'GET, POST, OPTIONS',
		'access-control-allow-headers': 'content-type, x-page-build',
		'access-control-max-age': '86400',
		vary: 'origin'
	};
}

function reply(request, env, status, body) {
	return new Response(JSON.stringify(body), {
		status,
		headers: { 'content-type': 'application/json', ...corsHeaders(request, env) }
	});
}

/* (a metadata value as R2 keeps it: a short line of text) */
function line(value, most = 64) {
	return String(value ?? '').replace(/[^\x20-\x7e]/g, '').slice(0, most);
}

export default {
	async fetch(request, env) {
		const url = new URL(request.url);
		if (request.method === 'OPTIONS') return new Response(null, { status: 204, headers: corsHeaders(request, env) });
		if (url.pathname === '/' && request.method === 'GET') return reply(request, env, 200, { ok: true });
		if (url.pathname === '/stats.json' && request.method === 'GET') {
			const stats = await env.REPLAYS.get('stats.json');
			if (!stats) return reply(request, env, 404, { error: 'no stats yet' });
			return new Response(stats.body, { headers: { 'content-type': 'application/json',
				'cache-control': 'public, max-age=300', ...corsHeaders(request, env) } });
		}
		if (url.pathname !== '/upload') return reply(request, env, 404, { error: 'not found' });
		if (request.method !== 'POST') return reply(request, env, 405, { error: 'POST only' });

		if (!env.IP_KEY) return reply(request, env, 500, { error: 'not set up' });
		const address = request.headers.get('cf-connecting-ip') || 'unknown';
		const sender = await addressHash(address, env.IP_KEY);
		const blocked = (env.BLOCKED || '').split(',').map((each) => each.trim()).filter(Boolean);
		if (blocked.includes(sender)) return reply(request, env, 403, { error: 'refused' });
		if (env.UPLOAD_LIMIT) {
			const { success } = await env.UPLOAD_LIMIT.limit({ key: sender });
			if (!success) return reply(request, env, 429, { error: 'too many uploads, try again in a minute' });
		}

		const declared = Number(request.headers.get('content-length') || 0);
		if (declared > MOST_GZIPPED) return reply(request, env, 413, { error: 'too large' });
		const body = new Uint8Array(await request.arrayBuffer());
		if (body.length > MOST_GZIPPED) return reply(request, env, 413, { error: 'too large' });
		const replay = await gunzip(body, MOST_REPLAY);
		if (!replay) return reply(request, env, 400, { error: 'not gzip, or too large unpacked' });
		const read = readReplay(replay);
		if (!read) return reply(request, env, 400, { error: 'not a replay' });

		const id = hex(await crypto.subtle.digest('SHA-256', replay));
		const key = `replays/${id}.ssf2trp.gz`;
		if (await env.REPLAYS.head(key)) return reply(request, env, 200, { id, duplicate: true });

		const metadata = {
			player: line(read.names[0], 32),
			opponent: line(read.names[1], 48),
			build: line(read.build),
			made: String(read.made),
			frames: String(read.frames),
			uploaded: new Date().toISOString(),
			sender,
			ip: line(address, 45),
			country: line(request.cf && request.cf.country, 4),
			page: line(request.headers.get('x-page-build'), 80)
		};
		for (const [name, value] of Object.entries(read.record).slice(0, 24))
			metadata['r_' + line(name, 24)] = line(value);
		await env.REPLAYS.put(key, body, {
			httpMetadata: { contentType: 'application/gzip' },
			customMetadata: metadata
		});
		return reply(request, env, 201, { id, duplicate: false });
	}
};
