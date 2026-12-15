/* runs outside the module, right after it is defined: start the pets as soon as the page has this script */
(function () {
  if (typeof window === 'undefined' || window.__clockwise) return;
  window.__clockwise = { loading: true };
  var base = __cwScript.replace(/[^\/]*$/, '');
  createClockwise({ locateFile: function (f) { return base + f; } }).then(function (m) {
    window.__clockwise = m;
    m.cw.start();
  }, function (e) { window.__clockwise = null; console.error('Clockwise: could not start', e); });
})();
