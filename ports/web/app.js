/*
 * The browser page around the WASM game: the start and result cards, the Player 1 bindings (keyboard and gamepad),
 * the copy of the board's software frame to the canvas (2D, or WebGL with ?draw=webgl), and the replay download. The C++ side in main.cpp calls
 * SSF2TWeb.readPad and SSF2TWeb.presentFrame every game frame and SSF2TWeb.onReady once its game data is loaded.
 */
(function () {
	'use strict';

	var PHASE = {
		IDLE: 0,
		BOOT: 1,
		SELECT: 2,
		FIGHT: 3,
		FINISHED: 4,
		ERROR: 5
	};

	var ACTIONS = [
		{ id: 'up', label: 'Up', bit: 0x008 },
		{ id: 'down', label: 'Down', bit: 0x004 },
		{ id: 'left', label: 'Left', bit: 0x002 },
		{ id: 'right', label: 'Right', bit: 0x001 },
		{ id: 'lp', label: 'Light Punch', bit: 0x010 },
		{ id: 'mp', label: 'Medium Punch', bit: 0x020 },
		{ id: 'hp', label: 'Heavy Punch', bit: 0x040 },
		{ id: 'lk', label: 'Light Kick', bit: 0x080 },
		{ id: 'mk', label: 'Medium Kick', bit: 0x100 },
		{ id: 'hk', label: 'Heavy Kick', bit: 0x200 }
	];
	var ACTION_BY_ID = {};
	ACTIONS.forEach(function (action) { ACTION_BY_ID[action.id] = action; });

	var DEFAULT_BINDINGS = {
		up:    { key: 'ArrowUp',    pad: { type: 'button', index: 12 } },
		down:  { key: 'ArrowDown',  pad: { type: 'button', index: 13 } },
		left:  { key: 'ArrowLeft',  pad: { type: 'button', index: 14 } },
		right: { key: 'ArrowRight', pad: { type: 'button', index: 15 } },
		lp:    { key: 'KeyA',       pad: { type: 'button', index: 2 } },
		mp:    { key: 'KeyS',       pad: { type: 'button', index: 3 } },
		hp:    { key: 'KeyD',       pad: { type: 'button', index: 5 } },
		lk:    { key: 'KeyZ',       pad: { type: 'button', index: 0 } },
		mk:    { key: 'KeyX',       pad: { type: 'button', index: 1 } },
		hk:    { key: 'KeyC',       pad: { type: 'button', index: 7 } }
	};

	var STORAGE_KEY = 'ssf2t.wasm-ai.controls.v1';
	var GRAPHICS_KEY = 'ssf2t.wasm-ai.graphics.v1';
	var NAME_KEY = 'ssf2t.wasm-ai.player-name.v1';
	var MUSIC_KEY = 'ssf2t.wasm-ai.music.v1';
	var ID_KEY = 'ssf2t.wasm-ai.player-id.v1';
	var SCORES_KEY = 'ssf2t.wasm-ai.stats.v2';    /* (v2: the stats cleared on 30 Dec, yesterday's kept copies dropped) */
	var SCORES_EVERY_MS = 24 * 60 * 60 * 1000;    /* (the stats fetched at most once a day) */
	var STATS_TABS = ['5', '10', 'ai'];
	var MONTHS = ['JAN', 'FEB', 'MAR', 'APR', 'MAY', 'JUN', 'JUL', 'AUG', 'SEP', 'OCT', 'NOV', 'DEC'];
	var NAME_MOST = 16;
	/* A name made up for a player who has not chosen one: a word and an animal, as container hosts and Metal Gear
	   Solid V's call-signs have them (each pair at most NAME_MOST letters) */
	var NAME_WORDS = ['Amber', 'Arctic', 'Atomic', 'Azure', 'Brave', 'Bronze', 'Cobalt', 'Cosmic', 'Crimson', 'Crystal',
		'Dapper', 'Electric', 'Fractal', 'Frozen', 'Gentle', 'Golden', 'Hidden', 'Hollow', 'Iron', 'Jade', 'Lucky',
		'Lunar', 'Mellow', 'Midnight', 'Misty', 'Neon', 'Nimble', 'Obsidian', 'Polar', 'Quiet', 'Rapid', 'Restless',
		'Rogue', 'Rusty', 'Scarlet', 'Shadow', 'Silent', 'Silver', 'Solar', 'Sonic', 'Stormy', 'Swift', 'Thunder',
		'Velvet', 'Wandering', 'Wild', 'Winter', 'Zealous'];
	var NAME_ANIMALS = ['Badger', 'Bison', 'Cobra', 'Condor', 'Coyote', 'Crane', 'Falcon', 'Ferret', 'Gecko', 'Heron',
		'Hornet', 'Ibex', 'Impala', 'Jackal', 'Jaguar', 'Kestrel', 'Koala', 'Lemur', 'Lynx', 'Mamba', 'Mantis',
		'Marten', 'Mongoose', 'Moose', 'Narwhal', 'Ocelot', 'Osprey', 'Otter', 'Panther', 'Pelican', 'Puma', 'Python',
		'Raven', 'Rhino', 'Salmon', 'Scorpion', 'Shark', 'Sparrow', 'Tapir', 'Tiger', 'Viper', 'Walrus', 'Weasel',
		'Wolf', 'Wombat', 'Yak', 'Zebra'];
	var SCREEN_SIZES = ['default', 'stretched'];
	var SCREEN_HINTS = {
		default: 'The game as large as the window allows, at the 4:3 shape of the arcade screen.',
		stretched: 'The game stretched to fill the whole window.'
	};
	var DEAD_ZONE = 0.5;
	var GAMEPAD_AXIS_NAMES = ['Left Stick', 'Left Stick', 'Right Stick', 'Right Stick', 'Left Trigger', 'Right Trigger'];
	var GAMEPAD_BUTTON_NAMES = ['A', 'B', 'X', 'Y', 'LB', 'RB', 'LT', 'RT', 'Back', 'Start', 'L3', 'R3',
		'D-pad Up', 'D-pad Down', 'D-pad Left', 'D-pad Right', 'Home', 'Touchpad'];

	function element(id) { return document.getElementById(id); }
	function setText(target, text) { window.GameLetters.set(target, text); }
	var ui = {
		hud: element('hud'),
		hudFirst: element('hud-first'),
		scoreLine: element('score-line'),
		screen: element('screen'),
		overlayStart: element('overlay-start'),
		overlayLoading: element('overlay-loading'),
		overlayResult: element('overlay-result'),
		overlayPause: element('overlay-pause'),
		pauseResume: element('pause-resume'),
		pauseMenu: element('pause-menu'),
		resultMenu: element('result-menu'),
		overlayError: element('overlay-error'),
		btnStart5: element('btn-start-5'),
		btnStart: element('btn-start'),
		btnName: element('btn-name'),
		nameModal: element('name-modal'),
		nameText: element('name-text'),
		nameRandom: element('name-random'),
		nameDone: element('name-done'),
		btnStats: element('btn-stats'),
		statsModal: element('stats-modal'),
		statsTabs: [element('stats-tab-5'), element('stats-tab-10'), element('stats-tab-ai')],
		statsModel: element('stats-model'),
		statsGrid: element('stats-grid'),
		statsNote: element('stats-note'),
		btnControls: element('btn-controls'),
		btnGraphics: element('btn-graphics'),
		btnMusic: element('btn-music'),
		graphicsModal: element('graphics-modal'),
		graphicsScale: element('graphics-scale'),
		graphicsHint: element('graphics-hint'),
		graphicsDone: element('graphics-done'),
		statusLine: element('status-line'),
		versionLine: element('version-line'),
		loadingText: element('loading-text'),
		resultTitle: element('result-title'),
		statGamesYou: element('stat-games-you'),
		statGamesAi: element('stat-games-ai'),
		statRoundsYou: element('stat-rounds-you'),
		statRoundsAi: element('stat-rounds-ai'),
		statTime: element('stat-time'),
		resultFirst: element('result-first'),
		resultControls: element('result-controls'),
		resultDownload: element('result-download'),
		resultNote: element('result-note'),
		resultShare: element('result-share'),
		errorText: element('error-text'),
		controlsModal: element('controls-modal'),
		controlsRows: element('control-rows'),
		controlsDone: element('controls-done'),
		controlsReset: element('controls-reset'),
		padSelect: element('pad-select'),
		padHint: element('pad-hint'),
		captureBar: element('capture-bar'),
		captureText: element('capture-text')
	};

	/* A canvas keeps the first kind of context it gives, so the way of drawing is chosen once, as the page loads:
	   WebGL where the address asks for it and the browser has it, else the 2D canvas. */
	var webgl = new URLSearchParams(window.location.search).get('draw') === 'webgl' ? webglPicture(ui.screen) : null;
	var context = webgl ? null : ui.screen.getContext('2d', { alpha: false, willReadFrequently: true });
	var picture = context ? context.createImageData(ui.screen.width, ui.screen.height) : null;

	var state = {
		paused: false,
		module: null,
		phase: -1,
		controls: loadControls(),
		screenSize: loadScreenSize(),
		playerName: loadPlayerName(),
		musicOn: loadMusic(),
		playerId: loadPlayerId(),
		stats: { data: null, tab: 0, model: 0, loading: false },
		nameDraft: '',
		heldKeys: new Set(),
		capture: null,
		inputEnabled: false,
		lastWins: [-1, -1],
		replayReady: false,
		polling: false
	};

	function cloneDefaults() {
		var copy = {};
		ACTIONS.forEach(function (action) {
			var source = DEFAULT_BINDINGS[action.id];
			copy[action.id] = { key: source.key, pad: { type: source.pad.type, index: source.pad.index } };
		});
		return copy;
	}

	function validPadBinding(value) {
		if (!value || typeof value !== 'object') return null;
		if (value.type === 'button' && Number.isInteger(value.index) && value.index >= 0 && value.index < 64)
			return { type: 'button', index: value.index };
		if (value.type === 'axis' && Number.isInteger(value.index) && value.index >= 0 && value.index < 16
			&& (value.dir === 1 || value.dir === -1))
			return { type: 'axis', index: value.index, dir: value.dir };
		return null;
	}

	function normalizeControls(raw) {
		var result = { bindings: cloneDefaults(), padIndex: 0 };
		if (!raw || typeof raw !== 'object') return result;
		if (Number.isInteger(raw.padIndex) && raw.padIndex >= 0 && raw.padIndex < 16) result.padIndex = raw.padIndex;
		var stored = raw.bindings;
		if (!stored || typeof stored !== 'object') return result;
		ACTIONS.forEach(function (action) {
			var value = stored[action.id];
			if (!value || typeof value !== 'object') return;
			if (typeof value.key === 'string') result.bindings[action.id].key = value.key;
			result.bindings[action.id].pad = validPadBinding(value.pad);
		});
		return result;
	}

	function loadControls() {
		try {
			return normalizeControls(JSON.parse(window.localStorage.getItem(STORAGE_KEY) || 'null'));
		} catch (error) {
			return normalizeControls(null);
		}
	}

	/* The version, build number and date of the build (build_info.js, made by cmake/build_info.cmake) */
	function showVersion() {
		var build = window.SSF2TBuild;
		if (!build) return;
		setText(ui.versionLine, 'v' + build.version + ' build ' + build.build + ' (' + build.commit + ') - ' + build.date);
		ui.versionLine.hidden = false;
	}

	/* The game's background music, on or off (the effects and the voices always heard), kept in the browser */
	function loadMusic() {
		try {
			return window.localStorage.getItem(MUSIC_KEY) !== 'off';
		} catch (error) {
			return true;
		}
	}

	function applyMusic() {
		setText(ui.btnMusic, 'Music: ' + (state.musicOn ? 'On' : 'Off'));
		if (state.module && state.module._web_set_music) state.module._web_set_music(state.musicOn ? 1 : 0);
	}

	function toggleMusic() {
		state.musicOn = !state.musicOn;
		try {
			window.localStorage.setItem(MUSIC_KEY, state.musicOn ? 'on' : 'off');
		} catch (error) {
			/* the choice still holds for this page */
		}
		applyMusic();
	}

	/* The browser's own random id, made once and kept: it goes in each replay, so that one player's series can be
	   put together (for a Shadow of them) without the name, which is theirs to change, or anything about them */
	function loadPlayerId() {
		var id = '';
		try {
			id = (window.localStorage.getItem(ID_KEY) || '').replace(/[^A-Za-z0-9-]/g, '').slice(0, 40);
		} catch (error) {}
		if (!id) {
			id = window.crypto && window.crypto.randomUUID ? window.crypto.randomUUID()
				: Array.prototype.map.call(window.crypto.getRandomValues(new Uint8Array(16)),
					function (byte) { return (byte + 256).toString(16).slice(1); }).join('');
			try {
				window.localStorage.setItem(ID_KEY, id);
			} catch (error) {
				/* an id for this page only */
			}
		}
		return id;
	}

	/* ---- STATS: the high scores and the AI's statistics (tools/replay-archive's stats.json, which the replay
	   Worker serves from its bucket beside the uploads), fetched as the game loads, at most once a day, and kept in
	   the browser ---- */

	function statsUrl() {
		var build = window.SSF2TBuild || {};
		return build.uploadUrl ? build.uploadUrl.replace(/\/upload$/, '/stats.json') : '';
	}

	function scoresKept() {
		try {
			return JSON.parse(window.localStorage.getItem(SCORES_KEY) || 'null');
		} catch (error) {
			return null;
		}
	}

	function loadScores(done) {
		var kept = scoresKept();
		if (kept && kept.data && Date.now() - kept.fetched < SCORES_EVERY_MS) {
			done(kept.data);
			return;
		}
		var url = statsUrl();
		if (!url) {
			done(kept ? kept.data : null);
			return;
		}
		fetch(url, { cache: 'no-cache' }).then(function (response) {
			if (!response.ok) throw new Error('no stats (' + response.status + ')');
			return response.json();
		}).then(function (data) {
			try {
				window.localStorage.setItem(SCORES_KEY, JSON.stringify({ fetched: Date.now(), data: data }));
			} catch (error) {}
			done(data);
		}).catch(function () {
			done(kept ? kept.data : null);    /* (yesterday's, rather than none) */
		});
	}

	/* (as the game loads: the stats ready by the time STATS is opened) */
	function fetchStats() {
		state.stats.loading = true;
		loadScores(function (data) {
			state.stats.data = data;
			state.stats.loading = false;
			if (data) {
				/* (the page's own AI first, scored or not yet; the rest as they come, the newest first) */
				var own = (window.SSF2TBuild || {}).model;
				data.models = data.models.filter(function (one) { return one !== 'ALL' && one !== own; });
				if (own) data.models.unshift(own);
			}
			state.stats.model = 0;
			if (!ui.statsModal.hidden) renderStats();
		});
	}

	function openStats() {
		show(ui.statsModal, true);
		renderStats();
		try { ui.statsTabs[state.stats.tab].focus({ preventScroll: true }); } catch (error) {}
	}

	function closeStats() {
		show(ui.statsModal, false);
		renderPhase();
		ui.btnStats.focus({ preventScroll: true });
	}

	function statsTab(step) {
		state.stats.tab = (state.stats.tab + step + STATS_TABS.length) % STATS_TABS.length;
		renderStats();
		try { ui.statsTabs[state.stats.tab].focus({ preventScroll: true }); } catch (error) {}
	}

	function statsModel(step) {
		var data = state.stats.data;
		if (!data || !data.models.length) return;
		state.stats.model = (state.stats.model + step + data.models.length) % data.models.length;
		renderStats();
	}

	function shortDate(text) {
		var parts = String(text || '').split('-');
		return parts.length === 3 ? parseInt(parts[2], 10) + ' ' + MONTHS[parseInt(parts[1], 10) - 1] : '';
	}

	/* a row of the grid: each cell its column's width (in the game's pixels) and side */
	function gridRow(cells) {
		var row = document.createElement('tr');
		cells.forEach(function (one) {
			var td = document.createElement('td');
			td.style.width = 'calc(var(--gp) * ' + one.width + ')';
			if (one.right) td.className = 'right';
			/* (a flag: the country's, or its two letters where there is no flag drawn for it) */
			var flag = one.flag !== undefined && window.GameFlags ? window.GameFlags.draw(one.flag) : null;
			if (flag) {
				var holder = document.createElement('span');
				holder.className = 'lettered';
				holder.appendChild(flag);
				td.appendChild(holder);
				row.appendChild(td);
				return;
			}
			if (one.flag !== undefined) {
				one.text = one.flag || '';
				one.tint = 'dim';
			}
			var letters = document.createElement('span');
			letters.dataset.font = one.font || 'small';
			letters.dataset.tint = one.tint || 'white';
			letters.dataset.upper = 'false';
			td.appendChild(letters);
			row.appendChild(td);
			setText(letters, one.text);
		});
		ui.statsGrid.appendChild(row);
	}

	function renderStats() {
		var stats = state.stats, data = stats.data, tab = STATS_TABS[stats.tab];
		ui.statsTabs.forEach(function (button, index) {
			button.dataset.tint = index === stats.tab ? 'gold' : 'dim';
			setText(button, button.dataset.text || button.textContent);
		});
		ui.statsGrid.textContent = '';
		ui.statsGrid.className = 'stats-grid' + (tab === 'ai' ? ' ai' : '');
		if (!data) {
			setText(ui.statsModel, ' ');
			setText(ui.statsNote, stats.loading ? 'Loading the scores...' : 'No scores yet.');
			return;
		}
		var model = data.models[stats.model] || '';
		setText(ui.statsModel, data.models.length > 1 ? 'AI ' + (stats.model + 1) + ' OF ' + data.models.length + ': ' + model
			: 'AI: ' + model);
		if (tab === 'ai') {
			var s = data.stats[model] || {};
			var percent = function (value) { return value === null || value === undefined ? '-' : value + '%'; };
			var rows = [
				['SERIES PLAYED', String(s.series || 0)], ['PLAYERS', String(s.players || 0)],
				['AI SERIES WON', percent(s.ai_series_won), 'gold'], ['AI ROUNDS WON', percent(s.ai_rounds_won)],
				['AI PERFECT ROUNDS', percent(s.ai_perfects)],
				['ROUNDS A SERIES (FT5)', s.ft5 && s.ft5.rounds_a_series ? String(s.ft5.rounds_a_series) : '-', null, 'small'],
				['ROUNDS A SERIES (FT10)', s.ft10 && s.ft10.rounds_a_series ? String(s.ft10.rounds_a_series) : '-', null, 'small'],
				['FASTEST CLEAR (FT5)', (s.ft5 && s.ft5.fastest_clear) || '-', 'gold'],
				['FASTEST CLEAR (FT10)', (s.ft10 && s.ft10.fastest_clear) || '-', 'gold'],
				['ENDINGS: KO / TIME / DRAW', s.endings ? s.endings.ko + ' / ' + s.endings.time + ' / ' + s.endings.draw : '-']
			];
			rows.forEach(function (row) {
				gridRow([{ text: row[0], tint: 'grey', width: 170 }, { text: row[1], tint: row[2] || 'white',
					font: row[3] || 'large', width: 80, right: true }]);
			});
			setText(ui.statsNote, 'Updated ' + shortDate(String(data.generated).slice(0, 10)) + '.');
			return;
		}
		var entries = (data.boards[tab] || {})[model] || [];
		/* (a flag column where the stats name the players' countries; the flags' sheet fetched the first time, the
		    table drawn again once it is in) */
		var flags = entries.some(function (entry) { return entry.country; });
		if (flags && window.GameFlags && !state.stats.flagsAsked) {
			state.stats.flagsAsked = true;
			window.GameFlags.ready(function () { if (!ui.statsModal.hidden) renderStats(); });
		}
		var columns = [['RANK', 26, true]].concat(flags ? [['', 16, false]] : [],
			[['NAME', 112, false], ['LOST', 30, true], ['TIME', 60, true], ['DATE', 44, true]]);
		gridRow(columns.map(function (c) { return { text: c[0] || ' ', tint: 'grey', width: c[1], right: c[2] }; }));
		entries.slice(0, 20).forEach(function (entry) {
			var top = entry.rank <= 3 ? 'gold' : 'white';
			var cells = [{ text: String(entry.rank), tint: top }];
			if (flags) cells.push({ flag: entry.country || '' });
			cells.push({ text: entry.name, tint: top }, { text: String(entry.rounds_lost) },
				{ text: entry.time_ms !== undefined ? clockText(entry.time_ms) : entry.time },
				{ text: shortDate(entry.date), tint: 'grey' });
			gridRow(cells.map(function (cell, k) {
				cell.width = columns[k][1];
				cell.right = columns[k][2];
				return cell;
			}));
		});
		setText(ui.statsNote, entries.length ? '' : 'No wins yet against this AI.');
	}

	function randomName() {
		var pick = function (list) { return list[Math.floor(Math.random() * list.length)]; };
		for (;;) {
			var name = pick(NAME_WORDS) + pick(NAME_ANIMALS);
			if (name.length <= NAME_MOST) return name;
		}
	}

	/* A name as a replay and the game's letters can hold it: letters, digits, - and _, at most NAME_MOST */
	function cleanName(text) {
		return String(text || '').replace(/[^A-Za-z0-9_-]/g, '').slice(0, NAME_MOST);
	}

	/* The player's name, kept in the browser (localStorage, as the controls are); made up the first time */
	function loadPlayerName() {
		var name = '';
		try {
			name = cleanName(window.localStorage.getItem(NAME_KEY));
		} catch (error) {}
		if (!name) {
			name = randomName();
			savePlayerName(name);
		}
		return name;
	}

	function savePlayerName(name) {
		try {
			window.localStorage.setItem(NAME_KEY, name);
		} catch (error) {
			/* the name still holds for this page */
		}
	}

	function showPlayerName() {
		setText(ui.btnName, 'Player: ' + state.playerName);
	}

	function openName() {
		state.nameDraft = state.playerName;
		setText(ui.nameText, state.nameDraft);
		show(ui.nameModal, true);
		focusMenu();
	}

	function closeName(keep) {
		if (keep) {
			state.playerName = cleanName(state.nameDraft) || state.playerName;
			savePlayerName(state.playerName);
			showPlayerName();
		}
		show(ui.nameModal, false);
		renderPhase();
		ui.btnName.focus({ preventScroll: true });
	}

	/* Typing on the name screen: letters, digits, - and _ added, Backspace taking the last away, Enter keeping the
	   name, Esc leaving it as it was. Other characters (a space among them, which would press the button chosen) do
	   nothing; the arrows still move between the buttons. */
	function typeName(event) {
		if (event.ctrlKey || event.metaKey || event.altKey) return false;
		if (event.code === 'Enter' || event.code === 'NumpadEnter') {
			closeName(true);
		} else if (event.code === 'Escape') {
			closeName(false);
		} else if (event.code === 'Backspace') {
			state.nameDraft = state.nameDraft.slice(0, -1);
		} else if (event.key && event.key.length === 1) {
			if (/^[A-Za-z0-9_-]$/.test(event.key) && state.nameDraft.length < NAME_MOST) state.nameDraft += event.key;
		} else {
			return false;
		}
		event.preventDefault();
		if (!ui.nameModal.hidden) setText(ui.nameText, state.nameDraft);
		return true;
	}

	function loadScreenSize() {
		try {
			var stored = window.localStorage.getItem(GRAPHICS_KEY);
			return SCREEN_SIZES.indexOf(stored) >= 0 ? stored : 'default';
		} catch (error) {
			return 'default';
		}
	}

	/* The screen at 4:3 as large as the window allows, or stretched over all of it */
	function applyScreenSize() {
		document.documentElement.classList.toggle('stretched', state.screenSize === 'stretched');
		setText(ui.graphicsScale, 'Screen: ' + state.screenSize);
		setText(ui.graphicsHint, SCREEN_HINTS[state.screenSize]);
	}

	function nextScreenSize() {
		state.screenSize = SCREEN_SIZES[(SCREEN_SIZES.indexOf(state.screenSize) + 1) % SCREEN_SIZES.length];
		try {
			window.localStorage.setItem(GRAPHICS_KEY, state.screenSize);
		} catch (error) {
			/* the choice still holds for this page */
		}
		applyScreenSize();
	}

	function saveControls() {
		try {
			window.localStorage.setItem(STORAGE_KEY, JSON.stringify(state.controls));
		} catch (error) {
			/* the bindings still work for this page */
		}
	}

	function keyLabel(code) {
		var special = {
			ArrowUp: '↑', ArrowDown: '↓', ArrowLeft: '←', ArrowRight: '→',
			Space: 'Space', Enter: 'Enter', NumpadEnter: 'Num Enter', Tab: 'Tab', Backspace: 'Backspace',
			Escape: 'Esc', ShiftLeft: 'L Shift', ShiftRight: 'R Shift', ControlLeft: 'L Ctrl', ControlRight: 'R Ctrl',
			AltLeft: 'L Alt', AltRight: 'R Alt', MetaLeft: 'Meta', MetaRight: 'Meta', Insert: 'Insert', Delete: 'Delete',
			Home: 'Home', End: 'End', PageUp: 'Page Up', PageDown: 'Page Down', CapsLock: 'Caps Lock'
		};
		if (!code) return '—';
		if (special[code]) return special[code];
		if (code.indexOf('Key') === 0) return code.slice(3);
		if (code.indexOf('Digit') === 0) return code.slice(5);
		if (code.indexOf('Numpad') === 0) return 'Num ' + code.slice(6);
		if (/^F[0-9]{1,2}$/.test(code)) return code;
		return code.replace(/([a-z])([A-Z])/g, '$1 $2');
	}

	function padLabel(binding) {
		if (!binding) return '—';
		if (binding.type === 'button') {
			return GAMEPAD_BUTTON_NAMES[binding.index] || ('Button ' + binding.index);
		}
		if (binding.type === 'axis') {
			var name = GAMEPAD_AXIS_NAMES[binding.index];
			if (!name) return 'Axis ' + binding.index + (binding.dir > 0 ? '+' : '−');
			if (binding.index === 0) return 'Left Stick ' + (binding.dir > 0 ? 'Right' : 'Left');
			if (binding.index === 1) return 'Left Stick ' + (binding.dir > 0 ? 'Down' : 'Up');
			if (binding.index === 2) return 'Right Stick ' + (binding.dir > 0 ? 'Right' : 'Left');
			if (binding.index === 3) return 'Right Stick ' + (binding.dir > 0 ? 'Down' : 'Up');
			return name + (binding.dir > 0 ? '+' : '−');
		}
		return '—';
	}

	function buildControlRows() {
		ui.controlsRows.textContent = '';
		ACTIONS.forEach(function (action) {
			var row = document.createElement('tr');
			var name = document.createElement('td');
			name.className = 'action-name';
			name.dataset.font = 'small';
			setText(name, action.label);
			row.appendChild(name);

			['key', 'pad'].forEach(function (kind) {
				var cell = document.createElement('td');
				var button = document.createElement('button');
				button.type = 'button';
				button.className = 'binding';
				button.dataset.font = 'small';
				button.dataset.lit = 'gold';
				button.dataset.action = action.id;
				button.dataset.kind = kind;
				button.addEventListener('click', function () { beginCapture(action.id, kind); });
				cell.appendChild(button);
				row.appendChild(cell);
			});
			ui.controlsRows.appendChild(row);
		});
		updateBindingLabels();
	}

	function updateBindingLabels() {
		ACTIONS.forEach(function (action) {
			var bindings = state.controls.bindings[action.id];
			['key', 'pad'].forEach(function (kind) {
				var button = ui.controlsRows.querySelector('[data-action="' + action.id + '"][data-kind="' + kind + '"]');
				if (!button) return;
				button.dataset.tint = (kind === 'key' ? !bindings.key : !bindings.pad) ? 'dim' : 'white';
				setText(button, kind === 'key' ? keyLabel(bindings.key) : padLabel(bindings.pad));
			});
		});
	}

	function gamepads() {
		if (!navigator.getGamepads) return [];
		try {
			return Array.prototype.filter.call(navigator.getGamepads(), function (pad) { return !!pad; });
		} catch (error) {
			return [];
		}
	}

	function selectedGamepad() {
		var list = gamepads();
		for (var index = 0; index < list.length; index++)
			if (list[index].index === state.controls.padIndex) return list[index];
		return list.length ? list[0] : null;
	}

	/* The gamepad used: a button that names it, and goes on to the next connected when pressed */
	function populateGamepadSelect() {
		var list = gamepads();
		if (!list.length) {
			ui.padSelect.disabled = true;
			setText(ui.padSelect, 'No gamepad connected');
			setText(ui.padHint, 'Connect one and press a button to use it.');
			return;
		}
		var pad = selectedGamepad();
		var name = (pad.id || 'Unknown').replace(/\s*\(.*$/, '');
		if (name.length > 28) name = name.slice(0, 27) + '.';
		ui.padSelect.disabled = list.length < 2 && pad.index === state.controls.padIndex;
		setText(ui.padSelect, 'Gamepad ' + (pad.index + 1) + ': ' + name);
		setText(ui.padHint, 'Choose a binding, then press a key, a gamepad button or move a stick.');
	}

	function nextGamepad() {
		var list = gamepads();
		if (!list.length) return;
		var at = list.indexOf(selectedGamepad());
		state.controls.padIndex = list[(at + 1) % list.length].index;
		saveControls();
		populateGamepadSelect();
	}

	function beginCapture(actionId, kind) {
		cancelCapture();
		var action = ACTION_BY_ID[actionId];
		if (!action) return;
		var baseline = null;
		if (kind === 'pad') {
			var pad = selectedGamepad();
			if (pad) {
				baseline = {
					buttons: Array.prototype.map.call(pad.buttons, function (button) { return button.pressed; }),
					axes: Array.prototype.map.call(pad.axes, function (axis) { return axis; })
				};
			}
		}
		state.capture = { action: actionId, kind: kind, baseline: baseline };
		setText(ui.captureText, (kind === 'key' ? 'Press a key for ' : 'Press a button or move a stick for ')
			+ action.label + ' (Esc cancels)');
		ui.captureBar.hidden = false;
	}

	function cancelCapture() {
		state.capture = null;
		ui.captureBar.hidden = true;
	}

	function finishCapture(value) {
		var capture = state.capture;
		if (!capture) return;
		var bindings = state.controls.bindings;
		if (capture.kind === 'key') {
			ACTIONS.forEach(function (action) {
				if (action.id !== capture.action && bindings[action.id].key === value) bindings[action.id].key = '';
			});
			bindings[capture.action].key = value;
		} else {
			ACTIONS.forEach(function (action) {
				var pad = bindings[action.id].pad;
				if (action.id === capture.action || !pad) return;
				if (pad.type === value.type && pad.index === value.index && (pad.type === 'button' || pad.dir === value.dir))
					bindings[action.id].pad = null;
			});
			bindings[capture.action].pad = value;
		}
		cancelCapture();
		updateBindingLabels();
		saveControls();
	}

	function pollGamepadCapture() {
		var capture = state.capture;
		if (!capture || capture.kind !== 'pad') return;
		var pad = selectedGamepad();
		if (!pad) return;
		var baseline = capture.baseline;
		for (var index = 0; index < pad.buttons.length; index++) {
			var before = baseline && baseline.buttons[index] ? baseline.buttons[index] : false;
			var pressed = !!(pad.buttons[index] && pad.buttons[index].pressed);
			if (!pressed) {
				if (baseline) baseline.buttons[index] = false;
				continue;
			}
			if (!before) {
				finishCapture({ type: 'button', index: index });
				return;
			}
		}
		for (var axis = 0; axis < pad.axes.length; axis++) {
			var previous = baseline && baseline.axes[axis] ? Math.abs(baseline.axes[axis]) : 0;
			var value = pad.axes[axis] || 0;
			if (Math.abs(value) < 0.25) {
				if (baseline) baseline.axes[axis] = 0;
				continue;
			}
			if (Math.abs(value) > 0.75 && previous < 0.5) {
				finishCapture({ type: 'axis', index: axis, dir: value > 0 ? 1 : -1 });
				return;
			}
		}
	}

	function padPressed(pad, binding) {
		if (!pad || !binding) return false;
		if (binding.type === 'button') return !!(pad.buttons[binding.index] && pad.buttons[binding.index].pressed);
		if (binding.type === 'axis') {
			var value = pad.axes[binding.index] || 0;
			return binding.dir > 0 ? value > DEAD_ZONE : value < -DEAD_ZONE;
		}
		return false;
	}

	function readPad() {
		var pad = selectedGamepad();
		var result = 0;
		var bindings = state.controls.bindings;
		ACTIONS.forEach(function (action) {
			var binding = bindings[action.id];
			if ((binding.key && state.heldKeys.has(binding.key)) || padPressed(pad, binding.pad))
				result |= action.bit;
		});
		if (pad) {
			var x = pad.axes[0] || 0;
			var y = pad.axes[1] || 0;
			if (x <= -DEAD_ZONE) result |= 0x002;
			if (x >= DEAD_ZONE) result |= 0x001;
			if (y <= -DEAD_ZONE) result |= 0x008;
			if (y >= DEAD_ZONE) result |= 0x004;
		}
		if ((result & 0x002) && (result & 0x001)) result &= ~0x003;
		if ((result & 0x008) && (result & 0x004)) result &= ~0x00C;
		return result & 0x3FF;
	}

	/* The picture drawn by the GPU: the board's frame as a texture over the whole canvas. Its pixels are 0x00RRGGBB
	   words, so their bytes are B, G, R, 0 and the shader puts them in order. Null where there is no WebGL. */
	function webglPicture(canvas) {
		var gl = canvas.getContext('webgl', { alpha: false, antialias: false, depth: false, stencil: false });
		if (!gl) return null;

		function shader(type, source) {
			var made = gl.createShader(type);
			gl.shaderSource(made, source);
			gl.compileShader(made);
			return made;
		}

		function setUp() {
			var program = gl.createProgram();
			gl.attachShader(program, shader(gl.VERTEX_SHADER, 'attribute vec2 corner; varying vec2 at;'
				+ 'void main() { at = vec2(corner.x, 1.0 - corner.y); gl_Position = vec4(corner * 2.0 - 1.0, 0.0, 1.0); }'));
			gl.attachShader(program, shader(gl.FRAGMENT_SHADER, 'precision mediump float; varying vec2 at;'
				+ 'uniform sampler2D frame; void main() { gl_FragColor = vec4(texture2D(frame, at).bgr, 1.0); }'));
			gl.bindAttribLocation(program, 0, 'corner');
			gl.linkProgram(program);
			if (!gl.getProgramParameter(program, gl.LINK_STATUS)) {
				if (!gl.isContextLost()) console.error('WebGL: ' + gl.getProgramInfoLog(program));
				return;
			}
			gl.useProgram(program);
			gl.bindBuffer(gl.ARRAY_BUFFER, gl.createBuffer());
			gl.bufferData(gl.ARRAY_BUFFER, new Float32Array([0, 0, 1, 0, 0, 1, 1, 1]), gl.STATIC_DRAW);
			gl.enableVertexAttribArray(0);
			gl.vertexAttribPointer(0, 2, gl.FLOAT, false, 0, 0);
			gl.bindTexture(gl.TEXTURE_2D, gl.createTexture());
			gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MIN_FILTER, gl.NEAREST);
			gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_MAG_FILTER, gl.NEAREST);
			gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_S, gl.CLAMP_TO_EDGE);
			gl.texParameteri(gl.TEXTURE_2D, gl.TEXTURE_WRAP_T, gl.CLAMP_TO_EDGE);
			gl.texImage2D(gl.TEXTURE_2D, 0, gl.RGBA, canvas.width, canvas.height, 0, gl.RGBA, gl.UNSIGNED_BYTE, null);
			gl.viewport(0, 0, canvas.width, canvas.height);
		}

		/* (a GPU reset takes the context away; asked to, the browser gives it back empty) */
		canvas.addEventListener('webglcontextlost', function (event) { event.preventDefault(); });
		canvas.addEventListener('webglcontextrestored', setUp);
		setUp();
		return function (bytes) {
			gl.texSubImage2D(gl.TEXTURE_2D, 0, 0, 0, canvas.width, canvas.height, gl.RGBA, gl.UNSIGNED_BYTE, bytes);
			gl.drawArrays(gl.TRIANGLE_STRIP, 0, 4);
		};
	}

	function presentFrame(pixels, width, height) {
		if (width !== ui.screen.width || height !== ui.screen.height) return;
		if (webgl) {
			webgl(new Uint8Array(state.module.HEAPU32.buffer, pixels, width * height * 4));
			return;
		}
		if (!context || !picture) return;
		var source = new Uint32Array(state.module.HEAPU32.buffer, pixels, width * height);
		var target = picture.data;
		for (var index = 0, at = 0; index < source.length; index++, at += 4) {
			var colour = source[index];
			target[at] = (colour >> 16) & 0xFF;
			target[at + 1] = (colour >> 8) & 0xFF;
			target[at + 2] = colour & 0xFF;
			target[at + 3] = 0xFF;
		}
		context.putImageData(picture, 0, 0);
	}

	function isMappedKey(code) {
		return ACTIONS.some(function (action) { return state.controls.bindings[action.id].key === code; });
	}

	function allowsInput() {
		return state.phase === PHASE.BOOT || state.phase === PHASE.SELECT || state.phase === PHASE.FIGHT;
	}

	function setInputEnabled(enabled) {
		state.inputEnabled = enabled;
		if (!enabled) state.heldKeys.clear();
	}

	function show(el, visible) { el.hidden = !visible; }

	function updateScore() {
		if (!state.module) return;
		var you = state.module._web_wins(0);
		var ai = state.module._web_wins(1);
		if (state.lastWins[0] !== you || state.lastWins[1] !== ai) {
			state.lastWins[0] = you;
			state.lastWins[1] = ai;
			setText(ui.scoreLine, you + ' : ' + ai);
		}
	}

	function updateReplayButton() {
		if (!state.module) return;
		var size = state.module._web_replay_size();
		if (size > 0) {
			if (!state.replayReady) {
				state.replayReady = true;
				ui.resultDownload.disabled = false;
				shareReplay();
				setText(ui.resultNote, '');
				ui.resultNote.dataset.tint = 'grey';
			}
		} else {
			ui.resultDownload.disabled = true;
			setText(ui.resultNote, 'Preparing replay...');
			ui.resultNote.dataset.tint = 'grey';
			if (state.phase === PHASE.FINISHED) {
				var message = errorText();
				if (message) {
					ui.resultNote.dataset.tint = 'red';
					setText(ui.resultNote, 'Replay was not saved: ' + message);
				}
			}
		}
	}

	/* The series in numbers: games and rounds won by each, and its length in the game's time (h:mm:ss, or m:ss) */
	function showStatistics() {
		var module = state.module;
		setText(ui.statGamesYou, module._web_wins(0));
		setText(ui.statGamesAi, module._web_wins(1));
		setText(ui.statRoundsYou, module._web_rounds(0));
		setText(ui.statRoundsAi, module._web_rounds(1));
		setText(ui.statTime, clockText(module._web_series_ms()));
	}

	/* a series' time from its milliseconds: m:ss.mmm, or h:mm:ss.mmm from an hour */
	function clockText(ms) {
		var whole = Math.max(0, Math.round(ms));
		var seconds = Math.floor(whole / 1000), hours = Math.floor(seconds / 3600), minutes = Math.floor(seconds / 60) % 60;
		var pad = function (n, width) { n = String(n); while (n.length < width) n = '0' + n; return n; };
		return (hours ? hours + ':' + pad(minutes, 2) : minutes) + ':' + pad(seconds % 60, 2) + '.' + pad(whole % 1000, 3);
	}

	function errorText() {
		if (!state.module) return '';
		var pointer = state.module._web_error_text();
		return pointer ? state.module.UTF8ToString(pointer) : '';
	}

	function renderPhase() {
		var phase = state.phase;
		var ready = !!state.module;
		show(ui.hud, phase === PHASE.FIGHT || phase === PHASE.FINISHED);
		var wasMenu = currentMenu();
		show(ui.overlayStart, ready && (phase === PHASE.IDLE || phase < 0));
		show(ui.overlayLoading, !ready || phase === PHASE.BOOT || phase === PHASE.SELECT);
		show(ui.overlayResult, phase === PHASE.FINISHED);
		if (phase !== PHASE.FIGHT) state.paused = false;
		show(ui.overlayPause, phase === PHASE.FIGHT && state.paused);
		show(ui.overlayError, phase === PHASE.ERROR);
		ui.btnStart5.disabled = ui.btnStart.disabled = !(ready && phase === PHASE.IDLE);
		ui.btnControls.disabled = !(ready && (phase === PHASE.IDLE || phase === PHASE.ERROR));
		ui.btnGraphics.disabled = !(ready && phase === PHASE.IDLE);
		ui.btnName.disabled = !(ready && phase === PHASE.IDLE);
		ui.btnMusic.disabled = !(ready && phase === PHASE.IDLE);
		ui.btnStats.disabled = !(ready && phase === PHASE.IDLE);

		if (phase === PHASE.IDLE || phase < 0) {
			setInputEnabled(false);
		} else if (phase === PHASE.BOOT || phase === PHASE.SELECT) {
			setInputEnabled(true);
			setText(ui.loadingText, phase === PHASE.BOOT ? 'Powering on the board...' : 'Choosing Ryu...');
		} else if (phase === PHASE.FIGHT) {
			setInputEnabled(!state.paused);
			updateScore();
		} else if (phase === PHASE.FINISHED) {
			setInputEnabled(false);
			updateScore();
			var winner = state.module._web_winner();
			setText(ui.resultTitle, winner === 0 ? 'YOU WIN' : winner === 1 ? 'AI RYU WINS' : 'MATCH OVER');
			showStatistics();
			updateReplayButton();
		} else if (phase === PHASE.ERROR) {
			setInputEnabled(false);
			setText(ui.errorText, errorText() || 'The game could not start.');
		}
		if (currentMenu() !== wasMenu) focusMenu();
	}

	function poll() {
		if (!state.module) return;
		pollGamepadCapture();
		pollMenuPad();
		var phase = state.module._web_phase();
		if (phase !== state.phase) {
			state.phase = phase;
			renderPhase();
		}
		if (phase === PHASE.FIGHT) updateScore();
		if (phase === PHASE.FINISHED) updateReplayButton();
		window.requestAnimationFrame(poll);
	}

	function onReady() {
		state.module = window.SSF2TWeb.module;
		if (!state.module) return;
		window.GameLetters.load(state.module);
		applyMusic();
		fetchStats();
		state.phase = -1;
		if (!state.polling) {
			state.polling = true;
			poll();
		}
	}

	function startGame(firstTo) {
		if (!state.module) return;
		var phase = state.module._web_phase();
		if (phase !== PHASE.IDLE && phase !== PHASE.FINISHED) return;
		cancelCapture();
		setInputEnabled(true);
		state.replayReady = false;
		setText(ui.resultShare, '');
		state.phase = PHASE.BOOT;
		renderPhase();
		if (document.activeElement && document.activeElement.blur) document.activeElement.blur();
		setText(ui.hudFirst, 'FT' + firstTo);
		setText(ui.resultFirst, 'First to ' + firstTo + ' - final');
		state.module.ccall('web_set_player_name', null, ['string'], [state.playerName]);
		state.module.ccall('web_set_player_id', null, ['string'], [state.playerId]);
		state.module._web_start(firstTo);
		if (ui.screen.focus) {
			try { ui.screen.focus({ preventScroll: true }); } catch (error) {}
		}
	}

	/* The pause menu (Esc, or a gamepad's Start where it is not bound to the game), in the fight only: the game held
	   until RESUME, or left for the main menu */
	function pause() {
		if (!state.module || state.phase !== PHASE.FIGHT || state.paused) return;
		state.paused = true;
		state.module._web_set_paused(1);
		renderPhase();
	}

	function resume() {
		if (!state.paused) return;
		state.paused = false;
		if (state.module) state.module._web_set_paused(0);
		renderPhase();
		if (document.activeElement && document.activeElement.blur) document.activeElement.blur();
	}

	function returnToMenu() {
		if (!state.module) return;
		state.paused = false;
		state.module._web_quit();
		state.phase = state.module._web_phase();
		renderPhase();
	}

	function openGraphics() {
		show(ui.graphicsModal, true);
		focusMenu();
	}

	function closeGraphics() {
		show(ui.graphicsModal, false);
		renderPhase();
		ui.btnGraphics.focus({ preventScroll: true });
	}

	function openControls() {
		cancelCapture();
		setInputEnabled(false);
		populateGamepadSelect();
		updateBindingLabels();
		show(ui.controlsModal, true);
		ui.btnControls.disabled = true;
		focusMenu();
	}

	function closeControls() {
		cancelCapture();
		show(ui.controlsModal, false);
		renderPhase();
		focusMenu();
	}

	/* The series' replay sent, gzipped, to the address the build names (tools/replay-upload's Worker) for its
	   analysis and the AI's training; nothing sent where the build names none */
	function shareReplay() {
		var build = window.SSF2TBuild || {};
		ui.resultShare.dataset.tint = 'grey';
		if (!build.uploadUrl || typeof CompressionStream === 'undefined') {
			setText(ui.resultShare, '');
			return;
		}
		var size = state.module._web_replay_size();
		var pointer = state.module._web_replay_ptr();
		var bytes = state.module.HEAPU8.slice(pointer, pointer + size);
		setText(ui.resultShare, 'Sending the replay for AI training...');
		var gzipped = new Response(new Blob([bytes]).stream().pipeThrough(new CompressionStream('gzip'))).arrayBuffer();
		gzipped.then(function (body) {
			return fetch(build.uploadUrl, {
				method: 'POST',
				headers: {
					'content-type': 'application/gzip',
					'x-page-build': 'v' + build.version + ' build ' + build.build + ' (' + build.commit + ') ' + build.date
				},
				body: body
			});
		}).then(function (response) {
			return response.json().catch(function () { return {}; }).then(function (answer) {
				if (!response.ok) throw new Error(answer.error || ('the server answered ' + response.status));
				setText(ui.resultShare, answer.duplicate ? 'The replay was already sent.' : 'Replay uploaded.');
			});
		}).catch(function (error) {
			ui.resultShare.dataset.tint = 'red';
			setText(ui.resultShare, 'The replay could not be sent: ' + (error && error.message ? error.message : error));
		});
	}

	function downloadReplay() {
		if (!state.module) return;
		var size = state.module._web_replay_size();
		var pointer = state.module._web_replay_ptr();
		if (size <= 0 || !pointer) {
			ui.resultNote.dataset.tint = 'red';
			setText(ui.resultNote, 'The replay is not ready yet.');
			return;
		}
		var name = state.module._web_replay_name();
		var filename = name ? state.module.UTF8ToString(name) : 'replay.ssf2trp';
		var bytes = state.module.HEAPU8.slice(pointer, pointer + size);
		var blob = new Blob([bytes], { type: 'application/octet-stream' });
		var url = URL.createObjectURL(blob);
		var anchor = document.createElement('a');
		anchor.href = url;
		anchor.download = filename;
		anchor.style.display = 'none';
		document.body.appendChild(anchor);
		anchor.click();
		anchor.remove();
		window.setTimeout(function () { URL.revokeObjectURL(url); }, 10000);
		ui.resultNote.dataset.tint = 'grey';
		setText(ui.resultNote, 'Replay downloaded: ' + filename);
	}

	/* The menu on the screen (the controls over the rest), and its buttons that can be chosen */
	function currentMenu() {
		if (!ui.overlayPause.hidden) return ui.overlayPause;
		if (!ui.statsModal.hidden) return ui.statsModal;
		if (!ui.nameModal.hidden) return ui.nameModal;
		if (!ui.controlsModal.hidden) return ui.controlsModal;
		if (!ui.graphicsModal.hidden) return ui.graphicsModal;
		return [ui.overlayStart, ui.overlayResult].filter(function (overlay) { return !overlay.hidden; })[0] || null;
	}

	function menuButtons() {
		var menu = currentMenu();
		if (!menu) return [];
		return Array.prototype.filter.call(menu.querySelectorAll('button'), function (button) { return !button.disabled; });
	}

	function focusMenu() {
		var buttons = menuButtons();
		if (buttons.length && buttons.indexOf(document.activeElement) < 0) {
			/* (the menu's own first choice where it marks one, data-first: the start menu's First to 5) */
			var first = buttons.filter(function (button) { return button.hasAttribute('data-first'); })[0] || buttons[0];
			try { first.focus({ preventScroll: true }); } catch (error) {}
		}
	}

	/* The arrows move the choice through the menu, as the arcade's own menus do */
	function stepMenu(step) {
		var buttons = menuButtons();
		if (!buttons.length) return false;
		var at = buttons.indexOf(document.activeElement);
		var next = at < 0 ? 0 : (at + step + buttons.length) % buttons.length;
		buttons[next].focus({ preventScroll: true });
		return true;
	}

	function moveInMenu(event) {
		var step = { ArrowUp: -1, ArrowLeft: -1, ArrowDown: 1, ArrowRight: 1 }[event.code];
		if (!step || !stepMenu(step)) return false;
		event.preventDefault();
		return true;
	}

	/* The menus from any connected gamepad or stick: its directions (the D-pad, the left stick, or the bound ones) move
	   the choice, held ones repeating; the bottom face button (Cross, A) or Start chooses, whatever the game's
	   bindings; the right one (Circle, B) leaves a sub-screen.
	   Presses count from release, and not for a moment after a menu appears, so that buttons still held from the
	   fight, or from a binding just captured, do not choose anything. */
	var PAD_REPEAT_FIRST_MS = 400;
	var PAD_REPEAT_MS = 140;
	var PAD_SETTLE_MS = 400;
	var menuPad = { held: {}, menu: null, since: 0, step: 0, nextRepeat: 0 };

	function menuPadState() {
		var bindings = state.controls.bindings;
		var result = { step: 0, dx: 0, dy: 0, choose: false, back: false, start: false };
		gamepads().forEach(function (pad) {
			var x = pad.axes[0] || 0, y = pad.axes[1] || 0;
			var button = function (index) { return !!(pad.buttons[index] && pad.buttons[index].pressed); };
			if (y <= -DEAD_ZONE || x <= -DEAD_ZONE || button(12) || button(14)
				|| padPressed(pad, bindings.up.pad) || padPressed(pad, bindings.left.pad)) result.step = -1;
			if (y >= DEAD_ZONE || x >= DEAD_ZONE || button(13) || button(15)
				|| padPressed(pad, bindings.down.pad) || padPressed(pad, bindings.right.pad)) result.step = 1;
			/* (the two ways apart, for STATS: across the AI models, down the tabs) */
			if (x <= -DEAD_ZONE || button(14) || padPressed(pad, bindings.left.pad)) result.dx = -1;
			if (x >= DEAD_ZONE || button(15) || padPressed(pad, bindings.right.pad)) result.dx = 1;
			if (y <= -DEAD_ZONE || button(12) || padPressed(pad, bindings.up.pad)) result.dy = -1;
			if (y >= DEAD_ZONE || button(13) || padPressed(pad, bindings.down.pad)) result.dy = 1;
			if (button(0) || button(9)) result.choose = true;
			if (button(1)) result.back = true;
			if (button(9)) result.start = true;
		});
		return result;
	}

	function pollMenuPad() {
		var now = performance.now();
		var menu = state.inputEnabled || state.capture ? null : currentMenu();
		var pad = menuPadState();
		/* (Start pauses the fight, where it is no game button of the player's) */
		if (pad.start && !menuPad.held.start && state.phase === PHASE.FIGHT && !state.paused && !startBound()) pause();
		if (menu !== menuPad.menu) {
			menuPad.menu = menu;
			menuPad.since = now;
		}
		var settled = menu && now - menuPad.since >= PAD_SETTLE_MS;
		/* (STATS takes the two ways apart: a step across the models or down the tabs, in place of the menu's) */
		var stepping = stepMenu;
		if (menu === ui.statsModal) {
			pad.step = pad.dx ? 2 * pad.dx : pad.dy;
			stepping = function (step) { if (step === 2 || step === -2) statsModel(step / 2); else statsTab(step); };
		}
		if (settled) {
			if (pad.step && pad.step !== menuPad.step) {
				stepping(pad.step);
				menuPad.nextRepeat = now + PAD_REPEAT_FIRST_MS;
			} else if (pad.step && now >= menuPad.nextRepeat) {
				stepping(pad.step);
				menuPad.nextRepeat = now + PAD_REPEAT_MS;
			}
			if (pad.choose && !menuPad.held.choose) {
				focusMenu();
				if (menuButtons().indexOf(document.activeElement) >= 0) document.activeElement.click();
			}
			if (pad.back && !menuPad.held.back) leaveSubscreen();
		}
		menuPad.step = pad.step;
		menuPad.held = { choose: pad.choose, back: pad.back, start: pad.start };
	}

	function startBound() {
		return ACTIONS.some(function (action) {
			var pad = state.controls.bindings[action.id].pad;
			return pad && pad.type === 'button' && pad.index === 9;
		});
	}

	function leaveSubscreen() {
		if (!ui.overlayPause.hidden) resume();
		else if (!ui.statsModal.hidden) closeStats();
		else if (!ui.nameModal.hidden) closeName(false);
		else if (!ui.graphicsModal.hidden) closeGraphics();
		else if (!ui.controlsModal.hidden) closeControls();
	}

	function onKeyDown(event) {
		var capture = state.capture;
		if (capture) {
			event.preventDefault();
			if (capture.kind === 'key') {
				if (event.code === 'Escape') cancelCapture();
				else finishCapture(event.code);
			} else if (event.code === 'Escape') {
				cancelCapture();
			}
			return;
		}
		if (!ui.statsModal.hidden) {
			/* (STATS: left and right the AI model, up and down the tab, Esc or Backspace back) */
			var move = { ArrowLeft: [0, -1], ArrowRight: [0, 1], ArrowUp: [-1, 0], ArrowDown: [1, 0] }[event.code];
			if (move) {
				event.preventDefault();
				if (move[1]) statsModel(move[1]);
				else statsTab(move[0]);
				return;
			}
			if (event.code === 'Escape' || event.code === 'Backspace') {
				event.preventDefault();
				closeStats();
				return;
			}
		}
		if (event.code === 'Escape' && state.phase === PHASE.FIGHT) {
			event.preventDefault();
			if (state.paused) resume();
			else pause();
			return;
		}
		if (!ui.nameModal.hidden && typeName(event)) return;
		if (!state.inputEnabled && moveInMenu(event)) return;
		if (!ui.graphicsModal.hidden) {
			if (event.code === 'Escape') {
				event.preventDefault();
				closeGraphics();
			}
			return;
		}
		if (!ui.controlsModal.hidden) {
			if (event.code === 'Escape') {
				event.preventDefault();
				closeControls();
			}
			return;
		}
		if (!state.inputEnabled) return;
		if (isMappedKey(event.code)) {
			event.preventDefault();
			state.heldKeys.add(event.code);
		}
	}

	function onKeyUp(event) {
		state.heldKeys.delete(event.code);
	}

	function onBlur() {
		state.heldKeys.clear();
	}

	function onVisibility() {
		if (document.hidden) state.heldKeys.clear();
	}

	function onGamepadChange() {
		if (!ui.controlsModal.hidden) populateGamepadSelect();
	}

	buildControlRows();
	applyScreenSize();
	showVersion();
	showPlayerName();
	applyMusic();
	ui.btnStart5.addEventListener('click', function () { startGame(5); });
	ui.btnStart.addEventListener('click', function () { startGame(10); });
	ui.btnControls.addEventListener('click', openControls);
	ui.btnGraphics.addEventListener('click', openGraphics);
	ui.btnName.addEventListener('click', openName);
	ui.btnMusic.addEventListener('click', toggleMusic);
	ui.btnStats.addEventListener('click', openStats);
	ui.statsTabs.forEach(function (button, index) {
		button.addEventListener('click', function () { state.stats.tab = index; renderStats(); });
	});
	ui.statsModel.addEventListener('click', function () { statsModel(1); });
	ui.nameRandom.addEventListener('click', function () {
		state.nameDraft = randomName();
		setText(ui.nameText, state.nameDraft);
	});
	ui.nameDone.addEventListener('click', function () { closeName(true); });
	ui.graphicsScale.addEventListener('click', nextScreenSize);
	ui.graphicsDone.addEventListener('click', closeGraphics);
	ui.controlsDone.addEventListener('click', closeControls);
	ui.resultMenu.addEventListener('click', returnToMenu);
	ui.pauseResume.addEventListener('click', resume);
	ui.pauseMenu.addEventListener('click', returnToMenu);
	ui.resultControls.addEventListener('click', openControls);
	ui.resultDownload.addEventListener('click', downloadReplay);

	ui.controlsReset.addEventListener('click', function () {
		cancelCapture();
		state.controls = normalizeControls(null);
		saveControls();
		updateBindingLabels();
		populateGamepadSelect();
	});

	ui.padSelect.addEventListener('click', nextGamepad);

	window.addEventListener('keydown', onKeyDown);
	window.addEventListener('keyup', onKeyUp);
	window.addEventListener('blur', onBlur);
	document.addEventListener('visibilitychange', onVisibility);
	window.addEventListener('gamepadconnected', onGamepadChange);
	window.addEventListener('gamepaddisconnected', onGamepadChange);

	window.SSF2TWeb = {
		module: null,
		onReady: onReady,
		readPad: readPad,
		presentFrame: presentFrame,
		drawing: webgl ? 'webgl' : '2d'
	};
})();
