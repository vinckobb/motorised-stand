// Minimal renderer for the .dc.html design files, used only to export the
// screens for the DWIN display. Supports what the designs use: {{ path }}
// holes in text and attributes, <sc-for>, <sc-if>, <dc-import>, <helmet> and
// a `class Component extends DCLogic` with renderVals().
//
// window.DC_FILES = { "Main.dc.html": "<!doctype html>…", … }
// window.dcRender(file, props, state) renders into document.body.

class DCLogic {
  constructor(props) {
    this.props = props || {};
    this.state = {};
  }
  setState(s) {
    Object.assign(this.state, typeof s === 'function' ? s(this.state) : s);
  }
  forceUpdate() {}
}
window.DCLogic = DCLogic;

function parseFile(name) {
  const src = window.DC_FILES[name];
  if (!src) throw new Error('missing design file ' + name);
  const doc = new DOMParser().parseFromString(src, 'text/html');
  const xdc = doc.querySelector('x-dc');
  const helmet = xdc.querySelector('helmet');
  if (helmet) helmet.remove();
  const script = doc.querySelector('script[data-dc-script]');
  let Cls = null;
  if (script) {
    // eslint-disable-next-line no-new-func
    Cls = new Function('DCLogic', script.textContent + '\nreturn Component;')(DCLogic);
  }
  return { xdc, Cls };
}

function lookup(scope, path) {
  path = path.trim();
  if (path === 'true') return true;
  if (path === 'false') return false;
  if (path === 'null') return null;
  if (/^-?\d+(\.\d+)?$/.test(path)) return Number(path);
  if (/^'.*'$/.test(path) || /^".*"$/.test(path)) return path.slice(1, -1);
  let v = scope;
  for (const part of path.split('.')) {
    if (v == null) return undefined;
    v = v[part];
  }
  return v;
}

const HOLE = /\{\{([^}]*)\}\}/g;
const WHOLE = /^\s*\{\{([^}]*)\}\}\s*$/;

function interp(str, scope) {
  return str.replace(HOLE, (_, p) => {
    const v = lookup(scope, p);
    return v == null ? '' : String(v);
  });
}

function attrValue(raw, scope) {
  const m = raw.match(WHOLE);
  if (m) return lookup(scope, m[1]);
  return interp(raw, scope);
}

function kebabToCamel(s) {
  return s.replace(/-([a-z])/g, (_, c) => c.toUpperCase());
}

function renderComponent(name, props, stateOverride) {
  const { xdc, Cls } = parseFile(name.endsWith('.dc.html') ? name : name + '.dc.html');
  let vals = {};
  if (Cls) {
    const inst = new Cls(props || {});
    if (stateOverride) inst.state = Object.assign({}, inst.state, stateOverride);
    vals = inst.renderVals() || {};
  }
  const scope = Object.assign({}, props || {}, vals);
  const frag = document.createDocumentFragment();
  for (const child of Array.from(xdc.childNodes)) renderNode(child, scope, frag);
  return frag;
}

function renderNode(node, scope, out) {
  if (node.nodeType === Node.TEXT_NODE) {
    out.appendChild(document.createTextNode(interp(node.textContent, scope)));
    return;
  }
  if (node.nodeType !== Node.ELEMENT_NODE) return;
  const tag = node.tagName.toLowerCase();
  if (tag === 'sc-for') {
    const list = attrValue(node.getAttribute('list'), scope) || [];
    const as = node.getAttribute('as') || 'item';
    list.forEach((item, i) => {
      const sub = Object.assign({}, scope, { [as]: item, $index: i });
      for (const c of Array.from(node.childNodes)) renderNode(c, sub, out);
    });
    return;
  }
  if (tag === 'sc-if') {
    if (attrValue(node.getAttribute('value'), scope)) {
      for (const c of Array.from(node.childNodes)) renderNode(c, scope, out);
    }
    return;
  }
  if (tag === 'dc-import') {
    const props = {};
    let name = null;
    for (const a of Array.from(node.attributes)) {
      if (a.name === 'name') name = a.value;
      else if (!a.name.startsWith('hint-')) props[kebabToCamel(a.name)] = attrValue(a.value, scope);
    }
    out.appendChild(renderComponent(name, props, null));
    return;
  }
  const el = document.createElement(tag === 'svg' || node.namespaceURI === 'http://www.w3.org/2000/svg' ? tag : tag);
  let target = el;
  if (node.namespaceURI === 'http://www.w3.org/2000/svg' || tag === 'svg' || ['path', 'rect', 'circle', 'g', 'line', 'polyline', 'polygon'].includes(tag)) {
    target = document.createElementNS('http://www.w3.org/2000/svg', node.localName);
  }
  for (const a of Array.from(node.attributes)) {
    if (/^on[A-Z]/.test(a.name) || /^on[a-z]+$/.test(a.name)) continue;
    const v = attrValue(a.value, scope);
    if (v === false || v == null) continue;
    target.setAttribute(a.name, v === true ? '' : String(v));
  }
  for (const c of Array.from(node.childNodes)) renderNode(c, scope, target);
  out.appendChild(target);
}

window.dcRender = function (file, props, state) {
  document.body.innerHTML = '';
  const root = document.createElement('div');
  root.id = 'dc-root';
  root.appendChild(renderComponent(file, props || {}, state || null));
  document.body.appendChild(root);
};
