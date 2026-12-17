/* Clockwise & family (web): everything the browser has to do for the engine.
   Runs inside the Emscripten module (Module.cw). The C side is web/main_web.c. */
Module.cw = (function () {
  var M = Module;
  var host, root, cv, cx, menuEl = null, running = false, raf = 0;
  var dpr = 1, vw = 0, vh = 0;
  var pets = {}, bubs = {}, bloodCv = null, bloodCx = null, bloodOn = false;
  var sndRaw = {}, sndBuf = {}, actx = null;
  var els = [], elIds = new WeakMap(), nextId = 1, lastList = 0;
  var listeners = [];

  function on(t, ev, fn, opt) { t.addEventListener(ev, fn, opt); listeners.push([t, ev, fn, opt]); }
  function css(px) { return px / dpr; }

  /* ---------- drawing ---------- */
  function present(id, ptr, W, H, x, y, alpha) {
    var pe = pets[id];
    if (!pe) pe = pets[id] = { c: document.createElement('canvas'), x: 0, y: 0, a: 255 };
    if (pe.c.width !== W || pe.c.height !== H) { pe.c.width = W; pe.c.height = H; pe.g = pe.c.getContext('2d'); }
    pe.g.putImageData(new ImageData(new Uint8ClampedArray(M.HEAPU8.buffer, ptr, W * H * 4), W, H), 0, 0);
    pe.x = x; pe.y = y; pe.a = alpha;
  }
  function move(id, x, y, alpha) { var pe = pets[id]; if (pe) { pe.x = x; pe.y = y; pe.a = alpha; } }
  function petGone(id) { delete pets[id]; delete bubs[id]; }
  function wrapText(g, text, maxW) {
    var out = [], paras = text.split('\n');
    for (var p = 0; p < paras.length; p++) {
      var words = paras[p].split(' '), line = '';
      for (var i = 0; i < words.length; i++) {
        var w = words[i], t = line ? line + ' ' + w : w;
        if (g.measureText(t).width <= maxW || !line) {
          if (g.measureText(t).width > maxW) {                  /* one long word (or CJK text): break by character */
            var chunk = '';
            for (var k = 0; k < t.length; k++) { if (g.measureText(chunk + t[k]).width > maxW && chunk) { out.push(chunk); chunk = ''; } chunk += t[k]; }
            line = chunk;
          } else line = t;
        } else { out.push(line); line = w; }
      }
      out.push(line);
    }
    return out;
  }
  function bubble(id, text, px) {
    var c = document.createElement('canvas'), g = c.getContext('2d');
    var font = '600 ' + px + 'px system-ui,-apple-system,"Segoe UI",Roboto,"Noto Sans","Noto Sans CJK JP",sans-serif';
    g.font = font;
    var lines = wrapText(g, text, px * 15), lh = Math.round(px * 1.3), tw = 0;
    for (var i = 0; i < lines.length; i++) tw = Math.max(tw, g.measureText(lines[i]).width);
    var padx = Math.round(px * 0.8), pady = Math.round(px * 0.55), tail = Math.round(px * 0.8), r = Math.round(px * 0.8);
    var W = Math.ceil(tw) + padx * 2 + 4, H = lines.length * lh + pady * 2 + tail + 4;
    c.width = W; c.height = H; g = c.getContext('2d'); g.font = font; g.textBaseline = 'middle';
    var bw = W - 4, bh = H - tail - 4, x0 = 2, y0 = 2, cxm = W / 2;
    g.beginPath();
    g.moveTo(x0 + r, y0); g.lineTo(x0 + bw - r, y0); g.quadraticCurveTo(x0 + bw, y0, x0 + bw, y0 + r);
    g.lineTo(x0 + bw, y0 + bh - r); g.quadraticCurveTo(x0 + bw, y0 + bh, x0 + bw - r, y0 + bh);
    g.lineTo(cxm + tail * 0.5, y0 + bh); g.lineTo(cxm, y0 + bh + tail); g.lineTo(cxm - tail * 0.5, y0 + bh);
    g.lineTo(x0 + r, y0 + bh); g.quadraticCurveTo(x0, y0 + bh, x0, y0 + bh - r);
    g.lineTo(x0, y0 + r); g.quadraticCurveTo(x0, y0, x0 + r, y0); g.closePath();
    g.fillStyle = 'rgba(255,255,255,0.97)'; g.fill();
    g.lineWidth = Math.max(1.5, px * 0.12); g.strokeStyle = '#2a2230'; g.stroke();
    g.fillStyle = '#221e2a';
    for (i = 0; i < lines.length; i++) g.fillText(lines[i], x0 + padx, y0 + pady + lh * i + lh / 2);
    var b = bubs[id] || (bubs[id] = { x: 0, y: 0, a: 255, vis: false });
    b.c = c; b.vis = false;
    return (W & 0xFFFF) | ((H & 0xFFFF) << 16);
  }
  function bubbleAt(id, x, y, alpha) { var b = bubs[id]; if (b) { b.x = x; b.y = y; b.a = alpha; b.vis = true; } }
  function bubbleHide(id) { var b = bubs[id]; if (b) b.vis = false; }
  function blood(ptr, W, H, x0, y0) {
    if (!bloodCv) { bloodCv = document.createElement('canvas'); bloodCx = bloodCv.getContext('2d'); }
    if (bloodCv.width !== vw || bloodCv.height !== vh) { bloodCv.width = vw; bloodCv.height = vh; }
    bloodCx.putImageData(new ImageData(new Uint8ClampedArray(M.HEAPU8.buffer, ptr, W * H * 4), W, H), x0, y0);
    bloodOn = true;
  }
  function bloodClear() { if (bloodCx) bloodCx.clearRect(0, 0, bloodCv.width, bloodCv.height); bloodOn = false; }
  var ropes = {};
  function rope(id, ptr, n) {
    if (!n) { delete ropes[id]; return; }
    var a = new Int32Array(M.HEAP32.buffer, ptr, n * 2), pts = [];
    for (var i = 0; i < n; i++) pts.push([a[i * 2], a[i * 2 + 1]]);
    ropes[id] = pts;
  }
  function drawRopes() {
    for (var k in ropes) {
      var p = ropes[k], w = Math.max(2, Math.round(3 * Math.max(1, dpr)));
      if (+k >= 1002) { cx.fillStyle = '#968470'; for (var d = 0; d < p.length; d++) cx.fillRect(p[d][0] - 2, p[d][1] - 2, 4, 4); continue; }
      if (+k >= 1000) { cx.lineCap = 'round'; cx.beginPath(); cx.moveTo(p[0][0], p[0][1]); cx.lineTo(p[1][0], p[1][1]); cx.strokeStyle = '#ff1414'; cx.lineWidth = w * 2; cx.stroke(); cx.strokeStyle = '#ffe0d6'; cx.lineWidth = w * 0.7; cx.stroke(); continue; }
      cx.lineCap = 'round'; cx.lineJoin = 'round';
      cx.beginPath(); cx.moveTo(p[0][0], p[0][1]);
      for (var i = 1; i < p.length - 1; i++) { var mx = (p[i][0] + p[i + 1][0]) / 2, my = (p[i][1] + p[i + 1][1]) / 2; cx.quadraticCurveTo(p[i][0], p[i][1], mx, my); }
      cx.lineTo(p[p.length - 1][0], p[p.length - 1][1]);
      cx.strokeStyle = '#3a2a14'; cx.lineWidth = w + 2; cx.stroke();
      cx.strokeStyle = '#c79a52'; cx.lineWidth = w; cx.stroke();
      cx.beginPath(); cx.arc(p[0][0], p[0][1], w * 1.4, 0, 6.2832); cx.fillStyle = '#c79a52'; cx.fill(); cx.strokeStyle = '#3a2a14'; cx.lineWidth = 1.5; cx.stroke();
    }
  }
  function render() {
    cx.clearRect(0, 0, cv.width, cv.height);
    cx.globalAlpha = 1;
    if (bloodOn) cx.drawImage(bloodCv, 0, 0);
    var k;
    drawRopes();
    for (k in pets) { var pe = pets[k]; cx.globalAlpha = pe.a / 255; cx.drawImage(pe.c, pe.x, pe.y); }
    for (k in bubs) { var b = bubs[k]; if (b.vis && b.c) { cx.globalAlpha = b.a / 255; cx.drawImage(b.c, b.x, b.y); } }
    cx.globalAlpha = 1;
  }

  /* ---------- the page's elements are the platforms ---------- */
  var SURFACE = { IMG: 1, VIDEO: 1, CANVAS: 1, IFRAME: 1, BUTTON: 1, INPUT: 1, SELECT: 1, TEXTAREA: 1, H1: 1, H2: 1, H3: 1, H4: 1, NAV: 1, HEADER: 1, FOOTER: 1, ASIDE: 1,
                  FIGURE: 1, TABLE: 1, PRE: 1, FORM: 1, BLOCKQUOTE: 1, ARTICLE: 1, SECTION: 1, MAIN: 1 };
  function refreshList() {
    var all = document.querySelectorAll('body *'), n = Math.min(all.length, 3500), out = [];
    for (var i = 0; i < n; i++) {
      var e = all[i];
      if (e === host || e.tagName === 'SCRIPT' || e.tagName === 'STYLE' || e.tagName === 'LINK' || e.tagName === 'META') continue;
      var ok = !!SURFACE[e.tagName];
      if (!ok) {
        var cs = getComputedStyle(e);
        if (cs.display === 'none' || cs.visibility === 'hidden') continue;
        var bg = cs.backgroundColor;
        ok = (bg && bg !== 'transparent' && !/rgba\(.*,\s*0\)$/.test(bg)) || (cs.borderTopWidth !== '0px' && cs.borderTopStyle !== 'none') || cs.boxShadow !== 'none' || cs.backgroundImage !== 'none';
      }
      if (ok) out.push(e);
    }
    els = out;
  }
  function scan(outPtr, max) {
    var now = performance.now();
    if (now - lastList > 2500) { lastList = now; refreshList(); }
    var W = window.innerWidth, H = window.innerHeight, n = 0, h32 = M.HEAP32, base = outPtr >> 2;
    for (var i = els.length - 1; i >= 0 && n < max; i--) {          /* later in the page = on top: list those first */
      var e = els[i];
      if (!e.isConnected) continue;
      var r = e.getBoundingClientRect();
      if (r.width < 24 || r.height < 12 || r.bottom <= 0 || r.top >= H || r.right <= 0 || r.left >= W) continue;
      if (r.width >= W * 0.98 && r.height >= H * 0.9) continue;      /* the page itself */
      var id = elIds.get(e);
      if (!id) { id = nextId++; elIds.set(e, id); }
      var x0 = Math.max(0, r.left), x1 = Math.min(W, r.right), j = base + n * 5;
      h32[j] = id; h32[j + 1] = Math.round(x0 * dpr); h32[j + 2] = Math.round(r.top * dpr); h32[j + 3] = Math.round(x1 * dpr); h32[j + 4] = Math.round(r.bottom * dpr);
      n++;
    }
    return n;
  }

  /* the friends push the page around: shift (CSS translate) and widen an element */
  function nudge(id, dx, dy, dw, dh) {
    for (var i = 0; i < els.length; i++) {
      var e = els[i];
      if (elIds.get(e) !== id) continue;
      var o = e.cwOff || (e.cwOff = { x: 0, y: 0 });
      o.x += dx / dpr; o.y += dy / dpr; e.style.translate = o.x + 'px ' + o.y + 'px';
      if (dw) e.style.width = (e.offsetWidth + dw / dpr) + 'px';
      if (dh) e.style.height = (e.offsetHeight + dh / dpr) + 'px';
      return;
    }
  }

  /* ---------- settings ---------- */
  function store(s) { try { localStorage.setItem('clockwise-family', s); } catch (e) {} }
  function load(buf, cap) {
    var s = ''; try { s = localStorage.getItem('clockwise-family') || ''; } catch (e) {}
    if (!s) return 0;
    M.stringToUTF8(s, buf, cap);
    return Math.min(M.lengthBytesUTF8(s), cap - 1);
  }

  /* ---------- sound ---------- */
  function soundLoad(kind, ptr, len) { sndRaw[kind] = M.HEAPU8.slice(ptr, ptr + len).buffer; }
  function soundPlay(kind) {
    try {
      if (!actx) actx = new (window.AudioContext || window.webkitAudioContext)();
      if (actx.state === 'suspended') actx.resume();
      var go = function () { var s = actx.createBufferSource(); s.buffer = sndBuf[kind]; s.connect(actx.destination); s.start(); };
      if (sndBuf[kind]) go();
      else if (sndRaw[kind]) { var raw = sndRaw[kind].slice(0); actx.decodeAudioData(raw, function (b) { sndBuf[kind] = b; go(); }); }
    } catch (e) {}
  }

  /* ---------- the right-click menu ---------- */
  function closeMenu() { if (menuEl) { menuEl.remove(); menuEl = null; } }
  function buildMenu(items, who, sub) {
    var d = document.createElement('div'); d.className = 'm' + (sub ? ' sub' : '');
    items.forEach(function (it) {
      var r = document.createElement('div');
      if (it.y === 2) { r.className = 'sep'; d.appendChild(r); return; }
      r.className = it.y === 1 ? 'lbl' : 'it';
      var ck = document.createElement('span'); ck.className = 'ck'; ck.textContent = it.k ? '✓' : ''; r.appendChild(ck);
      var tx = document.createElement('span'); tx.className = 'tx'; tx.textContent = it.t; r.appendChild(tx);
      if (it.y === 3) {
        var ar = document.createElement('span'); ar.className = 'ar'; ar.textContent = '▸'; r.appendChild(ar);
        var child = buildMenu(it.s || [], who, true); r.appendChild(child);
        r.addEventListener('mouseenter', function () {
          child.style.display = 'block'; child.style.left = '100%'; child.style.right = 'auto'; child.style.top = '-5px';
          var b = child.getBoundingClientRect();
          if (b.right > window.innerWidth) { child.style.left = 'auto'; child.style.right = '100%'; }
          if (b.bottom > window.innerHeight) child.style.top = (-5 - (b.bottom - window.innerHeight)) + 'px';
        });
        r.addEventListener('mouseleave', function () { child.style.display = 'none'; });
      } else if (it.y === 0) {
        r.addEventListener('click', function (e) { e.stopPropagation(); closeMenu(); M._cw_menu_cmd(who, it.c); });
      }
      d.appendChild(r);
    });
    return d;
  }
  function menu(json, x, y, who) {
    closeMenu();
    var items; try { items = JSON.parse(json); } catch (e) { return; }
    menuEl = buildMenu(items, who, false);
    menuEl.style.display = 'block'; menuEl.style.left = css(x) + 'px'; menuEl.style.top = css(y) + 'px';
    root.appendChild(menuEl);
    var b = menuEl.getBoundingClientRect();
    if (b.right > window.innerWidth) menuEl.style.left = Math.max(0, window.innerWidth - b.width - 4) + 'px';
    if (b.bottom > window.innerHeight) menuEl.style.top = Math.max(0, window.innerHeight - b.height - 4) + 'px';
    cv.style.pointerEvents = 'none';
  }

  /* ---------- a picture picked from the user's files ---------- */
  function pickImage(who) {
    var inp = document.createElement('input'); inp.type = 'file'; inp.accept = 'image/*'; inp.style.display = 'none';
    root.appendChild(inp);
    inp.addEventListener('change', function () {
      var f = inp.files && inp.files[0]; inp.remove();
      if (!f) return;
      createImageBitmap(f).then(function (bm) {
        var k = Math.min(1, 512 / Math.max(bm.width, bm.height)), w = Math.max(1, Math.round(bm.width * k)), h = Math.max(1, Math.round(bm.height * k));
        var c = document.createElement('canvas'); c.width = w; c.height = h;
        var g = c.getContext('2d'); g.drawImage(bm, 0, 0, w, h);
        var d = g.getImageData(0, 0, w, h).data, p = M._malloc(w * h * 4);
        M.HEAPU8.set(d, p); M._cw_custom_image(who, p, w, h); M._free(p);
      }, function () { alert("Couldn't open that picture."); });
    });
    inp.click();
  }

  /* ---------- pointer ---------- */
  function cursor(kind) {
    if (menuEl) return;
    cv.style.pointerEvents = kind ? 'auto' : 'none';
    cv.style.cursor = kind === 2 ? 'grabbing' : kind === 1 ? 'grab' : 'default';
  }
  function pt(e) { return [Math.round(e.clientX * dpr), Math.round(e.clientY * dpr)]; }
  function onMove(e) { var p = pt(e); M._cw_pointer(p[0], p[1], e.buttons & 1 ? 1 : 0); }
  function onDown(e) {
    if (e.button !== 0) return;
    closeMenu();
    var p = pt(e);
    if (M._cw_down(p[0], p[1], e.timeStamp)) { e.preventDefault(); e.stopPropagation(); }
  }
  function onUp(e) { var p = pt(e); M._cw_pointer(p[0], p[1], 0); }
  function onCtx(e) {
    var p = pt(e);
    if (M._cw_hit(p[0], p[1])) { e.preventDefault(); e.stopPropagation(); M._cw_context(p[0], p[1]); }
  }

  /* ---------- lifecycle ---------- */
  function resize() {
    /* the engine draws every friend at full size in memory: on a 2x screen that is 4x the pixels and memory, so by default we render at CSS-pixel size
       and let the browser scale the canvas up. Set window.CLOCKWISE_RENDER_SCALE = 2 before loading for sharper (but heavier) pets. */
    dpr = Math.min(window.devicePixelRatio || 1, window.CLOCKWISE_RENDER_SCALE || 1);
    vw = Math.round(window.innerWidth * dpr); vh = Math.round(window.innerHeight * dpr);
    if (cv) { cv.width = vw; cv.height = vh; cv.style.width = window.innerWidth + 'px'; cv.style.height = window.innerHeight + 'px'; }
    M._cw_resize(vw, vh, dpr);
  }
  function loop(t) {
    if (!running) return;
    M._cw_frame(t / 1000);
    render();
    raf = requestAnimationFrame(loop);
  }
  var STYLE = '.m{position:fixed;display:none;min-width:190px;background:#fbfaf7;color:#221e2a;border:1px solid #2a2230;border-radius:8px;padding:4px 0;font:13px/1.2 system-ui,-apple-system,"Segoe UI",Roboto,sans-serif;box-shadow:0 6px 24px rgba(0,0,0,.28);pointer-events:auto;user-select:none;z-index:2}' +
    '.m.sub{position:absolute}.it,.lbl{position:relative;display:flex;align-items:center;padding:5px 12px 5px 6px;white-space:nowrap}' +
    '.it{cursor:default}.it:hover{background:#6a30b8;color:#fff}.lbl{color:#7d7589;font-weight:600}' +
    '.ck{width:16px;text-align:center}.tx{flex:1}.ar{margin-left:18px;opacity:.7}.sep{height:1px;background:#d9d4de;margin:4px 8px}';
  function start() {
    if (running) return;
    if (!document.body) { document.addEventListener('DOMContentLoaded', start, { once: true }); return; }
    host = document.createElement('div');
    host.setAttribute('data-clockwise', '');
    host.style.cssText = 'all:initial;position:fixed;left:0;top:0;width:0;height:0;z-index:2147483647;pointer-events:none';
    root = host.attachShadow({ mode: 'closed' });
    var st = document.createElement('style'); st.textContent = STYLE; root.appendChild(st);
    cv = document.createElement('canvas');
    cv.style.cssText = 'position:fixed;left:0;top:0;pointer-events:none;z-index:1;background:transparent';
    root.appendChild(cv); cx = cv.getContext('2d');
    document.body.appendChild(host);
    resize();
    running = true;
    on(window, 'resize', resize);
    on(window, 'mousemove', onMove, true);
    on(window, 'mouseup', onUp, true);
    on(window, 'keydown', function (e) { if ((e.key === 'r' || e.key === 'R') && !e.repeat && !e.ctrlKey && !e.metaKey && !e.altKey) { M._cw_key_r(); } }, true);      /* R while holding a friend: tie him to a rope */
    on(window, 'blur', function () { M._cw_pointer(-100000, -100000, 0); });
    on(window, 'contextmenu', onCtx, true);
    on(window, 'keydown', function (e) { if (e.key === 'Escape') closeMenu(); }, true);
    on(window, 'mousedown', function (e) { if (menuEl && e.target !== host) closeMenu(); }, true);      /* clicks inside our shadow tree arrive retargeted to the host */
    on(cv, 'mousedown', onDown);
    on(cv, 'contextmenu', onCtx);
    M._cw_boot(vw, vh, dpr, performance.now() / 1000);
    M._cw_pointer(-100000, -100000, 0);
    raf = requestAnimationFrame(loop);
  }
  function quit() {
    running = false; cancelAnimationFrame(raf); closeMenu();
    listeners.forEach(function (l) { l[0].removeEventListener(l[1], l[2], l[3]); });
    listeners = [];
    if (host) host.remove();
    window.__clockwise = null;
  }
  return { start: start, quit: quit, present: present, move: move, petGone: petGone, bubble: bubble, bubbleAt: bubbleAt, bubbleHide: bubbleHide,
           scan: scan, blood: blood, bloodClear: bloodClear, store: store, load: load, soundLoad: soundLoad, soundPlay: soundPlay,
           menu: menu, pickImage: pickImage, cursor: cursor, rope: rope, nudge: nudge };
})();
