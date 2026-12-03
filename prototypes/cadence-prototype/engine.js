/* Cadence prototype — engine.js
 * ------------------------------------------------------------------
 * The JavaScript twin of the planned C++ core/ (arc42 §5.2, §8.8–§8.13).
 * Pure functions only: no DOM, no storage, no clock (today is passed in).
 * That is the same rule core/ follows, and it is why this file can run in
 * Node for the tests in tests/engine.test.js.
 *
 * Dates are "day numbers": whole days since 1970-01-01 (UTC). Using whole
 * days avoids time zones and daylight-saving bugs entirely.
 */
(function (root) {
  'use strict';

  /* ---- Rules.h twin: every threshold, with its source ---- */
  const R = {
    START_DRY: 7,          // no bleeding in 7 days before → new period (glossary)
    MIN_START: 18,         // < 18 days after last start → ask her (glossary)
    GAP_LEN: 45,           // suspected missed log: > 45 days … (Li et al. 2022 motivates)
    GAP_FACTOR: 1.6,       // … and > 1.6 × her median
    LEARN_MAX: 12,         // last 12 cycles for prediction (Clue does the same)
    PERIOD_WINDOW: 6,      // last 6 periods for period length (Clue)
    DECAY: 0.85,           // weight per cycle back
    PRIOR_W: 1,            // the prior counts as one cycle
    PRIOR_MEAN: 29,        // Bull 2019: mean 29.3
    PRIOR_SD_KNOWN: 2.5,
    PRIOR_SD_UNKNOWN: 4,
    MIN_SD: 1,
    Z80: 1.28,             // ~80% of starts inside the range
    LUTEAL_PRIOR: 12.4,    // Bull 2019
    LUTEAL_SD_PRIOR: 1.5,
    AHEAD: 3,
    TEMP_MIN: 35, TEMP_MAX: 38.5,
    SHIFT: 0.2,            // three-over-six: 3rd high ≥ coverline + 0.2 °C
    SPAN6: 10,             // the six low readings must fit in 10 days
    PAT_LO: -10, PAT_HI: 7, PAT_MIN_CYCLES: 3, PAT_SHARE: 0.6, HEADS_DAYS: 3,
    FIGO_SHORT: 24, FIGO_LONG: 38, FIGO_REG: 9, FIGO_PERIOD: 8, // FIGO 2018
    ABSENT_FACTOR: 3, ABSENT_IRREG: 183,                        // StatPearls
    // Chance of pregnancy from one act of unprotected sex, by day relative to ovulation.
    // Wilcox, Weinberg & Baird, NEJM 1995 (atlas fertility.json): -5 and 0 published, the rest interpolated.
    CONCEPTION: { '-5': 0.10, '-4': 0.16, '-3': 0.14, '-2': 0.27, '-1': 0.31, '0': 0.33 },
    LH_SD: 1,              // ovulation 24–36 h after a positive LH test → about ±1 day
    SNAPSHOT_STEP: 16384,  // pad snapshots to 16 KB steps (ADR-005)
    CHECKIN_DAYS: 30,
  };

  const DAY = 86400000;
  const BLEED = { light: 1, med: 1, heavy: 1 };
  const SIGN_LABEL = {
    cramps: 'Cramps', headache: 'Headache', back: 'Back pain', tender: 'Tender breasts',
    bloating: 'Bloating', tired: 'Tired', acne: 'Acne', cravings: 'Cravings', sleep: 'Poor sleep', nausea: 'Nausea',
    calm: 'Calm', happy: 'Happy', energetic: 'Energetic', focused: 'Focused',
    low: 'Low mood', anxious: 'Anxious', irritable: 'Irritable', sensitive: 'Sensitive', overwhelmed: 'Overwhelmed',
  };
  const PAIN = ['cramps', 'headache', 'back', 'tender'];
  const BODY = ['bloating', 'tired', 'acne', 'cravings', 'sleep', 'nausea'];
  // Feelings: good poles from Pierson 2021's mood pairs, hard ones from the DRSP diary
  // (items 1, 2, 4, 3, 10). Sources per item: docs/research/similar-apps.md §4.1.
  const FEEL = ['calm', 'happy', 'energetic', 'focused', 'low', 'anxious', 'irritable', 'sensitive', 'overwhelmed'];

  /* ---- dates ---- */
  function dn(y, m, d) { return Math.round(Date.UTC(y, m, d) / DAY); }
  function localToday(offset) { const t = new Date(); return dn(t.getFullYear(), t.getMonth(), t.getDate()) + (offset || 0); }
  function key(n) {
    const d = new Date(n * DAY);
    return d.getUTCFullYear() + '-' + String(d.getUTCMonth() + 1).padStart(2, '0') + '-' + String(d.getUTCDate()).padStart(2, '0');
  }
  function fromKey(k) { const p = k.split('-').map(Number); return dn(p[0], p[1] - 1, p[2]); }
  function parts(n) { const d = new Date(n * DAY); return { y: d.getUTCFullYear(), m: d.getUTCMonth(), d: d.getUTCDate(), wd: d.getUTCDay() }; }
  const MON = ['Jan', 'Feb', 'Mar', 'Apr', 'May', 'Jun', 'Jul', 'Aug', 'Sep', 'Oct', 'Nov', 'Dec'];
  const WD = ['Sun', 'Mon', 'Tue', 'Wed', 'Thu', 'Fri', 'Sat'];
  function fmt(n) { const p = parts(n); return MON[p.m] + ' ' + p.d; }
  function fmtWd(n) { const p = parts(n); return WD[p.wd] + ', ' + MON[p.m] + ' ' + p.d; }
  function fmtRange(a, b) { return a === b ? fmt(a) : fmt(a) + ' – ' + fmt(b); }

  // Standard normal CDF (Abramowitz & Stegun 7.1.26 erf approximation, error < 1.5e-7)
  function phi(z) {
    const x = Math.abs(z) / Math.SQRT2, t = 1 / (1 + 0.3275911 * x);
    const y = 1 - (((((1.061405429 * t - 1.453152027) * t) + 1.421413741) * t - 0.284496736) * t + 0.254829592) * t * Math.exp(-x * x);
    return z >= 0 ? (1 + y) / 2 : (1 - y) / 2;
  }
  // §8.8.8 Chance on date n, given ovulation expected on date oC with spread sd (days).
  // win  = chance n is inside the fertile window (ovulation on n … n+5)
  // preg = chance one act of unprotected sex on n leads to pregnancy
  // sd = 0 means ovulation is known (confirmed by temperature).
  function chanceAt(n, oC, sd) {
    let win = 0, preg = 0;
    for (let k = 0; k <= 5; k++) {           // ovulation k days after n
      const j = n + k;
      const p = sd > 0 ? phi((j + 0.5 - oC) / sd) - phi((j - 0.5 - oC) / sd) : (j === oC ? 1 : 0);
      win += p; preg += p * R.CONCEPTION[String(-k)];
    }
    return { win, preg };
  }
  // Never print 0%: no day has zero chance (atlas fertility.json, Wilcox 2000).
  function pctText(x) { const v = x * 100; return v < 1 ? 'under 1%' : Math.round(v) + '%'; }
  function median(xs) { if (!xs.length) return 0; const s = xs.slice().sort((a, b) => a - b); const h = s.length >> 1; return s.length % 2 ? s[h] : (s[h - 1] + s[h]) / 2; }
  function rnd(x) { return Math.round(x); }

  /* ---- §8.8.1 periods and cycles ---- */
  function derive(st, today) {
    const days = st.days || {};
    const bleed = Object.keys(days).map(k => [fromKey(k), days[k]])
      .filter(([n, r]) => n <= today && BLEED[r.flow]).sort((a, b) => a[0] - b[0]);
    const kind = new Map();
    const starts = [], pending = [], between = [];
    let prev = null;
    for (const [n, r] of bleed) {
      const near = prev && n - prev[0] <= R.START_DRY;
      if (!near) {
        const last = starts.length ? starts[starts.length - 1] : null;
        if (r.sp === false) { kind.set(n, 'b'); between.push(n); }
        else if (r.sp === true || last === null || n - last >= R.MIN_START) { starts.push(n); kind.set(n, 'p'); }
        else { kind.set(n, 'b'); pending.push(n); }
      } else {
        const pk = kind.get(prev[0]);
        const k = (pk === 'p' && n - prev[0] <= 2) ? 'p' : 'b';
        kind.set(n, k);
        if (k === 'b' && pk === 'b' && r.sp === false) between.push(n);
      }
      prev = [n, r];
    }
    // set-up answer acts as a virtual start until she logs a later one
    const su = st.setup || {};
    let virtual = null;
    if (su.lastStart) {
      const v = fromKey(su.lastStart);
      const last = starts.length ? starts[starts.length - 1] : null;
      if (v <= today && (last === null || v - last >= R.MIN_START)) { virtual = v; starts.push(v); }
    }
    const ends = new Map(starts.map(s => [s, s]));
    for (const [n] of bleed) {
      if (kind.get(n) !== 'p') continue;
      let s = null; for (const x of starts) if (x <= n) s = x;
      if (s !== null && n > ends.get(s)) ends.set(s, n);
    }
    const cycles = starts.map((s, i) => {
      const next = i + 1 < starts.length ? starts[i + 1] : null;
      const isV = s === virtual;
      const end = isV ? s + (su.periodLen || 5) - 1 : ends.get(s);
      return { i, start: s, next, len: next === null ? null : next - s, period: { start: s, end, len: end - s + 1, virtual: isV } };
    });
    // §8.8.2 gaps and exclusions
    for (const c of cycles) {
      c.usable = false;
      if (c.len === null) continue;
      const others = cycles.filter(o => o !== c && o.len !== null).map(o => o.len);
      const ans = (st.gapAns || {})[key(c.start)];
      c.suspect = others.length >= 2 && c.len > R.GAP_LEN && c.len > R.GAP_FACTOR * median(others) && ans !== 'real';
      c.missed = ans === 'miss';
      c.excluded = !!(st.excl || {})[key(c.start)] || c.missed;
      c.usable = !c.excluded && !c.suspect;
    }
    return { cycles, starts, pending, between, kind };
  }

  function cycleDays(st, c, today) {
    const end = c.next !== null ? c.next - 1 : today; const out = [];
    for (let n = c.start; n <= end; n++) { const r = (st.days || {})[key(n)]; if (r) out.push([n, r]); }
    return out;
  }

  /* ---- §8.9 markers (OvulationDetector strategies) ---- */
  function tempShift(c, dd) {
    const t = dd.filter(([, r]) => typeof r.temp === 'number' && !r.tempOff).map(([n, r]) => ({ n, t: r.temp }));
    for (let i = 6; i + 2 < t.length; i++) {
      const six = t.slice(i - 6, i);
      if (six[5].n - six[0].n > R.SPAN6 - 1) continue;
      const cover = Math.max(...six.map(x => x.t));
      const a = t[i], b = t[i + 1], c3 = t[i + 2], d4 = t[i + 3];
      if (a.t > cover && b.t > cover && c3.t > cover) {
        if (c3.t - cover >= R.SHIFT - 1e-9) return { day: a.n - c.start, marker: 'temp', conf: 'confirmed', on: c3.n, cover };
        if (d4 && d4.t > cover) return { day: a.n - c.start, marker: 'temp', conf: 'confirmed', on: d4.n, cover };
      }
    }
    return null;
  }
  function lhSurge(c, dd) {
    const p = dd.find(([, r]) => r.lh === 'pos');
    return p ? { day: p[0] - c.start + 2, marker: 'lh', conf: 'likely', on: p[0] } : null;
  }
  function mucusPeak(c, dd) {
    const wet = { watery: 1, eggwhite: 1 }, dry = { dry: 1, sticky: 1, creamy: 1 };
    let peak = null;
    for (let i = 0; i < dd.length; i++) {
      const [n, r] = dd[i];
      if (!wet[r.mucus]) continue;
      const later = dd.slice(i + 1).find(([m, q]) => q.mucus && m - n <= 3);
      if (later && dry[later[1].mucus]) peak = n;
    }
    return peak === null ? null : { day: peak - c.start + 1, marker: 'mucus', conf: 'possible', on: peak };
  }
  function resolveOvulation(c, dd) { return tempShift(c, dd) || lhSurge(c, dd) || mucusPeak(c, dd); }

  /* ---- §8.8.3 weighted learning ---- */
  function weighted(xs, mu0, sd0) {               // xs newest first
    let sw = 0, sx = 0;
    xs.forEach((x, k) => { const w = Math.pow(R.DECAY, k); sw += w; sx += w * x; });
    const mu = (sx + R.PRIOR_W * mu0) / (sw + R.PRIOR_W);
    let sv = 0; xs.forEach((x, k) => { sv += Math.pow(R.DECAY, k) * (x - mu) * (x - mu); });
    const sd = Math.max(R.MIN_SD, Math.sqrt((sv + R.PRIOR_W * sd0 * sd0) / (sw + R.PRIOR_W)));
    return { mu, sd, n: xs.length, weights: xs.map((x, k) => Math.pow(R.DECAY, k)) };
  }

  /* ---- analyse everything: CycleService::recompute twin ---- */
  function analyze(st, today) {
    const su = st.setup || {}, set = st.settings || {};
    const D = derive(st, today);
    const cycles = D.cycles;
    for (const c of cycles) { c.ov = resolveOvulation(c, cycleDays(st, c, today)); }

    const mu0 = su.cycleLen || R.PRIOR_MEAN, sd0 = su.cycleLen ? R.PRIOR_SD_KNOWN : R.PRIOR_SD_UNKNOWN;
    const usable = cycles.filter(c => c.usable);
    const learn = usable.slice(-R.LEARN_MAX).reverse();
    const stats = weighted(learn.map(c => c.len), mu0, sd0);
    stats.used = learn.map((c, k) => ({ start: c.start, len: c.len, w: stats.weights[k] }));

    // luteal length from confirmed / likely ovulations (§8.8.4)
    const lut = usable.filter(c => c.ov && (c.ov.marker === 'temp' || c.ov.marker === 'lh'))
      .map(c => c.len - c.ov.day).filter(l => l >= 5 && l <= 20);
    const L = (lut.reduce((a, b) => a + b, 0) + R.LUTEAL_PRIOR) / (lut.length + 1);
    const sdL = Math.max(R.MIN_SD, Math.sqrt((lut.reduce((a, l) => a + (l - L) * (l - L), 0) + R.LUTEAL_SD_PRIOR * R.LUTEAL_SD_PRIOR) / (lut.length + 1)));

    // period length (last 6 finished periods)
    const cur = cycles.length ? cycles[cycles.length - 1] : null;
    const finished = cycles.filter(c => !c.period.virtual && (c !== cur || c.period.end < today - 1)).slice(-R.PERIOD_WINDOW).map(c => c.period.len);
    const p0 = su.periodLen || 5;
    const pLen = rnd((finished.reduce((a, b) => a + b, 0) + p0) / (finished.length + 1));

    const out = { cycles, pending: D.pending, between: D.between, stats, L, sdL, lutealN: lut.length, pLen, today, empty: !cur };
    if (!cur) return out;

    const S0 = cur.start, cd = today - S0 + 1;
    const Lr = rnd(L);
    let next, method, ovl;
    const hbc = su.mode === 'hbc';  // §8.15: on hormonal birth control, markers don't describe a cycle
    const mk = !hbc && cur.ov && (cur.ov.marker === 'temp' || cur.ov.marker === 'lh') ? cur.ov : null;
    if (mk) {
      const h = Math.max(1, rnd(R.Z80 * sdL));
      const ml = S0 + mk.day + Lr;
      next = { lo: ml - h, hi: ml + h, ml };
      method = mk.marker;
      ovl = { lo: mk.day, hi: mk.day, mid: mk.day, marker: mk.marker, conf: mk.conf, on: mk.on };
    } else {
      next = { lo: S0 + rnd(stats.mu - R.Z80 * stats.sd), hi: S0 + rnd(stats.mu + R.Z80 * stats.sd), ml: S0 + rnd(stats.mu) };
      method = 'history';
      ovl = { lo: rnd(stats.mu - R.Z80 * stats.sd) - Lr, hi: rnd(stats.mu + R.Z80 * stats.sd) - Lr, mid: rnd(stats.mu) - Lr, marker: cur.ov ? cur.ov.marker : null, conf: cur.ov ? cur.ov.conf : 'estimate' };
      if (cur.ov && cur.ov.marker === 'mucus') ovl.mucusDay = cur.ov.day;
    }
    ovl.lo = Math.max(ovl.lo, 6); ovl.mid = Math.max(ovl.mid, ovl.lo); ovl.hi = Math.max(ovl.hi, ovl.mid);
    const late = today > next.hi;
    const fertFrom = S0 + ovl.lo - 1 - 5, fertTo = S0 + ovl.hi - 1;
    // ovulation date and its spread, for the percentages (§8.8.8)
    const ovC = S0 + ovl.mid - 1;
    const ovSd = mk ? (mk.marker === 'temp' ? 0 : R.LH_SD) : Math.sqrt(stats.sd * stats.sd + sdL * sdL);
    // Ovulation in a future cycle that starts around ml (start spread startSd): estimate + spread + window
    const futOv = (ml, startSd) => {
      const sdO = Math.sqrt(startSd * startSd + stats.sd * stats.sd + sdL * sdL), c = ml + rnd(stats.mu) - Lr - 1, h = rnd(R.Z80 * sdO);
      return { ovC: c, ovSd: sdO, fertFrom: c - 5 - h, fertTo: c + h };
    };
    const base = (next.hi - next.lo) / 2 / R.Z80;
    Object.assign(next, futOv(late ? today + 1 : next.ml, base));   // the next cycle's own fertile estimate
    const ahead = [];
    for (let k = 1; k < R.AHEAD; k++) {
      const ml = (late ? today + 1 : next.ml) + rnd(k * stats.mu);
      const h = rnd(R.Z80 * Math.sqrt(base * base + k * stats.sd * stats.sd));
      ahead.push(Object.assign({ lo: ml - h, hi: ml + h, ml }, futOv(ml, h / R.Z80)));
    }

    // §8.8.5 track record
    const rows = [];
    for (let j = 3; j < usable.length; j++) {
      const prior = usable.slice(Math.max(0, j - R.LEARN_MAX), j).map(c => c.len).reverse();
      const s = weighted(prior, mu0, sd0);
      const lo = rnd(s.mu - R.Z80 * s.sd), hi = rnd(s.mu + R.Z80 * s.sd), len = usable[j].len;
      rows.push({ start: usable[j].start, len, lo, hi, hit: len >= lo && len <= hi });
    }
    const track = rows.slice(-6);

    // §8.8.6 atlas day, §8.8.7 phase
    const C = mk ? mk.day + Lr : rnd(stats.mu);
    const O = Math.max(2, C - Lr);
    let atlasDay = cd <= O ? 1 + (cd - 1) * 13 / (O - 1) : 14 + (cd - O) * 14 / Math.max(1, C - O);
    atlasDay = Math.min(28, Math.max(1, rnd(atlasDay)));
    const todayRec = (st.days || {})[key(today)] || {};
    const bleedingNow = !!BLEED[todayRec.flow] || (cd <= Math.max(pLen, cur.period.len) && cur.period.end >= today - 1);
    let phase;
    if (su.mode === 'hbc') phase = bleedingNow ? 'bleed' : 'hbc';
    else if (bleedingNow) phase = 'menstrual';
    else if (cd < ovl.mid - 1) phase = 'follicular';
    else if (cd <= ovl.mid + 1 && !(mk && today > S0 + mk.day)) phase = 'ovulatory';
    else phase = 'luteal';
    if (phase === 'menstrual' && atlasDay > 5) atlasDay = Math.min(cd, 5);

    // fertility chance today (ADR-008: chance words, never "safe")
    let fert = null;
    if (su.mode !== 'hbc' && set.fert !== false && !late) {
      const inWin = today >= fertFrom && today <= fertTo;
      const afterConfirmed = mk && mk.marker === 'temp' && today > S0 + mk.day - 1;
      const m = todayRec.mucus, c = chanceAt(today, ovC, ovSd);
      // the word follows the number (§8.8.8): under 5% lower, under 15% medium, else higher
      const level = afterConfirmed ? 'after' : c.preg < 0.05 ? 'lower' : c.preg < 0.15 ? 'medium' : 'higher';
      fert = { level, inWin, mucusSign: m === 'watery' || m === 'eggwhite', win: c.win, preg: c.preg };
    }

    Object.assign(out, {
      cur, cd, next, method, ov: ovl, ovC, ovSd, fertFrom, fertTo, ahead, late, track, phase, atlasDay, fert,
      learning: stats.n < 3 ? 'learning' : stats.n < 6 ? 'getting' : 'learned',
    });
    out.patterns = patterns(st, cycles, today);
    out.headsups = headsups(out.patterns, next, today, late);
    out.flags = flags(st, out, today);
    return out;
  }

  /* ---- §8.10 patterns ---- */
  function signsOf(r) { return [].concat(r.pain || [], r.body || [], r.feel || []); }
  function patterns(st, cycles, today) {
    const starts = cycles.filter(c => !c.period.virtual).map(c => c.start);
    if (starts.length < 2) return { list: [], grid: [], tracked: 0, signs: [] };
    const occ = {}; const tracked = new Set();
    for (const k of Object.keys(st.days || {})) {
      const n = fromKey(k); if (n > today) continue;
      const r = st.days[k]; const sg = signsOf(r); if (!sg.length) continue;
      let best = null; for (const s of starts) { if (best === null || Math.abs(n - s) < Math.abs(n - best)) best = s; }
      const off = n - best;
      if (off < R.PAT_LO || off > R.PAT_HI) continue;
      tracked.add(best);
      for (const s of sg) (occ[s] = occ[s] || []).push({ off, s: best });
    }
    const list = [];
    for (const sign of Object.keys(occ)) {
      const o = occ[sign]; let bestW = null;
      for (let a = R.PAT_LO; a <= R.PAT_HI - 2; a++) {
        const inW = o.filter(x => x.off >= a && x.off <= a + 2);
        const cyc = new Set(inW.map(x => x.s)).size;
        if (!bestW || cyc > bestW.cyc || (cyc === bestW.cyc && inW.length > bestW.cnt)) bestW = { a, b: a + 2, cyc, cnt: inW.length };
      }
      if (bestW && bestW.cyc >= R.PAT_MIN_CYCLES && bestW.cnt / o.length >= R.PAT_SHARE) {
        // shrink the window to the offsets actually seen inside it ("days 1–2", not "days 0–3")
        const inside = o.filter(x => x.off >= bestW.a && x.off <= bestW.b).map(x => x.off);
        const a = Math.min(...inside), b = Math.max(...inside);
        list.push({ sign, label: SIGN_LABEL[sign] || sign, a, b, cycles: bestW.cyc, of: tracked.size, words: windowWords(a, b) });
      }
    }
    list.sort((x, y) => y.cycles - x.cycles);
    const signs = Object.keys(occ).sort((x, y) => occ[y].length - occ[x].length).slice(0, 7);
    const grid = signs.map(sign => {
      const row = [];
      for (let off = -7; off <= 5; off++) row.push(new Set(occ[sign].filter(x => x.off === off).map(x => x.s)).size);
      return { sign, label: SIGN_LABEL[sign] || sign, row };
    });
    return { list, grid, tracked: tracked.size, signs };
  }
  function windowWords(a, b) {
    if (b < 0) return a === b ? (-a) + (a === -1 ? ' day' : ' days') + ' before your period' : (-b) + '–' + (-a) + ' days before your period';
    if (a >= 0) return a === b ? 'on day ' + (a + 1) + ' of your period' : 'on days ' + (a + 1) + '–' + (b + 1) + ' of your period';
    return 'around the day your period starts';
  }
  function headsups(P, next, today, late) {
    if (!P || late) return [];
    return P.list.filter(p => {
      const from = next.ml + p.a, to = next.ml + p.b;
      return to >= today && from <= today + R.HEADS_DAYS;
    });
  }

  /* ---- §8.11 health flags ---- */
  function flags(st, A, today) {
    const out = [], su = st.setup || {}, hbc = su.mode === 'hbc';
    const done = A.cycles.filter(c => c.len !== null && c.usable);
    const last6 = done.slice(-6);
    const odd = last6.filter(c => c.len < R.FIGO_SHORT || c.len > R.FIGO_LONG);
    if (!hbc && odd.length >= 2) out.push({ id: 'freq', title: 'Cycles outside 24–38 days',
      saw: odd.length + ' of your last ' + last6.length + ' cycles were ' + odd.map(c => c.len + ' days').join(', ') + '.',
      why: 'Cycle length is one of the four things clinicians check about bleeding.', src: 'FIGO 2018' });
    const year = done.filter(c => c.start >= today - 365);
    if (!hbc && year.length >= 4) {
      const lens = year.map(c => c.len), d = Math.max(...lens) - Math.min(...lens);
      if (d > R.FIGO_REG) out.push({ id: 'reg', title: 'Cycle lengths moved a lot this year',
        saw: 'Your cycles ranged from ' + Math.min(...lens) + ' to ' + Math.max(...lens) + ' days (' + d + ' days apart).',
        why: 'FIGO calls cycles regular when they stay within 7–9 days of each other, depending on age.', src: 'FIGO 2018' });
    }
    const periods = A.cycles.filter(c => !c.period.virtual).map(c => c.period);
    const last3p = periods.slice(-3);
    const longP = last3p.filter(p => p.len > R.FIGO_PERIOD);
    if (longP.length) out.push({ id: 'long', title: 'A period lasted more than 8 days',
      saw: 'Your period starting ' + fmt(longP[longP.length - 1].start) + ' lasted ' + longP[longP.length - 1].len + ' days.',
      why: 'Bleeding for more than 8 days is outside the usual range.', src: 'FIGO 2018' });
    const soakIn = p => { let c = 0; for (let n = p.start; n <= p.end; n++) if (((st.days || {})[key(n)] || {}).soak) c++; return c; };
    const soaks = last3p.map(soakIn);
    if (soaks.some(c => c >= 2) || soaks.filter(c => c >= 1).length >= 2) out.push({ id: 'heavy', title: 'Very heavy flow',
      saw: 'You noted soaking through a pad or tampon in under 2 hours in ' + soaks.filter(c => c >= 1).length + ' of your last ' + last3p.length + ' periods.',
      why: 'Needing a change in under 2 hours is a sign of heavy menstrual bleeding.', src: 'CDC' });
    const lastCyc = A.cycles.filter(c => c.len !== null).slice(-3);
    const btw = lastCyc.filter(c => A.between.some(n => n > c.start && n < c.next));
    if (btw.length >= 2) out.push({ id: 'between', title: 'Bleeding between periods',
      saw: 'You marked bleeding between periods in ' + btw.length + ' of your last ' + lastCyc.length + ' cycles.',
      why: 'Bleeding between periods is worth mentioning, even when it is light.', src: 'FIGO 2018' });
    if (!hbc && A.cur) {
      const since = today - A.cur.start, regular = A.stats.sd <= 4;
      const limit = regular ? Math.max(90, R.ABSENT_FACTOR * Math.round(A.stats.mu)) : R.ABSENT_IRREG;
      if (since >= limit) out.push({ id: 'absent', title: 'No period for a long time',
        saw: 'Your last period started ' + since + ' days ago.',
        why: 'A period that stops for months has many possible causes, including pregnancy.', src: 'StatPearls' });
    }
    const hidden = st.hidden || {};
    return out.filter(f => !(hidden[f.id] && fromKey(hidden[f.id]) > today));
  }

  /* ---- §8.13 ShareFilter: the ONLY path data takes to a Viewer ---- */
  const SCOPES = ['period', 'predict', 'phase', 'fertile', 'body', 'feel', 'signals'];
  function shareView(st, A, sh, today) {
    const sc = sh.scopes || {}, days = st.days || {};
    const priv = n => !!(days[key(n)] || {}).private;
    const v = { name: (st.setup || {}).name || 'Her', updated: key(today), layers: SCOPES.filter(s => sc[s]) };
    if (!A || A.empty) return v;
    if (sc.period) {
      v.periodDays = [];
      for (const c of A.cycles) {
        if (c.period.virtual || c.start < today - 186) continue;
        for (let n = c.period.start; n <= c.period.end; n++) if (!priv(n) && BLEED[(days[key(n)] || {}).flow]) v.periodDays.push(key(n));
      }
    }
    if (sc.predict) {
      v.next = A.late ? { late: true } : { lo: key(A.next.lo), hi: key(A.next.hi), ml: key(A.next.ml), pLen: A.pLen };
      v.ahead = A.ahead.map(a => ({ lo: key(a.lo), hi: key(a.hi) }));
    }
    if (sc.phase) { v.phase = A.phase; if (sc.period) v.cycleDay = A.cd; }
    if (sc.fertile && (st.setup || {}).mode !== 'hbc' && (st.settings || {}).fert !== false && !A.late) v.fertile = { from: key(A.fertFrom), to: key(A.fertTo) };
    const recent = (pick) => {
      const out = [];
      for (let n = today - 6; n <= today; n++) { if (priv(n)) continue; const r = days[key(n)]; if (!r) continue; const s = pick(r); if (s.length) out.push({ day: key(n), signs: s }); }
      return out;
    };
    if (sc.body) v.body = recent(r => [].concat(r.pain || [], r.body || []));
    if (sc.feel) v.feel = recent(r => (r.feel || []).slice());
    if (sc.signals && A.cur) {
      v.signals = [];
      for (let n = A.cur.start; n <= today; n++) {
        if (priv(n)) continue; const r = days[key(n)]; if (!r) continue;
        const s = {}; if (typeof r.temp === 'number' && !r.tempOff) s.temp = r.temp; if (r.lh) s.lh = r.lh; if (r.mucus) s.mucus = r.mucus;
        if (Object.keys(s).length) { s.day = key(n); v.signals.push(s); }
      }
    }
    return v;   // never: note, sex, tags, private days, flags, patterns
  }
  function paddedSize(v) { const b = JSON.stringify(v).length; return Math.ceil((b + 1) / R.SNAPSHOT_STEP) * R.SNAPSHOT_STEP; }

  /* ---- sample data: "Maya", ~10 months, deterministic ---- */
  function sample(today) {
    let seed = 20261203;
    const rand = () => { seed |= 0; seed = seed + 0x6D2B79F5 | 0; let t = Math.imul(seed ^ seed >>> 15, 1 | seed); t = t + Math.imul(t ^ t >>> 7, 61 | t) ^ t; return ((t ^ t >>> 14) >>> 0) / 4294967296; };
    const lens = [29, 31, 30, 29, 29, 31, 28, 33, 30, 29];     // real cycle lengths, oldest first
    const pls = [5, 4, 5, 6, 5, 4, 5, 5, 5, 4];
    const lut = [13, 12, 13, 12, 13, 13, 12, 13, 12, 13];
    const curStart = today - 11;
    const starts = []; let s = curStart; for (let i = lens.length - 1; i >= 0; i--) { s -= lens[i]; starts.unshift(s); }
    const days = {};
    const put = (n, f) => { const k = key(n); days[k] = Object.assign(days[k] || {}, f); };
    const add = (n, field, v) => { const k = key(n); days[k] = days[k] || {}; (days[k][field] = days[k][field] || []).includes(v) || days[k][field].push(v); };
    const flowSeq = ['med', 'heavy', 'med', 'light', 'light', 'light'];
    const all = starts.concat([curStart]);
    all.forEach((st0, i) => {
      if (i === 4) return;                    // she forgot to log this period → a 58-day "gap" cycle
      const pl = i < pls.length ? pls[i] : 5;
      if (rand() < 0.4) put(st0 - 1, { flow: 'spot' });
      for (let d = 0; d < pl; d++) put(st0 + d, { flow: d === pl - 1 && pl > 4 ? 'light' : flowSeq[d] });
      if (i < all.length - 1 && rand() < 0.9) { add(st0, 'pain', 'cramps'); add(st0 + 1, 'pain', 'cramps'); }
      if (rand() < 0.6) { add(st0, 'body', 'tired'); add(st0 + 1, 'body', 'tired'); }
    });
    [8, 9].forEach(i => { put(starts[i] + 1, { soak: true }); });           // heavy-flow flag demo
    starts.forEach((st0, i) => {
      const next = i + 1 < starts.length ? starts[i + 1] : curStart;
      if (i + 1 === 4) return;                // no signs logged around the forgotten period
      if ([1, 2, 5, 6, 8, 9].includes(i)) { add(next - 2, 'pain', 'headache'); if (rand() < 0.6) add(next - 1, 'pain', 'headache'); }
      if ([2, 5, 7, 9].includes(i)) { add(next - 5, 'pain', 'tender'); add(next - 4, 'pain', 'tender'); }
      if ([3, 6, 8].includes(i)) { add(next - 3, 'body', 'bloating'); add(next - 2, 'body', 'bloating'); }
      if ([0, 5, 7, 9].includes(i)) { add(next - 2, 'feel', 'irritable'); add(next - 1, 'feel', 'irritable'); }
      const ovd = lens[i] - lut[i];
      if (rand() < 0.7) add(st0 + ovd - 1, 'feel', 'energetic');
      if (rand() < 0.5) add(st0 + 8 + Math.floor(rand() * 4), 'feel', 'calm');
      if (rand() < 0.3) add(st0 + 10 + Math.floor(rand() * 6), 'body', 'acne');
      if (rand() < 0.35) put(st0 + 12 + Math.floor(rand() * 8), { sex: true });
    });
    add(starts[1] + 14, 'pain', 'headache');  // a stray headache: patterns must tolerate noise
    // markers in the last 3 completed cycles + the current one
    const markCycle = (st0, ovd, lastDay, lh) => {
      for (let d = 1; st0 + d - 1 <= lastDay; d++) {
        const n = st0 + d - 1;
        if (d >= 3 && rand() > 0.15) {
          const hi = d > ovd; put(n, { temp: Math.round((hi ? 36.70 + (rand() - 0.5) * 0.1 : 36.30 + (rand() - 0.5) * 0.16) * 100) / 100 });
        }
        let m = null;
        if (d >= 6 && d <= 7) m = 'dry'; else if (d > 7 && d <= ovd - 5) m = 'sticky';
        else if (d > ovd - 5 && d <= ovd - 3) m = 'creamy'; else if (d === ovd - 2) m = 'watery';
        else if (d >= ovd - 1 && d <= ovd) m = 'eggwhite'; else if (d > ovd && d <= ovd + 3) m = 'sticky'; else if (d > ovd + 3) m = 'dry';
        if (m && d > 5) put(n, { mucus: m });
        if (lh && (d === ovd - 3 || d === ovd - 2)) put(n, { lh: 'neg' });
        if (lh && d === ovd - 1) put(n, { lh: 'pos' });
      }
    };
    [7, 8, 9].forEach(i => markCycle(starts[i], lens[i] - lut[i], (i + 1 < starts.length ? starts[i + 1] : curStart) - 1, i !== 8));
    markCycle(curStart, 18, today - 1, false);
    put(starts[8] + 5, { temp: 36.81, tempOff: true, note: 'Slept badly' });
    put(starts[8] + 9, { note: 'Exam week', feel: ['anxious'] });
    put(starts[9] + 9, { private: true, feel: ['low'], note: 'Rough day. Keeping this one to myself.' });
    put(starts[6] + 15, { note: 'Trip to Montréal' });
    const sh = (n) => key(today - n);
    return {
      v: 1,
      setup: { done: true, name: 'Maya', lastStart: null, periodLen: 5, cycleLen: null, mode: 'track' },
      days, excl: {}, gapAns: {}, hidden: {}, read: {},
      settings: { fert: true, predict: true, headsups: true, unit: 'C', lock: false, discreet: true, remindPeriod: true, remindTemp: true },
      account: { email: 'maya@example.com' },
      shares: [
        { id: 's1', name: 'Alex', rel: 'Partner', scopes: { period: true, predict: true, phase: true }, until: null, status: 'active', created: sh(35), checked: null, lastPub: sh(0), code: null },
        { id: 's2', name: 'Sam', rel: 'Sister', scopes: { period: true }, until: null, status: 'invited', created: sh(1), checked: null, lastPub: null, code: 'CDN-7QKM-4XRT' },
      ],
      activity: [
        { at: sh(35), text: 'Started sharing with Alex: period days, predictions, phase.' },
        { at: sh(1), text: 'Invited Sam: period days.' },
      ],
      dayOffset: 0,
    };
  }

  // Chance on any date: this cycle, or one of the cycles ahead. null when fertility is off.
  function chanceOnDate(st, A, n) {
    if (!A || A.empty) return null;
    if ((st.setup || {}).mode === 'hbc' || (st.settings || {}).fert === false) return null;
    if (n < A.cur.start || A.late) return null;
    if (n < A.next.ml) return chanceAt(n, A.ovC, A.ovSd);
    let cyc = A.next; for (const a of A.ahead) if (n >= a.ml) cyc = a;
    return chanceAt(n, cyc.ovC, cyc.ovSd);
  }

  // UC-22: every day of this cycle ('this') or the next one ('next'), with both percentages
  function chanceSeries(st, A, which) {
    if (!A || A.empty || A.late) return [];
    const from = which === 'next' ? A.next.ml : A.cur.start;
    const to = which === 'next' ? (A.ahead.length ? A.ahead[0].ml - 1 : A.next.ml + Math.round(A.stats.mu) - 1) : A.next.ml - 1;
    const out = [];
    for (let n = from; n <= to; n++) { const c = chanceOnDate(st, A, n); if (!c) return []; out.push({ n, cd: n - from + 1, win: c.win, preg: c.preg }); }
    return out;
  }

  const CORE = { R, dn, localToday, key, fromKey, parts, fmt, fmtWd, fmtRange, MON, WD, median, phi, chanceAt, chanceOnDate, chanceSeries, pctText,
    derive, analyze, weighted, tempShift, lhSurge, mucusPeak, patterns, flags, shareView, paddedSize, sample,
    SIGN_LABEL, PAIN, BODY, FEEL, SCOPES, BLEED };
  if (typeof module !== 'undefined' && module.exports) module.exports = CORE; else root.CORE = CORE;
})(typeof window !== 'undefined' ? window : globalThis);
