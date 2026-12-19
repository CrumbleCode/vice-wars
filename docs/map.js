// The turf map on the site. Data: map/turfs.json (written by tools/site_map.py from the mod's own turf table)
// and map/world.json (outline dots of the land). Every turf also shows its gang's letters, not only a colour.
{
const $ = id => document.getElementById(id);
const esc = v => String(v).replace(/[&<>"']/g, c => ({'&': '&amp;', '<': '&lt;', '>': '&gt;', '"': '&quot;', "'": '&#39;'}[c]));
const GANG = {
  player: ['Your gang', '#22e5d4', 'YOU'],
  lowtide: ['Low Tide Boys', '#e69f00', 'LTB'],
  manglares: ['Los Manglares', '#56b4e9', 'LM'],
  gatorroad: ['Gator Road MC', '#9ccc65', 'GRM'],
  bellacqua: ['The Bellacqua Family', '#cc79a7', 'BF'],
  sangre: ['Sangre Azul', '#ff4d6d', 'SA'],
};
const TYPE = {
  strip: ['Shopping strip', '#ffc94a', 'Shops that pay to be left alone, and corners where your product sells.'],
  nightlife: ['Nightlife', '#ff2e88', 'Bars, clubs and hotels. They sell your product and the house games pay.'],
  port: ["Smuggler's port", '#3fc5ff', 'A marina or an airstrip. Nobody sees what comes in here.'],
  yard: ['Yard', '#ff8c42', 'Warehouses and lockups where nobody asks what you make.'],
  motor: ['Motor row', '#b0bec5', "Garages that don't ask where a car came from."],
  front: ['Front street', '#22e5d4', 'Businesses that can wash dirty money.'],
  homes: ['Homes', '#8c7fb8', 'Quiet streets. Little money, but rivals come round less.'],
};
const STARC = ['#4a4170', '#5b5f97', '#3fc5ff', '#22e5d4', '#ffc94a', '#ff2e88'];
const RACKET = {insurance: 'Street insurance', foodtruck: 'Food cart', radio: 'Pirate radio', bingo: 'Gambling den',
  dock: "Smuggler's dock", grow: 'Grow house', lab: 'Drug lab', chop: 'Chop shop', workshop: 'Gun workshop',
  clinic: 'Back-alley clinic', fight: 'Fight club', press: 'Money press', crypto: 'Crypto cabin', backroom: 'The back room',
  laundromat: 'Laundromat'};
const PERK = {smugglers: 'Smugglers\' coast: rackets earn more', barracks: 'Barracks: an extra guard on every turf',
  blackmarket: 'Black market: cheaper guns', nightlife: 'Nightlife: turfs earn more', oldmoney: 'Old money: lower wages',
  media: 'The local news: more street cred', garages: 'Garages: free backup cars', hospital: 'Friendly hospital: your people are back sooner',
  quiet: 'Quiet streets: the heat dies down faster', lookouts: 'Lookouts: more warning before a raid',
  builders: 'Builders: cheaper to build', veterans: 'Veterans: your people learn faster'};
const KIND = {fence: 'fence', pawn: 'pawn shop', jewels: 'jeweller', loans: 'loan shop', bank: 'bank', carwash: 'car wash',
  laundry: 'dry cleaner', salon: 'salon', eatery: 'food', hotel: 'hotel', bar: 'bar', club: 'club', liquor: 'liquor',
  store: 'corner store', gas: 'gas station', shop: 'shop', electronics: 'electronics', gym: 'gym', clinic: 'clinic',
  garage: 'garage', guns: 'guns', dock: 'marina', airstrip: 'airstrip', warehouse: 'warehouse', farm: 'RV park',
  gamble: 'gambling', church: 'church', home: 'homes', radio: 'radio mast', police: 'police', fire: 'fire station', tourist: 'sights'};

let T = [], W = null, mode = 'owner', sel = null, view = {x: -2400, y: -5800, s: 0.3};
const svg = $('turfmap'), world = $('world');
const colour = t => mode === 'owner' ? (GANG[t.owner] || [0, '#888'])[1] : mode === 'type' ? TYPE[t.type][1] : STARC[t.stars];
const stars = n => n ? `<span class="stars" aria-label="${n} of 5 stars">${'★'.repeat(n)}<s>${'★'.repeat(5 - n)}</s></span>` : '';

function size() { const r = svg.getBoundingClientRect(); return [r.width || 800, r.height || 600]; }
function apply() {
  const [w, h] = size();
  world.setAttribute('transform', `translate(${w / 2} ${h / 2}) scale(${view.s}) translate(${-view.x} ${view.y})`);
  const min = 5 / view.s;
  for (const c of $('turfs').children) c.setAttribute('r', Math.max(+c.dataset.r, min));
  const names = view.s >= 0.55, tags = view.s >= 0.22;
  for (const l of $('labels').children) { l.setAttribute('font-size', 13 / view.s); l.style.display = names ? '' : 'none'; }
  for (const l of $('tags').children) { l.setAttribute('font-size', Math.min(+l.dataset.r * 0.62, 12 / view.s)); l.style.display = tags ? '' : 'none'; }
  for (const l of $('districts').children) { l.setAttribute('font-size', 15 / view.s); l.style.display = view.s > 0.9 ? 'none' : ''; }
  const d = $('dots'); if (d) d.setAttribute('stroke-width', 2.2 / view.s);
}
function goTo(x, y, s) { view = {x, y, s}; apply(); }
function draw() {
  $('turfs').innerHTML = T.map((t, i) => `<circle data-i="${i}" data-r="${t.r}" cx="${t.x}" cy="${-t.y}" r="${t.r}" fill="${colour(t)}" fill-opacity="${t === sel ? .95 : .6}" stroke="${t === sel ? '#fff' : '#0d0a1a'}" stroke-width="${t === sel ? 3 : 1.2}" vector-effect="non-scaling-stroke"/>`).join('');
  $('tags').innerHTML = T.map(t => `<text data-r="${t.r}" x="${t.x}" y="${-t.y}" dy=".35em" text-anchor="middle" fill="#0d0a1a" font-family="Barlow Condensed,sans-serif" font-weight="800" pointer-events="none">${esc(t.safe ? 'HOME' : (GANG[t.owner] || [0, 0, '?'])[2])}</text>`).join('');
  legend(); apply();
}
function legend() {
  let items;
  if (mode === 'owner') items = Object.values(GANG).map(([n, c, tag]) => [`<b>${tag}</b> ${esc(n)}`, c]);
  else if (mode === 'type') items = Object.values(TYPE).map(([n, c]) => [esc(n), c]);
  else items = [1, 2, 3, 4, 5].map(n => ['★'.repeat(n), STARC[n]]);
  $('legend').innerHTML = items.map(([n, c]) => `<span><i style="background:${c}"></i>${n}</span>`).join('');
}
function panel(t) {
  if (!t) { $('panel').innerHTML = '<h3>Pick a turf</h3><p>Click a circle on the map. Home Block is yours from the start.</p>'; return; }
  const g = GANG[t.owner] || [t.owner, '#888', '?'], ty = TYPE[t.type];
  const notes = [];
  if (t.safe) notes.push(['', 'Your own street. Nobody ever attacks it.']);
  if (t.starter && !t.safe) notes.push(['', 'Part of the starting area, where the two biggest gangs keep out.']);
  if (t.has.includes('fence')) {
    const f = t.places.find(p => p[1].includes('fence'));
    notes.push(['', `A fence does business here${f ? ': ' + esc(f[0]) : ''}. Hold it and what your streets can't sell goes through them for more.`]);
  }
  const op = t.has.find(h => h.startsWith('op:'));
  if (op) notes.push(['', `Something shady already runs here, so a ${esc(RACKET[op.slice(3)].toLowerCase())} does especially well.`]);
  if (t.has.includes('police')) notes.push(['warn', 'A police station close by. Rivals think twice, but your rackets draw more heat.']);
  if (t.stars === 5 && !t.safe) notes.push(['warn', 'Every gang wants this one. Expect company.']);
  $('panel').innerHTML = `<p class="where">${esc(t.district)} · ${esc(t.region)}</p><h3>${esc(t.name)}</h3>
    <div class="chips"><span class="chip gang" style="border-color:${g[1]}">${esc(g[2])} · ${esc(g[0])}</span>${t.safe ? '' : `<span class="chip">${esc(ty[0])}</span>`}${t.water ? '<span class="chip">by the water</span>' : ''}</div>
    ${stars(t.stars)}
    ${t.safe ? '' : `<p style="margin-top:8px">${esc(ty[2])}</p>`}
    ${t.fits.length ? `<h4>What you could run here</h4><div class="chips">${t.fits.map(k => `<span class="chip">${esc(RACKET[k] || k)}</span>`).join('')}</div>` : ''}
    ${notes.length ? '<h4>Good to know</h4>' + notes.map(([c, n]) => `<div class="note ${c}">${n}</div>`).join('') : ''}
    ${t.places.length ? `<h4>What's there</h4><ul>${t.places.map(p => `<li><span>${esc(p[0])}</span><em>${esc(p[1].map(k => KIND[k] || k).join(', '))}</em></li>`).join('')}</ul>` : ''}
    <h4>The district</h4><p>${esc(PERK[t.perk] || t.perk)}, for whoever holds all of it.</p>`;
}
function select(t, fly) { sel = t; draw(); panel(t); if (t && fly) goTo(t.x, t.y, Math.max(view.s, 1.1)); }

let drag = null, moved = false;
svg.addEventListener('pointerdown', e => { drag = {x: e.clientX, y: e.clientY, vx: view.x, vy: view.y}; moved = false; svg.setPointerCapture(e.pointerId); svg.classList.add('drag'); });
svg.addEventListener('pointermove', e => {
  if (drag) {
    const dx = e.clientX - drag.x, dy = e.clientY - drag.y;
    if (Math.abs(dx) + Math.abs(dy) > 4) moved = true;
    view.x = drag.vx - dx / view.s; view.y = drag.vy + dy / view.s; apply();
    $('tip').style.display = 'none'; return;
  }
  const c = e.target.closest('circle');
  if (c) {
    const t = T[+c.dataset.i], r = $('box').getBoundingClientRect(), g = GANG[t.owner] || [t.owner];
    $('tip').innerHTML = `<b>${esc(t.name)}</b> · ${esc(g[0])} ${t.stars ? '<span class="stars">' + '★'.repeat(t.stars) + '</span>' : ''}`;
    Object.assign($('tip').style, {display: 'block', left: (e.clientX - r.left + 14) + 'px', top: (e.clientY - r.top + 10) + 'px'});
  } else $('tip').style.display = 'none';
});
svg.addEventListener('pointerup', e => {
  svg.classList.remove('drag');
  if (!moved) { const c = document.elementFromPoint(e.clientX, e.clientY)?.closest?.('circle'); if (c) select(T[+c.dataset.i], false); }
  drag = null;
});
svg.addEventListener('pointerleave', () => { $('tip').style.display = 'none'; });
function zoomAt(f, cx, cy) {
  const [w, h] = size(), r = svg.getBoundingClientRect();
  const px = cx === undefined ? w / 2 : cx - r.left, py = cy === undefined ? h / 2 : cy - r.top;
  const wx = view.x + (px - w / 2) / view.s, wy = view.y - (py - h / 2) / view.s;
  const s = Math.min(8, Math.max(0.025, view.s * f));
  view.x = wx - (px - w / 2) / s; view.y = wy + (py - h / 2) / s; view.s = s; apply();
}
svg.addEventListener('wheel', e => { e.preventDefault(); zoomAt(e.deltaY < 0 ? 1.25 : 0.8, e.clientX, e.clientY); }, {passive: false});
$('zin').onclick = () => zoomAt(1.5); $('zout').onclick = () => zoomAt(1 / 1.5);
const views = {keys: [-2600, -5900, 0.3], city: [-500, 300, 0.12], all: [-3300, 300, 0.035]};
for (const k of Object.keys(views)) $('v-' + k).onclick = () => goTo(...views[k]);
for (const m of ['owner', 'type', 'stars']) $('m-' + m).onclick = () => { mode = m; for (const n of ['owner', 'type', 'stars']) $('m-' + n).setAttribute('aria-pressed', n === m); draw(); };
$('q').addEventListener('input', e => {
  const q = e.target.value.trim().toLowerCase();
  if (q.length < 2) return;
  const t = T.find(t => t.name.toLowerCase().includes(q)) || T.find(t => t.places.some(p => p[0].toLowerCase().includes(q))) || T.find(t => t.district.toLowerCase().includes(q));
  if (t) select(t, true);
});
new ResizeObserver(apply).observe(svg);

function background() {
  $('dots').outerHTML = `<path id="dots" d="${W.dots.map(p => `M${p[0]} ${-p[1]}h0`).join('')}" stroke="#3a3264" stroke-linecap="round" fill="none"/>`;
  const k = W.keys;
  $('keys').innerHTML = `<image href="map/keys.png" x="${k.x0}" y="${-k.y1}" width="${k.x1 - k.x0}" height="${k.y1 - k.y0}" preserveAspectRatio="none" style="image-rendering:pixelated" opacity=".9"/>`;
  const ds = [...new Set(T.map(t => t.district))];
  $('districts').innerHTML = ds.map(d => {
    const ts = T.filter(t => t.district === d), x = ts.reduce((a, t) => a + t.x, 0) / ts.length, y = Math.max(...ts.map(t => t.y)) + 120;
    return `<text x="${x}" y="${-y}" fill="#f5efff" fill-opacity=".85" text-anchor="middle" font-family="Barlow Condensed,sans-serif" font-weight="800" pointer-events="none">${esc(d)}</text>`;
  }).join('');
  $('labels').innerHTML = T.map(t => `<text x="${t.x}" y="${-t.y - t.r - 8}" fill="#f5efff" fill-opacity=".75" text-anchor="middle" font-family="Barlow,sans-serif" pointer-events="none">${esc(t.name)}</text>`).join('');
}
Promise.all([fetch('map/turfs.json').then(r => r.json()), fetch('map/world.json').then(r => r.json())]).then(([t, w]) => {
  T = t; W = w;
  const keys = T.filter(t => t.starter), [bw, bh] = size();
  const xs = keys.map(t => t.x), ys = keys.map(t => t.y);
  const fit = Math.min(bw / (Math.max(...xs) - Math.min(...xs) + 300), bh / (Math.max(...ys) - Math.min(...ys) + 300));
  views.keys = [(Math.max(...xs) + Math.min(...xs)) / 2, (Math.max(...ys) + Math.min(...ys)) / 2, fit];
  background(); draw(); select(T.find(t => t.safe) || null, false); goTo(...views.keys);
}).catch(() => { $('panel').innerHTML = '<p class="note warn">The map data could not be loaded.</p>'; });
}
