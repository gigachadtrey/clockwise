# Clockwise & family - web version (WebAssembly)

The friends walk around on top of any web page, stand on its images / cards / buttons / headings, talk, and you can
drag, throw, shoot and dress them. **Right-click a friend for the settings menu** (size, accessories, gun mode, bring a friend...).

Files: `clockwise.js` (tiny loader) + `clockwise.wasm` (the engine and all the art, ~33 MB, it compresses to about half when served with gzip/brotli).
They must sit **in the same folder**. Settings are remembered per website in the browser (localStorage).

## 1. Try it right now (this computer only)

    python3 serve.py          # in this folder; then open http://localhost:8765/demo.html

## 2. Put it on your own web page

    <script src="clockwise.js"></script>

That's all: it finds `clockwise.wasm` next to itself. (Put both files on your site and point `src` at them.)

## 3. On ANY website you visit

Browsers only run scripts from somewhere they can download them, so the two files have to be reachable by URL:

* **From this computer:** keep `python3 serve.py` running, then use this bookmarklet (make a bookmark whose address is this line):

      javascript:(function(){if(window.__clockwise)return;var s=document.createElement('script');s.src='http://localhost:8765/clockwise.js';document.body.appendChild(s)})()

  Click the bookmark on any page and the friends appear. Reload the page to get rid of them (or *Bye everyone* in the menu).
* **From the internet:** upload the two files to any static host (your own site, GitHub Pages, Netlify...) and use the same bookmarklet with that URL
  (it must be `https://` for `https://` sites). Note that a public host means anyone with the link can download the files.
* **Always on:** the Tampermonkey/Violentmonkey userscript below runs it on every site you list.

      // ==UserScript==
      // @name   Clockwise & family
      // @match  *://*/*
      // @grant  none
      // @run-at document-idle
      // ==/UserScript==
      (function(){ if (window.__clockwise) return; var s = document.createElement('script'); s.src = 'http://localhost:8765/clockwise.js'; document.body.appendChild(s); })();

**Won't work everywhere:** sites with a strict Content-Security-Policy (many banks, GitHub, Google apps...) block scripts and
WebAssembly from other places. Chrome may ask permission the first time a public website talks to `localhost`.

## What's different from the desktop versions

* The friends cannot take hold of your real mouse pointer (browsers don't allow moving it), so that feature is off.
* "Windows" are page elements: friends stand on the top edges of images, buttons, cards and so on, and move with them when you scroll.
* No tray icon; use the right-click menu. Mouse only for now (no touch screens).
* Custom image: any picture your browser can open (PNG, JPG, GIF, WebP...).

## Building it yourself

Needs Emscripten (https://emscripten.org). With it active:  `sh web/build-web.sh`  ->  `web-out/`.
GitHub does this for you in the *web* job of `.github/workflows/build.yml` (download the `Clockwise-Web` artifact).
