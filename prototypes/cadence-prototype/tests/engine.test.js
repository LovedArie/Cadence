// Cadence prototype — engine tests.  Run:  node --test prototypes/cadence-prototype/tests/engine.test.js
// These are the rules from docs/arc42.md §8.8–§8.13, checked at their boundaries.
// They also write/check tests/fixtures/maya.json: the golden fixture the C++ core
// must match in E1 (docs/06_IterationPlan.md).
'use strict';
const test = require('node:test');
const assert = require('node:assert/strict');
const fs = require('node:fs');
const path = require('node:path');
const C = require('../engine.js');

const T0 = C.dn(2026, 11, 3);            // fixed "today": 2026-12-03, so results never depend on the clock
const blank = () => ({ setup: { done: true, mode: 'track', periodLen: 5, cycleLen: null }, days: {}, excl: {}, gapAns: {}, hidden: {}, settings: { fert: true, predict: true }, shares: [] });
const period = (st, start, len, flow = 'med') => { for (let i = 0; i < len; i++) st.days[C.key(start + i)] = Object.assign(st.days[C.key(start + i)] || {}, { flow }); };

test('spotting never starts a period', () => {
  const st = blank(); st.days[C.key(T0 - 3)] = { flow: 'spot' };
  assert.equal(C.derive(st, T0).cycles.length, 0);
});

test('a new period needs 7 dry days before it', () => {
  const st = blank(); period(st, T0 - 40, 5); period(st, T0 - 30, 1);   // 5 days after the period ended
  const d = C.derive(st, T0);
  assert.equal(d.starts.length, 1);
});

test('under 18 days: Cadence asks instead of guessing', () => {
  const st = blank(); period(st, T0 - 40, 4); period(st, T0 - 25, 2);   // 15 days after the start, 11 dry days
  let d = C.derive(st, T0);
  assert.equal(d.starts.length, 1); assert.deepEqual(d.pending, [T0 - 25]);
  st.days[C.key(T0 - 25)].sp = true; d = C.derive(st, T0);
  assert.equal(d.starts.length, 2);
  st.days[C.key(T0 - 25)].sp = false; d = C.derive(st, T0);
  assert.equal(d.starts.length, 1); assert.ok(d.between.includes(T0 - 25));
});

test('a 58-day cycle in the sample is a suspected gap until she answers', () => {
  const st = C.sample(T0);
  let A = C.analyze(st, T0);
  const gap = A.cycles.find(c => c.len === 58);
  assert.ok(gap && gap.suspect && !gap.usable);
  st.gapAns[C.key(gap.start)] = 'real'; A = C.analyze(st, T0);
  assert.ok(A.cycles.find(c => c.len === 58).usable);
});

function tempsCycle(third) {
  const st = blank(); period(st, T0 - 20, 4);
  const lows = [36.30, 36.32, 36.28, 36.31, 36.30, 36.33];          // cover line = 36.33
  lows.forEach((t, i) => { st.days[C.key(T0 - 14 + i)] = { temp: t }; });
  st.days[C.key(T0 - 8)] = { temp: 36.45 }; st.days[C.key(T0 - 7)] = { temp: 36.46 }; st.days[C.key(T0 - 6)] = { temp: third };
  return st;
}
test('three-over-six: third high reading must be ≥ 0.2 °C above the coverline', () => {
  let A = C.analyze(tempsCycle(36.53), T0);
  assert.equal(A.cur.ov && A.cur.ov.marker, 'temp');
  assert.equal(A.cur.ov.day, (T0 - 8) - (T0 - 20));                // ovulation = day before the first high reading
  A = C.analyze(tempsCycle(36.52), T0);                              // 0.19 above: not confirmed (no 4th reading)
  assert.ok(!A.cur.ov || A.cur.ov.marker !== 'temp');
});

test('a disturbed reading is ignored', () => {
  const st = tempsCycle(36.53); st.days[C.key(T0 - 7)].tempOff = true;
  const A = C.analyze(st, T0);
  assert.ok(!A.cur.ov || A.cur.ov.marker !== 'temp');
});

test('LH positive → ovulation the next day', () => {
  const st = blank(); period(st, T0 - 15, 4); st.days[C.key(T0 - 3)] = { lh: 'pos' };
  const A = C.analyze(st, T0);
  assert.equal(A.cur.ov.marker, 'lh'); assert.equal(A.cur.ov.day, (T0 - 3) - (T0 - 15) + 2);
});

