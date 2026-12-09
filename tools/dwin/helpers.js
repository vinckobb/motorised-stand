// DOM helpers used by build.py to find and prepare the dynamic parts of a
// rendered design (see pages.py). Evaluated after every render.
window.dw = {
  L: 'sk',
  rects: {},
  root() { return document.getElementById('dc-root'); },
  t(sk, en) { return dw.L === 'en' ? en : sk; },
  all(sel, scope) { return Array.from((scope || dw.root()).querySelectorAll(sel)); },
  norm(s) { return s.replace(/\s+/g, ' ').trim(); },
  el(id) { return document.querySelector('[data-dw="' + id + '"]'); },

  // innermost element whose whole text is t
  text(t, n = 0) {
    const out = dw.all('*').filter((e) => dw.norm(e.textContent) === t &&
      !Array.from(e.children).some((c) => dw.norm(c.textContent) === t));
    if (!out[n]) throw new Error('text not found: ' + t);
    return out[n];
  },
  // element whose style attribute contains sub
  style(sub, n = 0) {
    const out = dw.all('[style]').filter((e) => e.getAttribute('style').includes(sub));
    if (!out[n]) throw new Error('style not found: ' + sub);
    return out[n];
  },
  // wrap the n-th occurrence of a token (not part of a longer number) in a span
  wrap(tok, n = 0, scope) {
    const esc = tok.replace(/[.*+?^${}()|[\]\\]/g, '\\$&');
    const re = new RegExp('(^|[^0-9.])(' + esc + ')(?![0-9]|\\.[0-9])', 'g');
    const walker = document.createTreeWalker(scope || dw.root(), NodeFilter.SHOW_TEXT);
    let k = 0, node;
    while ((node = walker.nextNode())) {
      re.lastIndex = 0;
      let m;
      while ((m = re.exec(node.data))) {
        if (k++ < n) continue;
        const start = m.index + m[1].length;
        const mid = node.splitText(start);
        mid.splitText(m[2].length);
        const s = document.createElement('span');
        mid.parentNode.insertBefore(s, mid);
        s.appendChild(mid);
        return s;
      }
    }
    throw new Error('token not found: ' + tok);
  },
  // wrap the first number inside el
  wrapNum(el) {
    const m = el.textContent.match(/[-−+]?\d[\d.]*/);
    if (!m) throw new Error('no number in ' + el.textContent);
    return dw.wrap(m[0], 0, el);
  },
  // make a number span at least as wide as `sample`, right-aligned
  minw(span, sample) {
    const keep = span.textContent;
    span.style.display = 'inline-block';
    span.textContent = sample;
    const w = span.getBoundingClientRect().width;
    span.textContent = keep;
    span.style.minWidth = Math.ceil(w) + 'px';
    span.style.textAlign = 'right';
    return span;
  },
  tag(id, el, hide) {
    if (!el) throw new Error('hook not found: ' + id);
    if (Array.isArray(el)) { dw.rects[id] = el; return; }
    el.setAttribute('data-dw', id);
    if (hide) el.setAttribute('data-dw-hide', '');
  },
  rectOf(id) {
    if (dw.rects[id]) return dw.rects[id];
    const b = dw.el(id).getBoundingClientRect();
    return [b.x, b.y, b.width, b.height];
  },
  settingRows() {
    const first = dw.all('[role=group], a[href^="KlavesnicaNast"]')[0];
    return Array.from(first.parentElement.parentElement.children);
  },
  // element's box widened to the right edge of its parent (minus the same inset)
  stretch(el) {
    const b = el.getBoundingClientRect(), p = el.parentElement.getBoundingClientRect();
    return [b.x, b.y, p.right - (b.x - p.left) - b.x, b.height];
  },
  box(el) { const b = el.getBoundingClientRect(); return [b.x, b.y, b.width, b.height]; },
  // rectangle from the top of `a` down to just above `b`, as wide as `a`
  until(a, b, gap = 4) {
    const ra = a.getBoundingClientRect(), rb = b.getBoundingClientRect();
    return [ra.x, ra.y, ra.width, rb.y - gap - ra.y];
  },
  union(...els) {
    const bs = els.map((e) => e.getBoundingClientRect());
    const x0 = Math.min(...bs.map((b) => b.left)), y0 = Math.min(...bs.map((b) => b.top));
    const x1 = Math.max(...bs.map((b) => b.right)), y1 = Math.max(...bs.map((b) => b.bottom));
    return [x0, y0, x1 - x0, y1 - y0];
  },
  pad(r, l, t, rr, b) { return [r[0] - l, r[1] - t, r[2] + l + rr, r[3] + t + b]; },
  copyStyle(src, dst) {
    dst.setAttribute('style', src.getAttribute('style') || '');
    const a = src.querySelectorAll('*'), b = dst.querySelectorAll('*');
    for (let i = 0; i < Math.min(a.length, b.length); i++) {
      if (a[i].hasAttribute('style')) b[i].setAttribute('style', a[i].getAttribute('style'));
    }
  },

  // segmented control: show segment j as the selected one
  seg(group, j) {
    const bs = Array.from(group.querySelectorAll('button'));
    const on = bs.find((b) => b.getAttribute('aria-pressed') === 'true');
    const off = bs.find((b) => b.getAttribute('aria-pressed') !== 'true');
    const sOn = on.getAttribute('style'), sOff = off.getAttribute('style');
    bs.forEach((b, i) => b.setAttribute('style', i === j ? sOn : sOff));
  },

  // keep an element's box while its text changes
  freeze(el) {
    const b = el.getBoundingClientRect();
    el.style.display = 'inline-block';
    el.style.boxSizing = 'border-box';
    el.style.width = b.width + 'px';
    el.style.textAlign = 'center';
    return el;
  },

  touchables() {
    return dw.all('button, a').map((e) => {
      const b = e.getBoundingClientRect();
      return { tag: e.tagName, rect: [b.x, b.y, b.width, b.height],
               href: e.getAttribute('href') || '', text: dw.norm(e.textContent) };
    }).filter((e) => e.rect[2] > 0 && e.rect[3] > 0);
  },

  // status bar: pin "Z <value>" so the value ends left of the widest cluster
  hookBarZ(x0) {
    const z = dw.all('span').find((s) => /^Z [-−]?[\d.]+$/.test(dw.norm(s.textContent)) &&
      s.getBoundingClientRect().top < 28);
    if (!z) throw new Error('no Z in the status bar');
    const val = dw.norm(z.textContent).slice(2);
    z.textContent = 'Z ';
    const s = document.createElement('span');
    s.textContent = val;
    z.appendChild(s);
    dw.minw(s, '00.000');
    s.style.marginLeft = '3px';
    const next = z.nextElementSibling.getBoundingClientRect().left;
    z.style.marginRight = (next - x0) + 'px';
    return s;
  },

  // artistic variable glyphs
  glyphProbe(id) {
    const el = dw.el(id);
    const b = el.getBoundingClientRect();
    const res = { left: b.left, right: b.right };
    el.innerHTML = '<span id="dwg">0</span>';
    el.removeAttribute('data-dw-hide');
    el.style.visibility = 'visible';
    res.line = dw.box(document.getElementById('dwg'));
    return res;
  },
  glyph(id, ch) {
    const el = dw.el(id);
    el.innerHTML = '<span id="dwg">' + (ch === '-' ? '−' : ch) + '</span>';
    return dw.box(document.getElementById('dwg'));
  },

  // keypad entry: 8 character cells ending at the right edge of `el`
  cellWidth(el) {
    const keep = el.innerHTML;
    el.innerHTML = '<span id="dwc">0</span>';
    const b = document.getElementById('dwc').getBoundingClientRect();
    el.innerHTML = keep;
    return { w: Math.ceil(b.width), top: b.top, h: b.height };
  },
  cell(el, k) {
    const c = dw.cellWidth(el);
    const right = el.getBoundingClientRect().right;
    return [right - (8 - k) * c.w, c.top, c.w, c.h];
  },
  cellChar(el, k, ch) {
    const c = dw.cellWidth(el);
    el.innerHTML = '<span id="dwc">' + (ch === '-' ? '−' : ch) + '</span>';
    const w = document.getElementById('dwc').getBoundingClientRect().width;
    el.style.display = 'inline-block';
    el.style.paddingRight = ((7 - k) * c.w + (c.w - w) / 2) + 'px';
    el.removeAttribute('data-dw-hide');
    el.style.visibility = 'visible';
  },

  // slider: fill and thumb at p %
  slider(p) {
    dw.style('width: 60%; background: #F5A524').style.width = p + '%';
    dw.style('left: 60%; top: 50%').style.left = p + '%';
  },
  sliderRect() {
    const tr = dw.style('width: 60%; background: #F5A524').parentElement.getBoundingClientRect();
    return [tr.x - 12, tr.y + tr.height / 2 - 12, tr.width + 24, 24];
  },
};
