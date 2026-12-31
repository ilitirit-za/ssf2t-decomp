/*
 * The game's own letters on the page: its 8x8 text font and the name entry's 16x16, read from its graphics once the
 * game data is loaded (main.cpp's web_font), each character as wide as its lit columns. Text is drawn into a canvas
 * at the font's own pixels with a black outline, its shading (pens 7, dark at the bottom, to 14, light at the top)
 * ramped between two colours, and shown at the size of the game's pixels (CSS --gp).
 *
 * An element with data-font ("small" or "large") and data-tint shows its text this way; GameLetters.set changes the
 * text. A button is drawn twice, its second tint (data-lit) shown when it is hovered or focused.
 */
(function () {
	'use strict';

	var FIRST = 0x20;
	var COUNT = 0x60;
	var TINTS = {
		white: ['#ffffff', '#8890b0'],
		gold:  ['#fff8a0', '#e86000'],
		red:   ['#ffb0a0', '#c00010'],
		blue:  ['#c8f0ff', '#2850f0'],
		grey:  ['#a8a8b8', '#505060'],
		dim:   ['#686878', '#303040']
	};

	var fonts = null;

	function rgb(hex) {
		return [parseInt(hex.slice(1, 3), 16), parseInt(hex.slice(3, 5), 16), parseInt(hex.slice(5, 7), 16)];
	}

	function readFont(module, large) {
		var size = large ? 16 : 8;
		var width = 16 * size;
		var pointer = module._web_font(large ? 1 : 0);
		var pens = module.HEAPU8.slice(pointer, pointer + width * 6 * size);
		var left = [], widths = [];
		for (var index = 0; index < COUNT; index++) {
			var first = size, last = -1;
			var x0 = (index % 16) * size, y0 = Math.floor(index / 16) * size;
			for (var y = 0; y < size; y++)
				for (var x = 0; x < size; x++) {
					var pen = pens[(y0 + y) * width + x0 + x];
					if (pen !== 15 && pen >= 7) {
						if (x < first) first = x;
						if (x > last) last = x;
					}
				}
			left.push(last >= 0 ? first : 0);
			widths.push(last >= 0 ? last - first + 1 : 0);
		}
		widths[0] = large ? 6 : 4;
		lowLine(pens, width, size, left, widths);
		if (large) swapCells(pens, width, size, left, widths, 0x2C - FIRST, 0x2E - FIRST);
		return { size: size, width: width, pens: pens, left: left, widths: widths };
	}

	/* The large font has its comma and full stop the other way round (2Ch a dot, 2Eh a comma): put back, so that a
	   time's milliseconds, 5:53.436, are after a dot */
	function swapCells(pens, width, size, left, widths, a, b) {
		var at = function (index) { return { x: (index % 16) * size, y: Math.floor(index / 16) * size }; };
		var one = at(a), two = at(b);
		for (var y = 0; y < size; y++)
			for (var x = 0; x < size; x++) {
				var p = (one.y + y) * width + one.x + x, q = (two.y + y) * width + two.x + x;
				var kept = pens[p];
				pens[p] = pens[q];
				pens[q] = kept;
			}
		var l = left[a], w = widths[a];
		left[a] = left[b];
		widths[a] = widths[b];
		left[b] = l;
		widths[b] = w;
	}

	/* The fonts' 5Fh is a line at the top of the cell, not a low line: the hyphen's pixels put in its place, moved
	   down to the foot of the capitals (the last lit row of A) */
	function lowLine(pens, width, size, left, widths) {
		var cell = function (index) { return { x: (index % 16) * size, y: Math.floor(index / 16) * size }; };
		var lit = function (index, x, y) {
			var at = cell(index), pen = pens[(at.y + y) * width + at.x + x];
			return pen !== 15 && pen >= 7;
		};
		var lastRow = function (index) {
			for (var y = size - 1; y >= 0; y--)
				for (var x = 0; x < size; x++) if (lit(index, x, y)) return y;
			return -1;
		};
		var hyphen = 0x2D - FIRST, line = 0x5F - FIRST;
		var shift = lastRow(0x41 - FIRST) - lastRow(hyphen);
		var from = cell(hyphen), to = cell(line);
		for (var y = 0; y < size; y++)
			for (var x = 0; x < size; x++) {
				var source = y - shift;
				pens[(to.y + y) * width + to.x + x] = source >= 0 && source < size
					? pens[(from.y + source) * width + from.x + x] : 15;
			}
		left[line] = left[hyphen];
		widths[line] = widths[hyphen];
	}

	/* (characters the fonts do not have, as the nearest they do) */
	function plain(text) {
		return String(text)
			.replace(/[…]/g, '...')
			.replace(/[–—−]/g, '-')
			.replace(/·/g, '-')
			.replace(/↑/g, 'UP').replace(/↓/g, 'DOWN').replace(/←/g, 'LEFT').replace(/→/g, 'RIGHT')
			.replace(/[^\x20-\x7f]/g, '?');
	}

	function measure(font, text) {
		var width = 0;
		for (var i = 0; i < text.length; i++) width += font.widths[text.charCodeAt(i) - FIRST] + 1;
		return width > 0 ? width - 1 : 0;
	}

	/* The text in lines no wider than 'most' of the font's pixels (0: one line), broken between words */
	function wrapped(font, text, most) {
		if (!most) return [text];
		var lines = [], line = '';
		text.split(' ').forEach(function (word) {
			var tried = line ? line + ' ' + word : word;
			if (line && measure(font, tried) > most) {
				lines.push(line);
				line = word;
			} else {
				line = tried;
			}
		});
		lines.push(line);
		return lines;
	}

	/* A canvas of the text: a pixel of outline around the letters */
	function draw(font, text, tint) {
		var colours = TINTS[tint] || TINTS.white;
		var light = rgb(colours[0]), dark = rgb(colours[1]);
		var width = measure(font, text) + 2, height = font.size + 2;
		var canvas = document.createElement('canvas');
		canvas.width = Math.max(1, width);
		canvas.height = height;
		var context = canvas.getContext('2d');
		var image = context.createImageData(canvas.width, height);
		var data = image.data;
		var lit = new Uint8Array(canvas.width * height);
		var x = 1;
		for (var i = 0; i < text.length; i++) {
			var index = text.charCodeAt(i) - FIRST;
			var x0 = (index % 16) * font.size + font.left[index], y0 = Math.floor(index / 16) * font.size;
			for (var row = 0; row < font.size; row++)
				for (var column = 0; column < font.widths[index]; column++) {
					var pen = font.pens[(y0 + row) * font.width + x0 + column];
					if (pen === 15 || pen < 7) continue;
					var t = (pen - 7) / 7;
					var at = (row + 1) * canvas.width + x + column;
					lit[at] = 1;
					data[at * 4] = dark[0] + (light[0] - dark[0]) * t;
					data[at * 4 + 1] = dark[1] + (light[1] - dark[1]) * t;
					data[at * 4 + 2] = dark[2] + (light[2] - dark[2]) * t;
					data[at * 4 + 3] = 255;
				}
			x += font.widths[index] + 1;
		}
		for (var y = 0; y < height; y++)
			for (var u = 0; u < canvas.width; u++) {
				var here = y * canvas.width + u;
				if (lit[here]) continue;
				var near = false;
				for (var dy = -1; dy <= 1 && !near; dy++)
					for (var dx = -1; dx <= 1 && !near; dx++) {
						var yy = y + dy, xx = u + dx;
						if (yy >= 0 && yy < height && xx >= 0 && xx < canvas.width && lit[yy * canvas.width + xx]) near = true;
					}
				if (near) data[here * 4 + 3] = 255;
			}
		context.putImageData(image, 0, 0);
		canvas.style.width = 'calc(var(--gp) * ' + canvas.width + ')';
		canvas.style.height = 'calc(var(--gp) * ' + height + ')';
		canvas.setAttribute('aria-hidden', 'true');
		return canvas;
	}

	function paint(element) {
		var text = element.dataset.text;
		if (text === undefined) text = element.dataset.text = element.textContent.replace(/\s+/g, ' ').trim();
		if (element.tagName === 'BUTTON' || element.hasAttribute('aria-label')) element.setAttribute('aria-label', text);
		if (!fonts) {
			element.textContent = text;
			return;
		}
		var font = fonts[element.dataset.font === 'large' ? 1 : 0];
		var shown = plain(element.dataset.upper === 'false' ? text : text.toUpperCase());
		element.textContent = '';
		element.classList.add('lettered');
		wrapped(font, shown, element.dataset.wrap ? parseInt(element.dataset.wrap, 10) : 0).forEach(function (text) {
			var line = draw(font, text, element.dataset.tint || 'white');
			line.className = 'letters';
			element.appendChild(line);
		});
		if (element.dataset.lit) {
			var lit = draw(font, shown, element.dataset.lit);
			lit.className = 'letters lit';
			element.appendChild(lit);
		}
		if (element.tagName !== 'BUTTON' && !element.hasAttribute('aria-label')) {
			var spoken = document.createElement('span');
			spoken.className = 'spoken';
			spoken.textContent = text;
			element.appendChild(spoken);
		}
	}

	window.GameLetters = {
		/* the fonts from the game's graphics, and every lettered element drawn with them */
		load: function (module) {
			if (!module || !module._web_font) return;
			fonts = [readFont(module, false), readFont(module, true)];
			document.documentElement.classList.add('game-letters');
			Array.prototype.forEach.call(document.querySelectorAll('[data-font]'), paint);
		},
		set: function (element, text) {
			text = String(text);
			var shown = text + '|' + (element.dataset.tint || '');
			if (element.dataset.shown === shown) return;
			element.dataset.text = text;
			if (fonts) element.dataset.shown = shown;
			paint(element);
		}
	};
})();