test('no history: prior 29 ± 4 → a wide but honest range', () => {
  const st = blank(); period(st, T0 - 5, 5);
  const A = C.analyze(st, T0);
  assert.equal(A.next.ml, T0 - 5 + 29);
  assert.ok(A.next.lo < A.next.ml && A.next.ml < A.next.hi);
  assert.equal(A.learning, 'learning');
});

test('a confirmed ovulation narrows the range', () => {
  const st = C.sample(T0); const before = C.analyze(st, T0);
  const S0 = before.cur.start;
  for (let cd = 3; cd <= 20; cd++) st.days[C.key(S0 + cd - 1)] = Object.assign(st.days[C.key(S0 + cd - 1)] || {}, { temp: cd >= 17 ? 36.75 : 36.30 });
  const after = C.analyze(st, S0 + 19);
  assert.equal(after.method, 'temp');
  assert.ok(after.next.hi - after.next.lo < before.next.hi - before.next.lo);
});

test('FIGO cycle length: 38 is fine, two cycles of 39 raise a flag', () => {
  const mk = len => { const st = blank(); let s = T0 - 5 - 5 * len; for (let i = 0; i < 6; i++) { period(st, s, 5); s += len; } return C.analyze(st, T0); };
  assert.ok(!mk(38).flags.some(f => f.id === 'freq'));
  assert.ok(mk(39).flags.some(f => f.id === 'freq'));
});

test('FIGO period length: 8 days fine, 9 days flagged', () => {
  const mk = pl => { const st = blank(); period(st, T0 - 60, 5); period(st, T0 - 30, pl); period(st, T0 - 1, 1); return C.analyze(st, T0); };
  assert.ok(!mk(8).flags.some(f => f.id === 'long'));
  assert.ok(mk(9).flags.some(f => f.id === 'long'));
});

test('birth-control mode: no fertility, markers ignored, length flags off', () => {
  const st = C.sample(T0); st.setup.mode = 'hbc';
  const A = C.analyze(st, T0);
  assert.equal(A.fert, null); assert.equal(A.method, 'history');
  assert.ok(!A.flags.some(f => f.id === 'freq' || f.id === 'reg' || f.id === 'absent'));
});

test('ShareFilter: private days, notes, sex and tags never reach a Viewer (Q10)', () => {
  let seed = 7; const r = () => { seed = (seed * 1103515245 + 12345) % 2147483648; return seed / 2147483648; };
  const signs = C.PAIN.concat(C.BODY, C.FEEL);
  for (let run = 0; run < 400; run++) {
    const st = blank(); let s = T0 - 200;
    while (s < T0) { period(st, s, 3 + Math.floor(r() * 4), ['light', 'med', 'heavy'][Math.floor(r() * 3)]); s += 24 + Math.floor(r() * 12); }
    for (let n = T0 - 200; n <= T0; n++) {
      if (r() < 0.3) { const k = C.key(n); const d = st.days[k] = st.days[k] || {};
        if (r() < 0.5) d.pain = [signs[Math.floor(r() * signs.length)]].filter(x => C.PAIN.includes(x));
        if (r() < 0.5) d.feel = [C.FEEL[Math.floor(r() * C.FEEL.length)]];
        if (r() < 0.3) d.temp = 36.2 + r() * 0.6; if (r() < 0.2) d.note = 'NOTE-' + n; if (r() < 0.2) d.sex = true;
        if (r() < 0.2) d.tags = ['TAG-' + n]; if (r() < 0.25) d.private = true; }
    }
    const A = C.analyze(st, T0);
    const scopes = {}; C.SCOPES.forEach(k => { if (r() < 0.6) scopes[k] = true; });
    const v = C.shareView(st, A, { scopes }, T0), json = JSON.stringify(v);
    assert.ok(!/NOTE-|TAG-|"sex"|"note"|"tags"/.test(json), 'leaked a never-shared field');
    const priv = new Set(Object.keys(st.days).filter(k => st.days[k].private));
    const dated = [].concat(v.periodDays || [], (v.body || []).map(x => x.day), (v.feel || []).map(x => x.day), (v.signals || []).map(x => x.day));
    dated.forEach(k => assert.ok(!priv.has(k), 'private day ' + k + ' leaked'));
    if (!scopes.period) assert.equal(v.cycleDay, undefined, 'phase alone must not reveal the cycle day');
  }
});

