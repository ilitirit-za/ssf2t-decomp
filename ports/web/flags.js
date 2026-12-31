/*
 * Countries' flags for STATS: the emoji font's own (Noto Color Emoji, SIL Open Font License 1.1), drawn once into a
 * sheet by tools/flag_sheet.js (flags.webp, its index flags.json), so that a flag looks the same in every browser,
 * Windows' too, which draws no flag emoji. The sheet is fetched the first time a flag is asked for; GameFlags.ready
 * says when it is in. A country without a flag in it is left to its two letters (GameFlags.draw: null).
 */
(function () {
	'use strict';

	var sheet = null, index = null, loading = null;
	var SHOWN_W = 14, SHOWN_H = 10;    /* (a flag's size in the game's pixels, as the table shows it) */

	function load() {
		if (!loading)
			loading = Promise.all([
				fetch('./flags.json').then(function (response) { return response.json(); }),
				new Promise(function (resolve, reject) {
					var image = new Image();
					image.onload = function () { resolve(image); };
					image.onerror = reject;
					image.src = './flags.webp';
				})
			]).then(function (got) {
				index = got[0];
				sheet = got[1];
			}).catch(function () {
				index = { flags: {} };    /* (no sheet: every country its two letters) */
			});
		return loading;
	}

	window.GameFlags = {
		/* the sheet fetched, then 'then' called (at once if it is in already) */
		ready: function (then) {
			if (index) then();
			else load().then(then);
		},
		/* a canvas of the flag of 'code' (ISO 3166 alpha-2), the sheet's cell for it; null when there is none, or the
		   sheet is not in yet */
		draw: function (code) {
			if (!sheet || !index) return null;
			var at = index.flags[String(code || '').toUpperCase()];
			if (at === undefined) return null;
			var cell = index.cell, columns = index.columns;
			var canvas = document.createElement('canvas');
			canvas.width = cell[0];
			canvas.height = cell[1];
			canvas.getContext('2d').drawImage(sheet, (at % columns) * cell[0], Math.floor(at / columns) * cell[1],
				cell[0], cell[1], 0, 0, cell[0], cell[1]);
			canvas.className = 'flag';
			canvas.style.width = 'calc(var(--gp) * ' + SHOWN_W + ')';
			canvas.style.height = 'calc(var(--gp) * ' + SHOWN_H + ')';
			canvas.setAttribute('aria-hidden', 'true');
			return canvas;
		}
	};
})();
