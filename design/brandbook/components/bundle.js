/* @ds-bundle: {"format":4,"namespace":"Tremoloop","components":[{"name":"Logo"},{"name":"Icon"},{"name":"Button"},{"name":"StateBadge"},{"name":"Panel"},{"name":"SpaceKey"},{"name":"BeatCounter"},{"name":"KvadratStrip"},{"name":"CueRail"},{"name":"LayerTrack"},{"name":"SetlistRow"},{"name":"LevelMeter"},{"name":"CueKit"},{"name":"DjangoSprite"},{"name":"DjangoStage"}]} */
(function () {
  "use strict";
  var React = window.React;
  var h = React.createElement;
  var ART = {"mark": "M5 0h6v1h-6zM3 1h10v1h-10zM2 2h4v1h-4zM10 2h4v1h-4zM1 3h3v1h-3zM9 3h2v1h-2zM12 3h3v1h-3zM1 4h2v1h-2zM7 4h4v1h-4zM13 4h2v1h-2zM0 5h3v1h-3zM5 5h4v1h-4zM13 5h3v1h-3zM0 6h2v1h-2zM5 6h2v1h-2zM9 6h2v1h-2zM14 6h2v1h-2zM0 7h2v1h-2zM7 7h4v1h-4zM14 7h2v1h-2zM0 8h2v1h-2zM5 8h4v1h-4zM14 8h2v1h-2zM0 9h2v1h-2zM5 9h2v1h-2zM9 9h2v1h-2zM14 9h2v1h-2zM0 10h3v1h-3zM7 10h4v1h-4zM13 10h3v1h-3zM1 11h2v1h-2zM5 11h4v1h-4zM13 11h2v1h-2zM1 12h3v1h-3zM5 12h2v1h-2zM12 12h3v1h-3zM2 13h4v1h-4zM10 13h4v1h-4zM3 14h10v1h-10zM5 15h6v1h-6z", "wordmark": "M0 0h6v1h-6zM7 0h5v1h-5zM14 0h6v1h-6zM21 0h2v1h-2zM26 0h2v1h-2zM30 0h4v1h-4zM36 0h2v1h-2zM44 0h3v1h-3zM49 0h3v1h-3zM54 0h5v1h-5zM2 1h2v1h-2zM7 1h2v1h-2zM11 1h2v1h-2zM14 1h2v1h-2zM21 1h3v1h-3zM25 1h3v1h-3zM29 1h2v1h-2zM33 1h2v1h-2zM36 1h2v1h-2zM43 1h2v1h-2zM47 1h2v1h-2zM51 1h2v1h-2zM54 1h2v1h-2zM58 1h2v1h-2zM2 2h2v1h-2zM7 2h2v1h-2zM11 2h2v1h-2zM14 2h2v1h-2zM21 2h7v1h-7zM29 2h2v1h-2zM33 2h2v1h-2zM36 2h2v1h-2zM43 2h2v1h-2zM47 2h2v1h-2zM51 2h2v1h-2zM54 2h2v1h-2zM58 2h2v1h-2zM2 3h2v1h-2zM7 3h5v1h-5zM14 3h5v1h-5zM21 3h2v1h-2zM24 3h1v1h-1zM26 3h2v1h-2zM29 3h2v1h-2zM33 3h2v1h-2zM36 3h2v1h-2zM43 3h2v1h-2zM47 3h2v1h-2zM51 3h2v1h-2zM54 3h5v1h-5zM2 4h2v1h-2zM7 4h2v1h-2zM10 4h2v1h-2zM14 4h2v1h-2zM21 4h2v1h-2zM26 4h2v1h-2zM29 4h2v1h-2zM33 4h2v1h-2zM36 4h2v1h-2zM43 4h2v1h-2zM47 4h2v1h-2zM51 4h2v1h-2zM54 4h2v1h-2zM2 5h2v1h-2zM7 5h2v1h-2zM11 5h2v1h-2zM14 5h2v1h-2zM21 5h2v1h-2zM26 5h2v1h-2zM29 5h2v1h-2zM33 5h2v1h-2zM36 5h2v1h-2zM43 5h2v1h-2zM47 5h2v1h-2zM51 5h2v1h-2zM54 5h2v1h-2zM2 6h2v1h-2zM7 6h2v1h-2zM11 6h2v1h-2zM14 6h6v1h-6zM21 6h2v1h-2zM26 6h2v1h-2zM30 6h4v1h-4zM36 6h6v1h-6zM44 6h3v1h-3zM49 6h3v1h-3zM54 6h2v1h-2z", "wordmarkW": 60, "icons": {"rec": "M2 0h4v1h-4zM1 1h6v1h-6zM0 2h8v1h-8zM0 3h8v1h-8zM0 4h8v1h-8zM0 5h8v1h-8zM1 6h6v1h-6zM2 7h4v1h-4z", "play": "M0 0h2v1h-2zM0 1h4v1h-4zM0 2h6v1h-6zM0 3h8v1h-8zM0 4h8v1h-8zM0 5h6v1h-6zM0 6h4v1h-4zM0 7h2v1h-2z", "stop": "M1 1h6v1h-6zM1 2h6v1h-6zM1 3h6v1h-6zM1 4h6v1h-6zM1 5h6v1h-6zM1 6h6v1h-6z", "break": "M1 1h2v1h-2zM5 1h2v1h-2zM1 2h2v1h-2zM5 2h2v1h-2zM1 3h2v1h-2zM5 3h2v1h-2zM1 4h2v1h-2zM5 4h2v1h-2zM1 5h2v1h-2zM5 5h2v1h-2zM1 6h2v1h-2zM5 6h2v1h-2z", "loop": "M1 2h2v1h-2zM5 2h2v1h-2zM0 3h1v1h-1zM3 3h2v1h-2zM7 3h1v1h-1zM0 4h1v1h-1zM3 4h2v1h-2zM7 4h1v1h-1zM1 5h2v1h-2zM5 5h2v1h-2z", "undo": "M2 1h1v1h-1zM1 2h2v1h-2zM0 3h7v1h-7zM1 4h2v1h-2zM7 4h1v1h-1zM2 5h1v1h-1zM7 5h1v1h-1zM6 6h1v1h-1zM2 7h4v1h-4z", "next": "M0 1h1v1h-1zM3 1h1v1h-1zM7 1h1v1h-1zM0 2h2v1h-2zM3 2h2v1h-2zM7 2h1v1h-1zM0 3h6v1h-6zM7 3h1v1h-1zM0 4h6v1h-6zM7 4h1v1h-1zM0 5h2v1h-2zM3 5h2v1h-2zM7 5h1v1h-1zM0 6h1v1h-1zM3 6h1v1h-1zM7 6h1v1h-1z", "bass": "M3 0h2v1h-2zM3 1h2v1h-2zM3 2h2v1h-2zM3 3h2v1h-2zM0 4h8v1h-8zM1 5h6v1h-6zM2 6h4v1h-4zM3 7h2v1h-2z", "pompe": "M3 1h1v1h-1zM7 1h1v1h-1zM3 2h1v1h-1zM7 2h1v1h-1zM3 3h1v1h-1zM7 3h1v1h-1zM3 4h1v1h-1zM7 4h1v1h-1zM1 5h1v1h-1zM3 5h1v1h-1zM5 5h1v1h-1zM7 5h1v1h-1zM1 6h1v1h-1zM3 6h1v1h-1zM5 6h1v1h-1zM7 6h1v1h-1zM1 7h1v1h-1zM3 7h1v1h-1zM5 7h1v1h-1zM7 7h1v1h-1z", "solo": "M3 0h4v1h-4zM3 1h1v1h-1zM6 1h2v1h-2zM3 2h1v1h-1zM3 3h1v1h-1zM3 4h1v1h-1zM1 5h3v1h-3zM0 6h4v1h-4zM1 7h2v1h-2z", "drums": "M1 0h1v1h-1zM6 0h1v1h-1zM2 1h1v1h-1zM5 1h1v1h-1zM1 2h6v1h-6zM0 3h1v1h-1zM7 3h1v1h-1zM0 4h8v1h-8zM0 5h1v1h-1zM7 5h1v1h-1zM0 6h1v1h-1zM7 6h1v1h-1zM1 7h6v1h-6z", "wave": "M0 2h4v1h-4zM7 2h1v1h-1zM3 3h1v1h-1zM7 3h1v1h-1zM3 4h1v1h-1zM7 4h1v1h-1zM3 5h5v1h-5z", "space": "M0 3h1v1h-1zM7 3h1v1h-1zM0 4h1v1h-1zM7 4h1v1h-1zM0 5h8v1h-8z", "up": "M3 0h2v1h-2zM2 1h4v1h-4zM1 2h6v1h-6zM0 3h8v1h-8zM3 4h2v1h-2zM3 5h2v1h-2zM3 6h2v1h-2zM3 7h2v1h-2z", "down": "M3 0h2v1h-2zM3 1h2v1h-2zM3 2h2v1h-2zM3 3h2v1h-2zM0 4h8v1h-8zM1 5h6v1h-6zM2 6h4v1h-4zM3 7h2v1h-2z"}};

  function cx() {
    var out = [];
    for (var i = 0; i < arguments.length; i++) if (arguments[i]) out.push(arguments[i]);
    return out.join(" ");
  }
  function omit(obj, keys) {
    var out = {};
    for (var k in obj) if (Object.prototype.hasOwnProperty.call(obj, k) && keys.indexOf(k) < 0) out[k] = obj[k];
    return out;
  }
  function clamp(v, a, b) { return Math.max(a, Math.min(b, v)); }
  function beatStyle(bpm) { return bpm ? { "--tl-beat": (60 / bpm).toFixed(3) + "s" } : undefined; }
  function px(size, text, extra) {
    return h("span", { className: cx("tl-px", size === 8 ? "tl-px-8" : "tl-px-16", extra) }, text);
  }

  /* ---------- Icon ---------- */
  function Icon(p) {
    var d = ART.icons[p.name];
    if (!d) return null;
    var size = p.size || 32;
    return h("svg", {
      className: cx("tl-icon", p.className), viewBox: "0 0 8 8", width: size, height: size,
      shapeRendering: "crispEdges", fill: "currentColor", style: p.style,
      role: p.title ? "img" : undefined, "aria-hidden": p.title ? undefined : true
    }, p.title ? h("title", null, p.title) : null, h("path", { d: d }));
  }
  Icon.names = Object.keys(ART.icons);

  /* ---------- Logo ---------- */
  function Logo(p) {
    var kind = p.kind || "lockup";
    var s = p.scale || 2;
    var tone = p.tone || "brass";
    var mark = h("svg", { className: "tl-logo__mark", viewBox: "0 0 16 16", width: 16 * s, height: 16 * s, shapeRendering: "crispEdges", fill: "currentColor", "aria-hidden": true }, h("path", { d: ART.mark }));
    var ws = kind === "lockup" ? s * 2 : s;
    var word = h("svg", { className: "tl-logo__word", viewBox: "0 0 " + ART.wordmarkW + " 7", width: ART.wordmarkW * ws, height: 7 * ws, shapeRendering: "crispEdges", fill: "currentColor", "aria-hidden": true }, h("path", { d: ART.wordmark }));
    return h("span", { className: cx("tl-logo", "tl-logo--" + tone, p.className), style: { gap: 6 * s }, role: "img", "aria-label": "TREMOLOOP" },
      kind !== "wordmark" ? mark : null,
      kind !== "mark" ? word : null);
  }

  /* ---------- Button ---------- */
  function Button(p) {
    var variant = p.variant || "quiet";
    var lg = p.size === "lg";
    var rest = omit(p, ["variant", "size", "icon", "pressed", "className", "children"]);
    return h("button", Object.assign({ type: "button" }, rest, {
      className: cx("tl-btn tl-notch-1", variant !== "quiet" && "tl-btn--" + variant, lg && "tl-btn--lg", p.pressed && "is-pressed", p.className)
    }), p.icon ? h(Icon, { name: p.icon, size: lg ? 32 : 16 }) : null, p.children);
  }

  /* ---------- StateBadge ---------- */
  var STATES = {
    empty: { label: "Пусто", icon: null },
    ready: { label: "Готов", icon: null },
    armed: { label: "Ждёт долю", icon: null },
    rec: { label: "Запись", icon: "rec" },
    loop: { label: "Петля", icon: "loop" },
    "break": { label: "Брейк", icon: "break" },
    muted: { label: "Тишина", icon: "stop" }
  };
  function StateBadge(p) {
    var key = STATES[p.state] ? p.state : "ready";
    var s = STATES[key];
    return h("span", { className: cx("tl-badge tl-notch-1", "tl-badge--" + key, p.className), style: beatStyle(p.bpm) },
      s.icon ? h(Icon, { name: s.icon, size: 16 }) : null, p.children || s.label);
  }

  /* ---------- Panel ---------- */
  function Panel(p) {
    return h("section", { className: cx("tl-panel tl-notch-2", p.className), style: p.style },
      p.title ? h("h2", { className: "tl-panel__title" }, p.title, p.aside ? h("span", { className: "tl-panel__aside" }, p.aside) : null) : null,
      h("div", { className: "tl-panel__body" }, p.children));
  }

  /* ---------- SpaceKey ---------- */
  function SpaceKey(p) {
    var hold = clamp(p.hold || 0, 0, 1);
    var on = Math.round(hold * 8);
    var armed = p.armed != null && p.armed !== false;
    var segs = [];
    for (var i = 0; i < 8; i++) segs.push(h("span", { key: i, className: cx("tl-space__seg", i < on && "is-on") }));
    var label = armed
      ? px(8, "Ждёт долю" + (typeof p.armed === "number" ? " · " + p.armed : ""), "tl-space__wait")
      : px(8, p.label || "По пробелу", "tl-space__label");
    return h("div", {
      className: cx("tl-space tl-notch-2", armed && "is-armed", p.idle && "is-idle", p.pressed && "is-pressed", p.className),
      style: beatStyle(p.bpm), role: "status", "aria-live": "polite"
    },
      h("div", { className: "tl-space__key" }, h(Icon, { name: "space", size: 48 }), px(8, "Пробел")),
      h("div", { className: "tl-space__cue" }, label,
        h("div", { className: "tl-space__text" }, p.cue)),
      h("div", { className: "tl-space__hold" }, px(8, p.holdLabel || "Держи — назад"),
        h("div", { className: "tl-space__bar", "aria-hidden": true }, segs)));
  }

  /* ---------- BeatCounter ---------- */
  function BeatCounter(p) {
    var beats = p.beats || 4;
    var bar = p.bar || 1;
    var beat = p.beat || 1;
    var flash = p.flash != null ? p.flash : beat === 1;
    var cells = [];
    for (var i = 1; i <= beats; i++) cells.push(h("span", { key: i, className: cx("tl-beat__cell", i === 1 && "is-one", i === beat && "is-now") }));
    return h("div", { className: cx("tl-beat", p.className) },
      h("div", { className: cx("tl-beat__num", flash && "is-flash"), "aria-label": "Такт " + bar + ", доля " + beat },
        String(bar), h("span", { className: "tl-beat__sep" }, "·"), String(beat)),
      h("div", { className: "tl-beat__row", "aria-hidden": true }, cells),
      p.label === false ? null : px(8, p.label || "Такт · доля", "tl-beat__label"));
  }

  /* ---------- KvadratStrip ---------- */
  function KvadratStrip(p) {
    var bars = p.bars || 8;
    var pos = clamp(p.pos || 0, 0, bars);
    var state = p.state || "loop";
    var tiles = [];
    for (var i = 0; i < bars; i++) {
      var frac = state === "empty" ? 0 : Math.floor(clamp(pos - i, 0, 1) * 8) / 8;
      var now = state !== "empty" && i === Math.min(Math.floor(pos), bars - 1);
      tiles.push(h("span", { key: i, className: cx("tl-kv__tile", now && "is-now") },
        frac > 0 ? h("span", { className: "tl-kv__fill", style: { width: frac * 100 + "%" } }) : null));
    }
    var bar = Math.min(Math.floor(pos) + 1, bars);
    return h("div", { className: cx("tl-kv", "tl-kv--" + state, p.className) },
      h("div", { className: "tl-kv__row" },
        p.section ? h("span", { className: "tl-kv__sec", title: "Секция " + p.section }, p.section) : null,
        tiles),
      h("div", { className: "tl-kv__meta" },
        px(8, p.label || "Квадрат · " + bars + " тактов"),
        px(8, state === "empty" ? "Пусто" : "Такт " + bar + " из " + bars)));
  }

  /* ---------- CueRail ---------- */
  function CueRail(p) {
    var cur = p.current || 0;
    return h("ol", { className: cx("tl-cues", p.className), "aria-label": "Сценарий песни" },
      (p.cues || []).map(function (c, i) {
        var st = i < cur ? "is-done" : i === cur ? "is-now" : i === cur + 1 ? "is-next" : "";
        return h("li", { key: i, className: cx("tl-cue tl-notch-1", st), "aria-current": i === cur ? "step" : undefined },
          c.icon ? h(Icon, { name: c.icon, size: 16 }) : null, c.label);
      }));
  }

  /* ---------- LayerTrack ---------- */
  var KIND_ICON = { bass: "bass", pompe: "pompe", drums: "drums", solo: "solo" };
  function wavePath(wave, empty) {
    var d = "";
    for (var i = 0; i < 16; i++) {
      var v = empty ? 0 : (wave && wave[i] != null ? wave[i] : 0);
      var hgt = Math.max(1, Math.round(clamp(v, 0, 1) * 7));
      var y = Math.floor((7 - hgt) / 2);
      d += "M" + i * 2 + " " + y + "h1v" + hgt + "h-1z";
    }
    return d;
  }
  function LayerTrack(p) {
    var state = p.state || "empty";
    return h("div", { className: cx("tl-layer tl-notch-1", "tl-layer--" + state, p.className) },
      h("span", { className: "tl-layer__icon" }, h(Icon, { name: KIND_ICON[p.kind] || "wave", size: 32 })),
      h("div", { className: "tl-layer__name" }, px(16, p.name), p.note ? h("span", { className: "tl-layer__note" }, p.note) : null),
      h("svg", { className: "tl-layer__wave", viewBox: "0 0 31 7", width: 124, height: 28, shapeRendering: "crispEdges", fill: "currentColor", "aria-hidden": true },
        h("path", { d: wavePath(p.wave, state === "empty" || state === "armed") })),
      h(StateBadge, { state: state, bpm: p.bpm }));
  }

  /* ---------- SetlistRow ---------- */
  var SONG_TAG = { current: "Играем", next: "Следом", done: "Сыграно", later: "" };
  function SetlistRow(p) {
    var state = p.state || "later";
    var meta = p.meta || [p.keySig, p.tempo ? p.tempo + " bpm" : null, p.form].filter(Boolean).join(" · ");
    var tag = p.tag != null ? p.tag : SONG_TAG[state];
    return h("div", { className: cx("tl-song tl-notch-1", "tl-song--" + state, p.className), "aria-current": state === "current" ? "true" : undefined },
      h("span", { className: "tl-song__n" }, String(p.n)),
      h("div", { className: "tl-song__body" },
        h("div", { className: "tl-song__title" }, p.title),
        meta ? h("div", { className: "tl-song__meta" }, meta) : null),
      tag ? px(8, tag, "tl-song__tag") : null);
  }

  /* ---------- LevelMeter ---------- */
  function LevelMeter(p) {
    var n = p.segments || 16;
    var lit = Math.round(clamp(p.level || 0, 0, 1) * n);
    var peak = p.peak != null ? Math.min(n - 1, Math.round(clamp(p.peak, 0, 1) * n) - 1) : -1;
    var segs = [];
    for (var i = 0; i < n; i++) {
      var f = (i + 1) / n;
      segs.push(h("span", { key: i, className: cx("tl-meter__seg", i < lit && "is-on", f > 0.7 && "is-hot", f > 0.9 && "is-clip", i === peak && i >= lit && "is-peak") }));
    }
    return h("div", { className: cx("tl-meter", p.className), role: "meter", "aria-valuemin": 0, "aria-valuemax": 1, "aria-valuenow": p.level || 0, "aria-label": p.label || "Вход" },
      px(8, p.label || "Вход", "tl-dim"), h("div", { className: "tl-meter__bar" }, segs));
  }

  /* ---------- звук: сигналы в духе приставки ---------- */
  var ctx = null, waves = {};
  function audio() {
    if (!ctx) {
      var C = window.AudioContext || window.webkitAudioContext;
      if (!C) return null;
      ctx = new C();
    }
    if (ctx.state === "suspended") ctx.resume();
    return ctx;
  }
  function pulseWave(c, duty) {
    var key = "p" + duty;
    if (waves[key]) return waves[key];
    var n = 48, re = new Float32Array(n), im = new Float32Array(n);
    for (var k = 1; k < n; k++) re[k] = (2 / (k * Math.PI)) * Math.sin(k * Math.PI * duty);
    return (waves[key] = c.createPeriodicWave(re, im));
  }
  function tone(c, t, o) {
    var vol = o.vol || 0.14;
    var g = c.createGain();
    g.gain.setValueAtTime(0, t);
    g.gain.linearRampToValueAtTime(vol, t + 0.003);
    g.gain.setValueAtTime(vol, t + o.dur * 0.7);
    g.gain.linearRampToValueAtTime(0, t + o.dur);
    g.connect(c.destination);
    if (o.type === "noise") {
      var len = Math.floor(c.sampleRate * o.dur), buf = c.createBuffer(1, len, c.sampleRate), ch = buf.getChannelData(0), v = 0;
      for (var i = 0; i < len; i++) { if (i % 6 === 0) v = Math.random() * 2 - 1; ch[i] = v; }
      var src = c.createBufferSource(); src.buffer = buf; src.connect(g); src.start(t);
      return;
    }
    var osc = c.createOscillator();
    if (o.type === "triangle") osc.type = "triangle"; else osc.setPeriodicWave(pulseWave(c, o.duty || 0.5));
    osc.frequency.setValueAtTime(o.f, t);
    osc.connect(g); osc.start(t); osc.stop(t + o.dur + 0.02);
  }
  var N = { A2: 110, A3: 220, C4: 261.63, A4: 440, C5: 523.25, E5: 659.25, Fs5: 739.99, G5: 783.99, A5: 880, C6: 1046.5 };
  function seq(notes, step, base) {
    return notes.map(function (f, i) { return Object.assign({ f: f, at: i * step }, base); });
  }
  var CUES = {
    count: { label: "Отсчёт", note: "Четыре щелчка перед песней, «раз» на октаву выше. Пульс 50 %.", plan: [0, 1, 2, 3].map(function (i) { return { f: i === 0 ? N.C6 : N.C5, at: i * 0.3, dur: 0.04, duty: 0.5 }; }) },
    armed: { label: "Ждёт долю", note: "Нажатие принято, действие встанет на сильную долю. Пульс 12,5 %.", plan: seq([N.G5, N.C6], 0.05, { dur: 0.045, duty: 0.125 }) },
    rec: { label: "Запись пошла", note: "Восходящее до-мажорное арпеджио. Пульс 25 %.", plan: seq([N.C5, N.E5, N.G5], 0.035, { dur: 0.034, duty: 0.25 }) },
    closed: { label: "Квадрат замкнут", note: "Треугольник внизу и короткий писк сверху: петля закрылась.", plan: [{ f: N.C4, at: 0, dur: 0.16, type: "triangle", vol: 0.22 }, { f: N.C6, at: 0, dur: 0.06, duty: 0.125, vol: 0.08 }] },
    undo: { label: "Слой снят", note: "То же арпеджио, но вниз.", plan: seq([N.G5, N.E5, N.C5], 0.045, { dur: 0.044, duty: 0.125 }) },
    "break": { label: "Брейк", note: "Шумовой канал, 60 мс: петля замолкает на такт.", plan: [{ at: 0, dur: 0.06, type: "noise", vol: 0.12 }] },
    fin: { label: "Финал", note: "Арпеджио Am6, ля-минорного секстаккорда: так заканчивают у цыган. Конец песни и сета.", plan: [{ f: N.A3, at: 0, dur: 0.6, type: "triangle", vol: 0.2 }].concat(seq([N.A4, N.C5, N.E5, N.Fs5], 0.07, { dur: 0.065, duty: 0.25 })).concat([{ f: N.A5, at: 0.28, dur: 0.3, duty: 0.25 }]) },
    error: { label: "Нельзя", note: "Два низких гудка: нажатие не принято.", plan: [{ f: N.A2, at: 0, dur: 0.08, duty: 0.5, vol: 0.12 }, { f: N.A2, at: 0.12, dur: 0.08, duty: 0.5, vol: 0.12 }] }
  };
  function playCue(name) {
    var cue = CUES[name], c = audio();
    if (!cue || !c) return;
    var t0 = c.currentTime + 0.02;
    cue.plan.forEach(function (o) { tone(c, t0 + o.at, o); });
  }

  /* ---------- CueKit ---------- */
  function CueKit(p) {
    var names = p.only || Object.keys(CUES);
    return h("div", { className: cx("tl-kit", p.className) }, names.map(function (k) {
      var c = CUES[k];
      return h("div", { key: k, className: "tl-kit__item" },
        h(Button, { icon: "play", onClick: function () { playCue(k); } }, c.label),
        p.notes === false ? null : h("span", { className: "tl-kit__note" }, c.note));
    }));
  }

  /* ---------- Джанго: спрайт 16×24 и сцена-платформер ---------- */
  var DJ = {"idle0": ["....KKKKKK......", "..KKKKKKKKKK....", ".KKKKKKHHHHKK...", ".KKKKKKKKKKKKK..", ".KKKKKKKFFFFFK..", ".KKKKFFFKKFFFF..", "..KKFFFFFKFFFFF.", "..KKFFFFFFFFFFFF", "...KFFFFFFKKKKF.", "....FFFFFFFFFF..", ".....FFFFFFFFWWE", ".....SWKKWS.....", "....SSSWWSSSS..K", "...SSSSSWSSSFSbK", "..BBBBSSWSSSbb..", ".BBBBBBSSSbbSS..", "BBBBKFBbbbSSSS..", "BBBBBBBbSSSSS...", ".BBBBBbb.SSS....", "..bbbbS..SSS....", "....SSS..SSS....", "....SSS..SSS....", "...KKKK..KKKKK..", "................"], "idle1": ["....KKKKKK......", "..KKKKKKKKKK....", ".KKKKKKHHHHKK...", ".KKKKKKKKKKKKK..", ".KKKKKKKFFFFFK..", ".KKKKFFFKKFFFF..", "..KKFFFFFKFFFFF.", "..KKFFFFFFFFFFFF", "...KFFFFFFKKKKF.", "....FFFFFFFFFF..", ".....FFFFFFFFWWE", ".....SWKKWS.....", "....SSSWWSSSS..K", "...SSSSSWSSSFSbK", "..BBBBSSWSSSbb..", ".BBBBBBSSSbbSS..", "BBBBKFBbbbSSSS..", "BBBBBBBbSSSSS...", ".BBBBBbb.SSS....", "..bbbbS..SSS....", "....SSS..SSS....", "....SSS..SSSKKK.", "...KKKK..KKKK...", "................"], "run0": ["................", "....KKKKKK......", "..KKKKKKKKKK....", ".KKKKKKHHHHKK...", ".KKKKKKKKKKKKK..", ".KKKKKKKFFFFFK..", ".KKKKFFFKKFFFF..", "..KKFFFFFKFFFFF.", "..KKFFFFFFFFFFFF", "...KFFFFFFKKKKF.", "....FFFFFFFFFF..", ".....FFFFFFFFWWE", ".....SWKKWS.....", "....SSSWWSSSS..K", "...SSSSSWSSSFSbK", "..BBBBSSWSSSbb..", ".BBBBBBSSSbbSS..", "BBBBKFBbbbSSSS..", "BBBBBBBbSSSSS...", ".BBBBBbb..SSS...", ".Sbbbb.....SSS..", "KKS.........SSKK", "KK..........KKKK", "................"], "run1": ["................", "....KKKKKK......", "..KKKKKKKKKK....", ".KKKKKKHHHHKK...", ".KKKKKKKKKKKKK..", ".KKKKKKKFFFFFK..", ".KKKKFFFKKFFFF..", "..KKFFFFFKFFFFF.", "..KKFFFFFFFFFFFF", "...KFFFFFFKKKKF.", "....FFFFFFFFFF..", ".....FFFFFFFFWWE", ".....SWKKWS.....", "....SSSWWSSSS..K", "...SSSSSWSSSFSbK", "..BBBBSSWSSSbb..", ".BBBBBBSSSbbSS..", "BBBBKFBbbbSSSS..", "BBBBBBBbSSSSS...", ".BBBBBbbSSS.....", "..bbbbS.SSSKK...", "...KKKK..KKKK...", "................", "................"], "run2": ["................", "....KKKKKK......", "..KKKKKKKKKK....", ".KKKKKKHHHHKK...", ".KKKKKKKKKKKKK..", ".KKKKKKKFFFFFK..", ".KKKKFFFKKFFFF..", "..KKFFFFFKFFFFF.", "..KKFFFFFFFFFFFF", "...KFFFFFFKKKKF.", "....FFFFFFFFFF..", ".....FFFFFFFFWWE", ".....SWKKWS.....", "....SSSWWSSSS..K", "...SSSSSWSSSFSbK", "..BBBBSSWSSSbb..", ".BBBBBBSSSbbSS..", "BBBBKFBbbbSSSS..", "BBBBBBBbSSSSS...", ".BBBBBbb.SSS....", "..bbbb....SSS...", "..SSS......SSKK.", ".KKKK......KKKK.", "................"], "jump": ["....KKKKKK......", "..KKKKKKKKKK....", ".KKKKKKHHHHKK...", ".KKKKKKKKKKKKK..", ".KKKKKKKFFFFFK..", ".KKKKFFFKKFFFF..", "..KKFFFFFKFFFFF.", "..KKFFFFFFFFFFFF", "...KFFFFFFKKKKF.", "....FFFFFFFFFF..", ".....FFFFFFFFWWE", ".....SWKKWS.....", "....SSSWWSSSS..K", "...SSSSSWSSSFSbK", "..BBBBSSWSSSbb..", ".BBBBBBSSSbbSS..", "BBBBKFBbbbSSSS..", "BBBBBBBbSSSSS...", ".BBBBBbbSSSS....", "..bbbb...SSSSSKK", ".SSS.......SKKK.", "KKS.............", "KK..............", "................"], "strum0": ["....KKKKKK......", "..KKKKKKKKKK....", ".KKKKKKHHHHKK...", ".KKKKKKKKKKKKK..", ".KKKKKKKFFFFFK..", ".KKKKFFFKKFFFF..", "..KKFFFFFKFFFFF.", "..KKFFFFFFFFFFFF", "...KFFFFFFKKKKF.", "....FFFFFFFFFF..", ".....FFFFFFFFWWE", ".....SWKKWS.....", "....SSSWWSSSS..K", "...SSSSSWSSSFSbK", "..BBBFSSWSSSbb..", ".BBBBFBSSSbbSS..", "BBBBKBBbbbSSSS..", "BBBBBBBbSSSSS...", ".BBBBBbb.SSS....", "..bbbbS..SSS....", "....SSS..SSS....", "....SSS..SSS....", "...KKKK..KKKKK..", "................"], "strum1": ["................", "....KKKKKK......", "..KKKKKKKKKK....", ".KKKKKKHHHHKK...", ".KKKKKKKKKKKKK..", ".KKKKKKKFFFFFK..", ".KKKKFFFKKFFFF..", "..KKFFFFFKFFFFF.", "..KKFFFFFFFFFFFF", "...KFFFFFFKKKKF.", "....FFFFFFFFFF..", ".....FFFFFFFFWWE", "....SSSWWSSSS..K", "...SSSSSWSSSFSbK", "..BBBBSSWSSSbb..", ".BBBBBBSSSbbSS..", "BBBBKBBbbbSSSS..", "BBBBBBBbSSSSS...", ".BBBBFbb.SSS....", "..bbbFS..SSS....", "....SSS..SSS....", "....SSS..SSS....", "...KKKK..KKKKK..", "................"], "look": ["....KKKKKK......", "..KKKKKKKKKK....", ".KKKKKKHHHHKK...", ".KKKKKKKKKKKKK..", ".KKKKKKKFFFFFK..", ".KKKKFFFFKFFFF..", "..KKFFFFFFFFFFF.", "..KKFFFFFFFFFFFF", "...KFFFFFFKKKKF.", "....FFFFFFFFFF..", ".....FFFFFFFFWWE", ".....SWKKWS.....", "....SSSWWSSSS..K", "...SSSSSWSSSFSbK", "..BBBBSSWSSSbb..", ".BBBBBBSSSbbSS..", "BBBBKFBbbbSSSS..", "BBBBBBBbSSSSS...", ".BBBBBbb.SSS....", "..bbbbS..SSS....", "....SSS..SSS....", "....SSS..SSS....", "...KKKK..KKKKK..", "................"], "bow": ["................", "................", "................", "....KKKKKK......", "..KKKKKKKKKK....", ".KKKKKKHHHHKK...", ".KKKKKKKKKKKKK..", ".KKKKKKKFFFFFK..", ".KKKKFFFKKFFFF..", "..KKFFFFFFFFFFF.", "..KKFFFFFKKFFFFF", "...KFFFFFFKKKKF.", "....FFFFFFFFFF.K", "...SSFFFFFFFFWbK", "..BBBBSSWSSSbb..", ".BBBBBBSSSbbSS..", "BBBBKFBbbbSSSS..", "BBBBBBBbSSSSS...", ".BBBBBbb.SSS....", "..bbbbS..SSS....", "....SSS..SSS....", "....SSS..SSS....", "...KKKK..KKKKK..", "................"], "bonk": ["................", "....KKKKKK......", "..KKKKKKKKKK....", ".KKKKKKHHHHKK...", ".KKKKKKKKKKKKK..", ".KKKKKKKFFFFFK..", ".KKKKFFFKKKFFF..", "..KKFFFFFFFFFFF.", "..KKFFFFKFKFFFFF", "...KFFFFFFKKKKF.", "....FFFFFFFFFF..", ".....FFFFFFFFWWE", "....SSSWWSSSS..K", "...SSSSSWSSSFSbK", "..BBBBSSWSSSbb..", ".BBBBBBSSSbbSS..", "BBBBKFBbbbSSSS..", "BBBBBBBbSSSSS...", ".BBBBBbb.SSS....", "..bbbbS..SSS....", "....SSS..SSS....", "....SSS..SSSKKK.", "...KKKK..KKKK...", "................"], "duck": ["................", "................", "................", "................", "................", "................", "................", "................", "................", "......KKKKKK....", "....KKKKKKHHKK..", "...KKKKKKKKFFFK.", "...KKKFFFKKFFFF.", "....KFFFFFKKKKF.", ".....FFFFFFFFWWE", "..BBBSSWKKWSS..K", ".BBBBBSSSWSSSSbK", "BBBBKFBbbbSSSSb.", "BBBBBBBbSSSSSS..", ".BBBBBbbSSSSSS..", "..bbbb.SSS.SSS..", "......SSS..SSSK.", ".....KKKK.KKKK..", "................"]};
  var DJ_INK = { K: "dj-hair", H: "dj-shine", F: "dj-skin", S: "dj-suit", W: "dj-shirt", E: "dj-ember", B: "dj-wood", b: "dj-wood-edge" };
  var DJ_FALLBACK = { K: "#0b0810", H: "#705e88", F: "#e3a276", S: "#d8c49c", W: "#f3e6c9", E: "#ff7a2e", B: "#f2b33d", b: "#9c6a12" };
  var SMOKE_CURL = [[16, 9], [17, 8], [17, 7], [16, 6], [16, 5], [17, 4]];
  var DJ_EMBER = {};
  var NOTE8 = ["...####.", "...#..##", "...#....", "...#....", "...#....", ".###....", "####....", ".##....."];
  var DJ_RUNS = {};
  (function () {
    for (var name in DJ) {
      var out = [], rows = DJ[name];
      for (var y = 0; y < rows.length; y++) {
        var row = rows[y], x = 0;
        while (x < row.length) {
          var c = row[x];
          if (c === ".") { x++; continue; }
          var x0 = x;
          while (x < row.length && row[x] === c) x++;
          out.push([x0, y, x - x0, c]);
        }
      }
      DJ_RUNS[name] = out;
      for (var e = 0; e < out.length; e++) if (out[e][3] === "E") DJ_EMBER[name] = [out[e][0], out[e][1]];
    }
  })();
  var DJ_POSES = Object.keys(DJ);

  function DjangoSprite(p) {
    var pose = DJ_RUNS[p.pose] ? p.pose : "idle0";
    var runs = DJ_RUNS[pose];
    var s = p.scale || 4;
    var smoke = p.smoke !== false && DJ_EMBER[pose];
    var vw = smoke ? 20 : 16;
    var puffs = smoke ? SMOKE_CURL.map(function (c, i) {
      return h("rect", { key: "s" + i, x: c[0], y: c[1] + DJ_EMBER[pose][1] - 10, width: 1, height: 1, fill: "var(--dj-smoke, #a998ba)" });
    }) : null;
    return h("svg", {
      className: cx("tl-dj-sprite", p.className), viewBox: "0 0 " + vw + " 24", width: vw * s, height: 24 * s,
      shapeRendering: "crispEdges", role: "img", "aria-label": p.label || "Джанго",
      style: Object.assign(p.flip ? { transform: "scaleX(-1)" } : {}, p.style)
    }, runs.map(function (r, i) {
      return h("rect", { key: i, x: r[0], y: r[1], width: r[2], height: 1, fill: "var(--" + DJ_INK[r[3]] + ", " + DJ_FALLBACK[r[3]] + ")" });
    }), puffs);
  }

  var STAGE_TOKENS = ["well", "brick", "frame", "neon", "velvet", "velvet-ledge", "brass", "on-brass", "ink", "ink-dim", "dj-smoke"];
  var REACT_LEN = { rec: 2, closed: 1, "break": 4, undo: 1, next: 2, error: 1, fin: 0, tap: 0 };

  function DjEngine(canvas) {
    var self = this;
    this.c = canvas;
    this.g = canvas.getContext("2d");
    this.p = {};
    this.beatPos = 0;     // позиция в долях внутри квадрата
    this.abs = 0;         // доли с момента старта, для анимации
    this.prev = 0;
    this.lastBeat = -1;
    this.jumpAt = -99; this.jumpLen = 1; this.jumpH = 6;
    this.re = null;       // текущая реакция {type, at, len}
    this.notes = [];
    this.puffs = []; this.lastPuff = -99;
    this.recFrom = null;  // откуда началась запись (в долях)
    this.undoFlash = -99;
    this.col = {}; this.colAge = 99;
    var mq = window.matchMedia ? window.matchMedia("(prefers-reduced-motion: reduce)") : null;
    this.reduce = !!(mq && mq.matches);
    this.raf = requestAnimationFrame(function loop(t) { self.tick(t); self.raf = requestAnimationFrame(loop); });
  }
  DjEngine.prototype.destroy = function () { cancelAnimationFrame(this.raf); };
  DjEngine.prototype.total = function () { return (this.p.bars || 8) * (this.p.beats || 4); };
  DjEngine.prototype.props = function (p) {
    var was = this.p.mode;
    this.p = p;
    var wasRun = was === "loop" || was === "rec", isRun = p.mode === "loop" || p.mode === "rec";
    if (isRun && !wasRun) { this.beatPos = 0; this.lastBeat = -1; this.recWrapped = false; }
    if (p.mode === "rec" && was !== "rec") { this.recFrom = this.beatPos; this.recWrapped = false; }
    if (p.mode !== "rec") this.recFrom = null;
    if (p.pos != null && !this.started) this.beatPos = p.pos * (p.beats || 4);
    this.started = true;
  };
  DjEngine.prototype.fire = function (type) {
    var len = REACT_LEN[type] != null ? REACT_LEN[type] : 1;
    if (type === "break") len = this.p.beats || 4;
    this.re = { type: type, at: this.abs, len: len };
    if (type === "rec") { this.jumpAt = this.abs; this.jumpLen = 2; this.jumpH = this.p.bigJump || 12; }
    if (type === "rec" || type === "closed" || type === "undo") { this.recFrom = this.beatPos; this.recWrapped = false; }
    if (type === "closed" || type === "fin") this.burst("brass", 3);
    if (type === "undo") this.undoFlash = this.abs;
    if (type === "next") this.recFrom = null;
  };
  DjEngine.prototype.burst = function (col, n) {
    for (var i = 0; i < n; i++) this.notes.push({ dx: 22 + i * 5, born: this.abs + i * 0.25, col: col });
  };
  DjEngine.prototype.colors = function () {
    if (this.colAge++ < 30 && this.col.ink) return this.col;
    this.colAge = 0;
    var cs = getComputedStyle(this.c), col = {};
    STAGE_TOKENS.forEach(function (k) { col[k] = cs.getPropertyValue("--" + k).trim() || "#888"; });
    for (var L in DJ_INK) col[L] = cs.getPropertyValue("--" + DJ_INK[L]).trim() || DJ_FALLBACK[L];
    return (this.col = col);
  };
  DjEngine.prototype.tick = function (now) {
    var p = this.p, c = this.c;
    if (!this.prev) this.prev = now;
    var dtBeats = Math.min(now - this.prev, 100) / (60000 / (p.bpm || 180));
    this.prev = now;
    var re = this.re;
    if (re && re.len && this.abs - re.at >= re.len) { this.re = re = null; }
    var frozen = re && re.type === "break";
    var running = p.mode === "loop" || p.mode === "rec";
    this.abs += dtBeats;
    if (running && !frozen) {
      this.beatPos += dtBeats;
      var total = this.total();
      if (this.beatPos >= total) { this.beatPos -= total; if (p.mode === "rec") this.recWrapped = true; }
    }
    var beat = Math.floor(this.beatPos);
    if (running && beat !== this.lastBeat) {
      this.lastBeat = beat;
      var beats = p.beats || 4;
      if (beat % beats === 0 && !(re && (re.type === "rec" || re.type === "break"))) {
        this.jumpAt = this.abs; this.jumpLen = 1; this.jumpH = p.jump || 6;
        this.notes.push({ dx: 22, born: this.abs, col: p.mode === "rec" ? "velvet" : "neon" });
      }
      if (p.onBeat) p.onBeat({ beat: beat, bar: Math.floor(beat / beats) + 1, beatInBar: beat % beats + 1, downbeat: beat % beats === 0, top: beat === 0 });
    }
    if (!running) this.lastBeat = -1;
    // размер холста по сетке арт-пикселей
    var s = p.scale || 4, dpr = window.devicePixelRatio || 1;
    var W = Math.max(32, Math.floor(c.clientWidth / s)), H = Math.max(32, Math.floor(c.clientHeight / s));
    if (c.width !== W * s * dpr || c.height !== H * s * dpr) { c.width = W * s * dpr; c.height = H * s * dpr; }
    var g = this.g;
    g.setTransform(s * dpr, 0, 0, s * dpr, 0, 0);
    g.imageSmoothingEnabled = false;
    g.clearRect(0, 0, W, H);
    this.draw(g, W, H, running, frozen);
  };
  DjEngine.prototype.draw = function (g, W, H, running, frozen) {
    var p = this.p, col = this.colors(), re = this.re, abs = this.abs, reduce = this.reduce;
    var total = this.total(), bars = p.bars || 8, tileH = p.tileH || 6, ground = H - tileH;
    var L = 2, R = W - 2, span = R - L;
    var frac = this.beatPos / total;
    var head = L + Math.round(frac * span);
    function fill(k, x, y, w, hh) { g.fillStyle = col[k]; g.fillRect(x, y, w, hh); }
    // такты квадрата — кирпичи под ногами
    for (var i = 0; i < bars; i++) {
      var x0 = L + Math.round(i * span / bars), x1 = L + Math.round((i + 1) * span / bars) - 1;
      fill("brick", x0, ground, x1 - x0, tileH);
      fill(p.mode === "loop" || p.mode === "fin" ? "neon" : "frame", x0, ground, x1 - x0, 1);
      // кладка: шов посередине и вертикальные швы вразбежку
      var mid = ground + Math.floor(tileH / 2);
      g.clearRect(x0, mid, x1 - x0, 1);
      for (var jx = x0 + 3; jx < x1; jx += 6) g.clearRect(jx, ground + 1, 1, mid - ground - 1);
      for (var jx2 = x0 + 6; jx2 < x1; jx2 += 6) g.clearRect(jx2, mid + 1, 1, H - mid - 1);
      if (p.mode === "rec" && this.recFrom != null) {
        var from = L + Math.round(this.recFrom / total * span);
        var segs = this.recWrapped ? [[from, R], [L, head]] : [[from, head]];
        for (var sg = 0; sg < segs.length; sg++) {
          var a = Math.max(x0, segs[sg][0]), b = Math.min(x1, segs[sg][1]);
          if (b > a) { fill("velvet", a, ground, b - a, tileH); fill("velvet-ledge", a, ground + tileH - 1, b - a, 1); }
        }
      }
      if (abs - this.undoFlash < 1 && !reduce) {
        g.fillStyle = col.velvet;
        for (var yy = ground + 1; yy < H; yy++) for (var xx = x0 + ((yy + Math.floor(abs * 8)) % 2); xx < x1; xx += 2) g.fillRect(xx, yy, 1, 1);
      }
    }
    // поза
    var t = re ? abs - re.at : 0, pose, flip = false, dx = 0, shake = 0;
    var air = 0;
    var jf = (abs - this.jumpAt) / this.jumpLen;
    if (running && !frozen && jf >= 0 && jf < 1 && !reduce) air = Math.round(this.jumpH * 4 * jf * (1 - jf));
    if (p.mode === "fin" || (re && re.type === "fin")) pose = "bow";
    else if (re && re.type === "break") pose = Math.floor(t * 4) % 2 ? "strum1" : "strum0";
    else if (re && re.type === "closed") pose = Math.floor(t * 6) % 2 ? "strum1" : "strum0";
    else if (re && re.type === "error") { pose = "bonk"; shake = reduce ? 0 : (Math.floor(t * 12) % 2 ? 1 : -1); }
    else if (re && re.type === "undo") { flip = true; pose = reduce ? "idle0" : ["run0", "run1", "run2"][Math.floor(t * 6) % 3]; }
    else if (air > 0) pose = "jump";
    else if (running) pose = reduce ? "idle0" : ["run0", "run1", "run2"][Math.floor(abs * 3) % 3];
    else if (p.armed) pose = "look";
    else pose = Math.floor(abs) % 2 ? "idle1" : "idle0";
    if (re && re.type === "next") dx = Math.round(t / re.len * (W + 16));
    var x = running || p.mode === "fin" ? head - 8 + dx + shake : (p.idleX != null ? p.idleX : L + 4) + dx + shake;
    var y = ground - 23 - air;
    // луч прожектора в брейке — дизеринг 25 %
    if (re && re.type === "break") {
      g.fillStyle = col.ink;
      for (var ry = 0; ry < ground; ry += 2) {
        var half = 3 + Math.floor(ry * 0.4);
        for (var rx = x + 8 - half + (ry % 4 ? 1 : 0); rx < x + 8 + half; rx += 2) g.fillRect(rx, ry, 1, 1);
      }
    }
    // спрайт
    var runs = DJ_RUNS[pose];
    for (var k = 0; k < runs.length; k++) {
      var r = runs[k];
      g.fillStyle = col[r[3]];
      g.fillRect(flip ? x + 16 - r[0] - r[2] : x + r[0], y + r[1], r[2], 1);
    }
    // дым сигареты: клубы остаются в мире и тянутся шлейфом, пока он бежит
    var em = DJ_EMBER[pose];
    if (em && !reduce && abs - this.lastPuff >= 0.5) {
      this.lastPuff = abs;
      this.puffs.push({ x: flip ? x + 15 - em[0] - 1 : x + em[0] + 1, y: y + em[1] - 1, born: abs, dir: flip ? -1 : 1 });
    }
    var alive = [];
    g.fillStyle = col["dj-smoke"];
    for (var pf = 0; pf < this.puffs.length; pf++) {
      var pu = this.puffs[pf], pa = abs - pu.born;
      if (pa > 1.5) continue;
      alive.push(pu);
      var px0 = pu.x + pu.dir * Math.floor(pa * 2), py0 = pu.y - Math.floor(pa * 8);
      if (pa < 0.5) g.fillRect(px0, py0, 1, 1);
      else if (pa < 1) { g.fillRect(px0, py0, 1, 1); g.fillRect(px0 + 1, py0 - 1, 1, 1); }
      else { g.fillRect(px0 - 1, py0, 1, 1); g.fillRect(px0 + 1, py0, 1, 1); g.fillRect(px0, py0 - 2, 1, 1); }
    }
    this.puffs = alive;
    if (em && reduce) { for (var sc = 0; sc < SMOKE_CURL.length; sc++) g.fillRect(flip ? x + 15 - SMOKE_CURL[sc][0] : x + SMOKE_CURL[sc][0], y + SMOKE_CURL[sc][1] + em[1] - 10, 1, 1); }
    // ноты вылетают из гитары
    var keep = [];
    for (var n = 0; n < this.notes.length; n++) {
      var nt = this.notes[n], age = abs - nt.born;
      if (age < 0) { keep.push(nt); continue; }
      if (age > 1 || reduce) continue;
      keep.push(nt);
      var ny = y + 10 - Math.floor(age * 12), nx = x + nt.dx;
      g.fillStyle = col[nt.col];
      for (var q = 0; q < 8; q++) for (var w = 0; w < 8; w++) if (NOTE8[q][w] === "#") g.fillRect(nx + w, ny + q, 1, 1);
    }
    this.notes = keep;
    // «!» — нажатие принято, ждём долю
    if (p.armed && (reduce || Math.floor(abs * 2) % 2 === 0)) {
      var bx = x + 16, by = Math.max(0, y);
      fill("brass", bx, by, 5, 9);
      fill("on-brass", bx + 2, by + 2, 1, 4);
      fill("on-brass", bx + 2, by + 7 - 0, 1, 1);
    }
    // звёздочки после ошибки
    if (re && re.type === "error" && !reduce) {
      var ang = t * Math.PI * 4;
      for (var st = 0; st < 2; st++) {
        var sx = Math.round(x + 8 + Math.cos(ang + st * Math.PI) * 7), sy = Math.round(y + 1 + Math.sin(ang + st * Math.PI) * 2);
        fill("brass", sx, sy - 1, 1, 3); fill("brass", sx - 1, sy, 3, 1);
      }
    }
  };

  function DjangoStage(p) {
    var ref = React.useRef(null), eng = React.useRef(null);
    React.useEffect(function () {
      eng.current = new DjEngine(ref.current);
      eng.current.props(p);
      return function () { eng.current.destroy(); };
    }, []);
    React.useEffect(function () { if (eng.current) eng.current.props(p); });
    var evId = p.event ? p.event.id : null;
    React.useEffect(function () { if (eng.current && p.event) eng.current.fire(p.event.type); }, [evId]);
    return h("canvas", {
      ref: ref, className: cx("tl-dj", p.className), style: Object.assign({ height: p.height || 160 }, p.style),
      role: "img", "aria-label": p.label || "Джанго бежит по квадрату"
    });
  }

  var api = {
    Logo: Logo, Icon: Icon, Button: Button, StateBadge: StateBadge, Panel: Panel, SpaceKey: SpaceKey,
    BeatCounter: BeatCounter, KvadratStrip: KvadratStrip, CueRail: CueRail, LayerTrack: LayerTrack,
    SetlistRow: SetlistRow, LevelMeter: LevelMeter, CueKit: CueKit, DjangoSprite: DjangoSprite, DjangoStage: DjangoStage,
    playCue: playCue, cues: CUES, djangoPoses: DJ_POSES
  };
  window.Tremoloop = window.Tremoloop || {};
  Object.assign(window.Tremoloop, api);
})();