test('§8.8.8 percentages: peak near ovulation, never shown as 0%, capped at 33%', () => {
  const ov = T0 + 14;
  const at = d => C.chanceAt(T0 + d, ov, 2.4);
  assert.ok(at(12).preg > at(5).preg && at(12).preg > at(20).preg);   // highest just before ovulation
  for (let d = -10; d <= 30; d++) { const c = at(d); assert.ok(c.preg <= 0.33 + 1e-9 && c.win <= 1 + 1e-9); }
  assert.equal(C.pctText(0), 'under 1%'); assert.equal(C.pctText(0.004), 'under 1%'); assert.equal(C.pctText(0.126), '13%');
  const known = C.chanceAt(ov - 1, ov, 0);                                // ovulation known: the day before = 31%
  assert.ok(Math.abs(known.preg - 0.31) < 1e-9 && Math.abs(known.win - 1) < 1e-9);
  assert.equal(C.chanceAt(ov + 1, ov, 0).preg, 0);                        // model says 0 after ovulation; UI prints "under 1%"
});

test('UC-22 day-by-day series: covers the cycle, matches today, peaks in the fertile window', () => {
  const st = C.sample(T0), A = C.analyze(st, T0), ser = C.chanceSeries(st, A, 'this');
  assert.equal(ser[0].n, A.cur.start); assert.equal(ser[ser.length - 1].n, A.next.ml - 1);
  const today = ser.find(x => x.n === T0);
  assert.ok(Math.abs(today.preg - A.fert.preg) < 1e-12 && Math.abs(today.win - A.fert.win) < 1e-12);
  const peak = ser.reduce((m, x) => x.preg > m.preg ? x : m);
  assert.ok(peak.n >= A.fertFrom && peak.n <= A.fertTo);
  assert.ok(C.chanceSeries(st, A, 'next').length > 20);
  st.setup.mode = 'hbc'; assert.deepEqual(C.chanceSeries(st, C.analyze(st, T0), 'this'), []);
});

test('the chance word follows the number', () => {
  const st = C.sample(T0), A = C.analyze(st, T0), p = A.fert.preg;
  assert.equal(A.fert.level, p < 0.05 ? 'lower' : p < 0.15 ? 'medium' : 'higher');
});

test('snapshots are padded to 16 KB steps', () => {
  assert.equal(C.paddedSize({ a: 1 }), 16384);
});

