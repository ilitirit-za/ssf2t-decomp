/*
 * The Worker against a bucket kept in memory: a replay made here as ports/sdl2/replay.cpp writes one, gzipped as the
 * page sends it. Run with: npm test
 */
import { test } from 'node:test';
import assert from 'node:assert/strict';

import worker, { readReplay } from '../src/index.js';

function replayBytes({ player = 'HollowCondor', record = { winner: '2', games: '0-5' }, cut = 0 } = {}) {
	const out = [];
	const put = (value, count) => {
		for (let index = 0; index < count; index++) out.push(Number((BigInt(value) >> BigInt(8 * index)) & 0xFFn));
	};
	const text = (value) => {
		const bytes = new TextEncoder().encode(value);
		put(bytes.length, 2);
		out.push(...bytes);
	};
	out.push(...new TextEncoder().encode('SSF2TRPL'));
	put(2, 2);
	put(0x12345678, 4);
	text('Super Street Fighter II Turbo (wasm-ai)');
	put(0x0B31, 4);
	put(0, 1);
	put(4000, 4);
	put(1766966400, 8);
	text(player);
	text('Neural 261228.ryu-ryu.v4');
	put(0, 4);
	put(0, 4);
	put(3, 4);
	out.push(...new Array(12).fill(0));
	put(1, 4);
	put(60, 4);
	put(0x0123456789ABCDEFn, 8);
	if (record) {
		out.push(...new TextEncoder().encode('META'));
		put(1, 2);
		put(Object.keys(record).length, 2);
		for (const [name, value] of Object.entries(record)) {
			text(name);
			text(value);
		}
	}
	return new Uint8Array(cut ? out.slice(0, out.length - cut) : out);
}

async function gzip(bytes) {
	return new Uint8Array(await new Response(new Blob([bytes]).stream().pipeThrough(new CompressionStream('gzip')))
		.arrayBuffer());
}

function bucket() {
	const kept = new Map();
	return {
		kept,
		async head(key) { return kept.has(key) ? { key } : null; },
		async get(key) { return kept.has(key) ? { body: kept.get(key).body } : null; },
		async put(key, body, options) { kept.set(key, { body, ...options }); }
	};
}

function environment(extra = {}) {
	return { REPLAYS: bucket(), IP_KEY: 'test key', ALLOWED_ORIGINS: 'http://127.0.0.1:8765', BLOCKED: '', ...extra };
}

function upload(body, headers = {}) {
	return new Request('https://replays.example/upload', {
		method: 'POST',
		body,
		headers: { origin: 'http://127.0.0.1:8765', 'cf-connecting-ip': '203.0.113.9', ...headers }
	});
}

test('reads the names and the record', () => {
	const read = readReplay(replayBytes());
	assert.equal(read.names[0], 'HollowCondor');
	assert.equal(read.frames, 3);
	assert.deepEqual(read.record, { winner: '2', games: '0-5' });
	assert.deepEqual(readReplay(replayBytes({ record: null })).record, {});
	assert.equal(readReplay(replayBytes({ record: null, cut: 5 })), null);
	assert.equal(readReplay(new TextEncoder().encode('not a replay at all')), null);
});

test('keeps a replay once, with its record and a hashed sender', async () => {
	const env = environment();
	const body = await gzip(replayBytes());
	const first = await worker.fetch(upload(body, { 'x-page-build': 'v0.4.0 build 95' }), env);
	assert.equal(first.status, 201);
	assert.equal(first.headers.get('access-control-allow-origin'), 'http://127.0.0.1:8765');
	const { id } = await first.json();
	const kept = env.REPLAYS.kept.get(`replays/${id}.ssf2trp.gz`);
	assert.ok(kept);
	assert.equal(kept.customMetadata.player, 'HollowCondor');
	assert.equal(kept.customMetadata.r_games, '0-5');
	assert.equal(kept.customMetadata.page, 'v0.4.0 build 95');
	assert.match(kept.customMetadata.sender, /^[0-9a-f]{32}$/);
	assert.equal(kept.customMetadata.ip, '203.0.113.9');

	const again = await worker.fetch(upload(await gzip(replayBytes())), env);
	assert.deepEqual(await again.json(), { id, duplicate: true });
	assert.equal(env.REPLAYS.kept.size, 1);
});

test('refuses what is not a gzipped replay', async () => {
	const env = environment();
	assert.equal((await worker.fetch(upload(replayBytes()), env)).status, 400);
	assert.equal((await worker.fetch(upload(await gzip(new TextEncoder().encode('hello'))), env)).status, 400);
	assert.equal((await worker.fetch(upload(new Uint8Array(3 * 1024 * 1024)), env)).status, 413);
	assert.equal(env.REPLAYS.kept.size, 0);
});

test('refuses a blocked sender, and one over the limit', async () => {
	const env = environment();
	const first = await worker.fetch(upload(await gzip(replayBytes())), env);
	const { id } = await first.json();
	const sender = env.REPLAYS.kept.get(`replays/${id}.ssf2trp.gz`).customMetadata.sender;
	const blocked = environment({ BLOCKED: `aaaa, ${sender}` });
	assert.equal((await worker.fetch(upload(await gzip(replayBytes({ player: 'Other' }))), blocked)).status, 403);
	const limited = environment({ UPLOAD_LIMIT: { limit: async () => ({ success: false }) } });
	assert.equal((await worker.fetch(upload(await gzip(replayBytes())), limited)).status, 429);
});

test('serves the stats the report wrote, and says when there are none', async () => {
	const env = environment();
	const ask = () => worker.fetch(new Request('https://replays.example/stats.json', {
		headers: { origin: 'http://127.0.0.1:8765' } }), env);
	assert.equal((await ask()).status, 404);
	env.REPLAYS.kept.set('stats.json', { body: '{"models":["ALL"]}' });
	const answer = await ask();
	assert.equal(answer.status, 200);
	assert.equal(answer.headers.get('access-control-allow-origin'), 'http://127.0.0.1:8765');
	assert.deepEqual(await answer.json(), { models: ['ALL'] });
});

test('answers a browser only from the pages allowed', async () => {
	const env = environment();
	const asked = await worker.fetch(new Request('https://replays.example/upload', {
		method: 'OPTIONS', headers: { origin: 'https://elsewhere.example' }
	}), env);
	assert.equal(asked.headers.get('access-control-allow-origin'), null);
});