test('no forbidden wording in the UI (Q4)', () => {
  const ui = fs.readFileSync(path.join(__dirname, '..', 'index.html'), 'utf8')
    .replace(/\/\*[\s\S]*?\*\//g, '').replace(/safe-area-inset/g, '').replace(/^\s*\/\/.*$/gm, '');
  for (const bad of [/\bsafe\b/i, /can[’']?t get pregnant/i, /cannot get pregnant/i, /infertile/i, /\babnormal\b/i]) assert.ok(!bad.test(ui), 'found ' + bad);
});

test('glossary: Cadence terms exist, and every tappable term in the UI has a definition', () => {
  const vm = require('node:vm'), win = {};
  vm.runInNewContext(fs.readFileSync(path.join(__dirname, '..', 'atlas-data.js'), 'utf8'), { window: win });
  const all = win.ATLAS.cadence_glossary.concat(win.ATLAS.glossary).map(g => g.term.toLowerCase());
  for (const t of ['Fertile day', 'Fertile-day chance', 'Pregnancy chance', 'Ovulation', 'Possible fertile days']) assert.ok(all.includes(t.toLowerCase()), t + ' missing');
  const ui = fs.readFileSync(path.join(__dirname, '..', 'index.html'), 'utf8');
  const keys = [...ui.matchAll(/term\('([^']+)'(?:,\s*'([^']+)')?\)/g)].map(m => (m[2] || m[1]).toLowerCase());
  assert.ok(keys.length >= 8);
  for (const k of keys) assert.ok(all.includes(k), 'no definition for "' + k + '"');
  const app = JSON.parse(fs.readFileSync(path.join(__dirname, '..', '..', '..', 'data', 'cadence-glossary.json'), 'utf8'));
  assert.equal(JSON.stringify(app), JSON.stringify(win.ATLAS.cadence_glossary), 'atlas-data.js is stale: regenerate it');
});

test('every loggable sign has a label, and feelings offer good and hard poles', () => {
  for (const s of C.PAIN.concat(C.BODY, C.FEEL)) assert.ok(C.SIGN_LABEL[s], s + ' has no label');
  for (const s of ['calm', 'happy', 'energetic', 'focused']) assert.ok(C.FEEL.includes(s), s);
  for (const s of ['low', 'anxious', 'irritable', 'sensitive', 'overwhelmed']) assert.ok(C.FEEL.includes(s), s);
});

test('Learn tabs: every atlas file is loaded, every part has a picture, atlas text passes the wording rules', () => {
  const vm = require('node:vm'), win = {};
  vm.runInNewContext(fs.readFileSync(path.join(__dirname, '..', 'atlas-data.js'), 'utf8'), { window: win });
  const AT = win.ATLAS, dataDir = path.join(__dirname, '..', '..', '..', 'data', 'atlas', 'data');
  for (const f of fs.readdirSync(dataDir).filter(f => f.endsWith('.json'))) {
    const k = f.slice(0, -5);
    assert.ok(AT[k], k + '.json missing from atlas-data.js');
    assert.equal(JSON.stringify(AT[k]), JSON.stringify(JSON.parse(fs.readFileSync(path.join(dataDir, f), 'utf8'))), k + ' is stale: regenerate atlas-data.js');
  }
  assert.ok(AT.sources_md.startsWith('# Sources'), 'SOURCES.md missing');
  const ui = fs.readFileSync(path.join(__dirname, '..', 'index.html'), 'utf8');
  const afig = ui.slice(ui.indexOf('const AFIG = {'), ui.indexOf('};', ui.indexOf('const AFIG = {')));
  for (const x of AT.anatomy.concat(AT.hormones)) assert.ok(new RegExp('\\b' + x.id + ': \\[').test(afig), x.id + ' has no picture in AFIG');
  for (const t of ['anatomy', 'hormones', 'cycle', 'fertility', 'pill', 'desire', 'stages', 'variation', 'glossary', 'sources']) assert.ok(ui.includes("['" + t + "', "), 'tab ' + t + ' missing');
  const text = JSON.stringify([AT.anatomy, AT.ancestry, AT.contraception, AT.sex_drive, AT.life_stages, AT.fertility, AT.phases]);
  for (const bad of [/\bsafe\b/i, /can[’']?t get pregnant/i, /cannot get pregnant/i, /infertile/i, /\babnormal\b/i]) assert.ok(!bad.test(text), 'atlas text has ' + bad);
});

test('golden fixture tests/fixtures/maya.json', () => {
  const st = C.sample(T0), A = C.analyze(st, T0);
  const out = {
    note: 'Golden fixture: sample(2026-12-03) through the prototype engine. The C++ core must produce the same values (docs/06_IterationPlan.md, arc42 §8.5).',
    today: C.key(T0), state: st,
    expected: {
      cycles: A.cycles.map(c => ({ start: C.key(c.start), len: c.len, periodLen: c.period.len, usable: c.usable, suspect: !!c.suspect, ovulation: c.ov ? { day: c.ov.day, marker: c.ov.marker } : null })),
      mean: +A.stats.mu.toFixed(3), sd: +A.stats.sd.toFixed(3), luteal: +A.L.toFixed(3), periodLen: A.pLen,
      next: { lo: C.key(A.next.lo), ml: C.key(A.next.ml), hi: C.key(A.next.hi) },
      fertile: { from: C.key(A.fertFrom), to: C.key(A.fertTo) }, phase: A.phase, atlasDay: A.atlasDay,
      track: A.track.map(r => ({ len: r.len, lo: r.lo, hi: r.hi, hit: r.hit })),
      patterns: A.patterns.list.map(p => ({ sign: p.sign, a: p.a, b: p.b, cycles: p.cycles })),
      flags: A.flags.map(f => f.id),
      chanceToday: { win: +A.fert.win.toFixed(3), preg: +A.fert.preg.toFixed(3), level: A.fert.level },
    },
  };
  const file = path.join(__dirname, '..', '..', '..', 'tests', 'fixtures', 'maya.json');
  if (!fs.existsSync(file) || process.env.UPDATE_FIXTURE) { fs.mkdirSync(path.dirname(file), { recursive: true }); fs.writeFileSync(file, JSON.stringify(out, null, 1) + '\n'); }
  const saved = JSON.parse(fs.readFileSync(file, 'utf8'));
  assert.deepEqual(out.expected, saved.expected);
});
