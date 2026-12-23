#!/usr/bin/env python3
"""Reads the faceplate layout of the mockup (docs/mockup/index.html) and writes what the JUCE editor needs:
  assets/ui/faceplate*.png  the static faceplate at 2x (labels, scales, panels), one per colour look and text size, with every live part hidden
  src/ui/LayoutGen.h        the position of every control, display and readout, in mockup pixels (2200 wide), once per text size
The editor draws the live parts (knobs, LEDs, switches, displays, meters, values) natively on top, so the plugin
window is the mockup. Run after every mockup change:  python3 tools/extract_layout.py   (needs playwright + chromium)"""
import json, os, sys
from playwright.sync_api import sync_playwright
root = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
URL = "file://" + os.path.join(root, "docs/mockup/index.html") + "?shot=1"
JS_IDS = r"""() => {
  const win = document.querySelector('#win'), W = win.getBoundingClientRect();
  const R = (e) => { const r = e.getBoundingClientRect(); return [Math.round(r.left - W.left), Math.round(r.top - W.top), Math.round(r.width), Math.round(r.height)]; };
  const F = (e) => e ? parseFloat(getComputedStyle(e).fontSize) : 0;
  const vis = (e) => { const r = e.getBoundingClientRect(); return r.width > 2 && r.height > 2 && getComputedStyle(e).visibility !== 'hidden'; };
  const rec = []; const orig = window.setParam; window.setParam = function (id) { rec.push(id); return orig.apply(this, arguments); };
  const out = { win: [Math.round(W.width), Math.round(W.height)], knobs: [], leds: [], sws: [], el: {}, fs: {} };
  document.querySelectorAll('.kw').forEach((w) => { const k = w.querySelector('.knob'); if (!k || !vis(k)) return; rec.length = 0;
    k.dispatchEvent(new MouseEvent('dblclick', { bubbles: true })); if (!rec.length) return;
    const val = w.querySelector('.val'), kv = w.querySelector('.kv');
    out.knobs.push({ id: rec[0], r: R(k), v: kv ? R(kv) : null, f: F(kv), col: val ? getComputedStyle(val).stroke : '', big: w.classList.contains('big') }); });
  document.querySelectorAll('button.ledb, button.pb').forEach((b) => { if (!vis(b) || b.closest('.rig') || b.closest('.sw')) return; rec.length = 0; b.click(); if (!rec.length) return; b.click();
    out.leds.push({ id: rec[0], r: R(b), f: F(b), mini: b.classList.contains('mini'), txt: b.textContent.trim() }); });
  document.querySelectorAll('.sw').forEach((s) => { const b = s.querySelector('button.ledb'); if (!b || !vis(b)) return; rec.length = 0; b.click(); if (!rec.length) return; b.click();
    const l = s.querySelector('.l u'), r = s.querySelector('.r u');
    out.sws.push({ id: rec[0], r: R(b), f: F(s.querySelector('.l em')), lu: l ? R(l) : null, ru: r ? R(r) : null, lt: R(s.querySelector('.l em')), rt: R(s.querySelector('.r em')), ls: s.querySelector('.l em').textContent, rs: s.querySelector('.r em').textContent }); });
  window.setParam = orig;
  const ids = ['pPrev', 'pName', 'pNext', 'pSave', 'pMore', 'bHelp', 'bSet', 'bAbout', 'disp', 'cvGR', 'cvVU', 'cvM', 'ro', 'gTot', 'tRate', 'tDots', 'settleB', 'settleT', 'cvGT', 'hint', 'hpsB', 'lpsB'];
  ids.forEach((i) => { const e = document.getElementById(i); if (e && vis(e)) { out.el[i] = R(e); out.fs[i] = F(e); } });
  [...document.querySelectorAll('.kw')].forEach((w) => { const l = w.querySelector('.kl'); if (l && vis(l) && l.textContent === 'Release' && w.querySelector('.mled')) { const s = w.querySelectorAll('.cn > span'); [0, 1, 2].forEach((i) => { out.el['relC' + i] = R(s[i]); out.fs.relC0 = F(s[0]); s[i].classList.add('relc'); }); } });
  const sel = document.getElementById('tubeSel'); if (sel && vis(sel)) { out.el.tubeSel = R(sel); out.fs.tubeSel = F(sel); }

  const tl = document.getElementById('tLine'); if (tl && vis(tl)) { out.el.tLine = R(tl); out.fs.tLine = F(tl); out.fs.tLineS = F(tl.querySelector('small')); }
  const rd = document.querySelectorAll('#ro > div'); if (vis(rd[0])) out.fs.roRow = R(rd[2])[1] - R(rd[0])[1];
  document.querySelectorAll('[data-page]').forEach((e) => { if (vis(e)) out.el['page' + e.dataset.page.toUpperCase()] = R(e); }); out.fs.tab = F(document.querySelector('[data-view]'));
  out.tabs = [...document.querySelectorAll('[data-view]')].filter(vis).map((t) => ({ v: t.dataset.view, r: R(t) }));
  return out; }"""
HIDE = """.knob,.kv,.ledb,button.pb,.sw u,canvas,#ro,#gTot,#tRate,#tDots,#settleB,#settleT,#sizeT,#tubeSel,#tLine,#hpsB,#lpsB,#pNameT,#hint,.relc,.tick{visibility:hidden!important}
.sw .l em,.sw .r em{visibility:hidden!important}.foot>span:first-child{visibility:hidden!important}"""
SUF = ("", "-l", "-xl", "-h1", "-h2")   # text sizes: Normal, Large, Extra large, Huge page 1 (Preamp, Dynamics) and page 2 (EQ, Output)
Q = ("0", "1", "2", "3", "3&pg=b")
lays = []
with sync_playwright() as p:
    b = p.chromium.launch(executable_path="/usr/bin/google-chrome", args=["--no-sandbox"])
    for ts in range(5):
        pg = b.new_page(viewport={"width": 2400, "height": 1400}, device_scale_factor=2)
        pg.goto(URL + "&ts=%s" % Q[ts]); pg.wait_for_timeout(1500); pg.evaluate("() => { setWinScale(1, false); }"); lays.append(pg.evaluate(JS_IDS)); pg.add_style_tag(content=HIDE)
        pg.evaluate("() => document.querySelectorAll('[data-view]').forEach(t => t.setAttribute('aria-pressed', 'false'))"); pg.wait_for_timeout(300)
        for look, name in (("purr", "faceplate"), ("navy", "faceplate-navy"), ("soda", "faceplate-soda")):   # one faceplate per colour look and text size
            pg.evaluate("(l) => setLook(l)", look); pg.wait_for_timeout(200); f = os.path.join(root, "assets/ui/%s%s.png" % (name, SUF[ts])); pg.locator("#win").screenshot(path=f)
            from PIL import Image, ImageDraw; im = Image.open(f).convert("RGB"); d = ImageDraw.Draw(im); d.rectangle((0, 0, 59, im.height), fill=0); d.rectangle((im.width - 60, 0, im.width, im.height), fill=0); im.save(f, optimize=True)   # the wood sides are drawn by the plugin
        pg.close()
    b.close()
def r4(r): return "{ %d, %d, %d, %d }" % tuple(r) if r else "{ 0, 0, 0, 0 }"
def col(s):
    import re; m = re.findall(r"[\d.]+", s or "")
    return "0xff%02x%02x%02x" % tuple(int(float(x)) for x in m[:3]) if len(m) >= 3 else "0xff02ebba"
L = lays[0]; els = sorted(L["el"]); fk = ["pName", "gTot", "tRate", "tLine", "tLineS", "settleT", "hpsB", "tubeSel", "relC0", "ro", "roRow", "tab"]
els = sorted(set(els) | set(lays[3]["el"])); zero = [0, 0, 0, 0]
for x in lays:   # a control that a Huge page does not show keeps its place in the list with an empty rectangle
    for k in els: x["el"].setdefault(k, zero)
    for k in fk: x["fs"].setdefault(k, 0)
    for g in ("knobs", "leds", "sws"):
        have = {k["id"]: k for k in x[g]}; x[g] = [have.get(k["id"]) or {**k, **{q: zero for q in ("r", "v", "lu", "ru", "lt", "rt") if q in k}} for k in L[g]]
for g in ("knobs", "leds", "sws"):
    for k in range(len(L[g])): assert (lays[3][g][k]["r"] == zero) != (lays[4][g][k]["r"] == zero), (g, L[g][k]["id"])
n = {g: len(L[g]) for g in ("knobs", "leds", "sws", "tabs")}
o = ["// generated by tools/extract_layout.py from docs/mockup/index.html, do not edit by hand", "#pragma once", "namespace pvc::layout {",
     "struct R { int x, y, w, h; };", 
     "struct Knob { const char* id; R r, v; unsigned col; bool big; float f; };", "struct Led { const char* id; R r; bool mini; const char* txt; float f; };",
     "struct Sw { const char* id; R r, lu, ru, lt, rt; const char* ls; const char* rs; float f; };", "struct Tab { const char* v; R r; };",
     "// one layout per text size: 0 Normal, 1 Large, 2 Extra large, 3 and 4 the two pages of Huge (what a page does not show has an empty rectangle). The f values are font sizes in CSS pixels",
     "struct Lay {", "    int ts, W, H; float ck;   // ck: how much larger the displays are drawn",
     "    Knob knobs[%(knobs)d]; Led leds[%(leds)d]; Sw sws[%(sws)d]; Tab tabs[%(tabs)d];" % n,
     "    R %s;" % ", ".join(els), "    float %s;" % ", ".join("f_" + k for k in fk), "};", "inline const Lay lays[5] = {"]
for ts, x in enumerate(lays):
    o.append("{ %d, %d, %d, %sf," % (ts, x["win"][0], x["win"][1], ("1.0", "1.35", "1.6", "1.6", "1.6")[ts]))
    o.append("  {"); o += ['    { "%s", %s, %s, %s, %s, %.2ff },' % (k["id"], r4(k["r"]), r4(k["v"]), col(k["col"]), "true" if k["big"] else "false", k["f"]) for k in x["knobs"]]; o.append("  }, {")
    o += ['    { "%s", %s, %s, %s, %.2ff },' % (l["id"], r4(l["r"]), "true" if l["mini"] else "false", json.dumps(l["txt"]), l["f"]) for l in x["leds"]]; o.append("  }, {")
    o += ['    { "%s", %s, %s, %s, %s, %s, %s, %s, %.2ff },' % (s["id"], r4(s["r"]), r4(s["lu"]), r4(s["ru"]), r4(s["lt"]), r4(s["rt"]), json.dumps(s["ls"]), json.dumps(s["rs"]), s["f"]) for s in x["sws"]]; o.append("  }, {")
    o += ['    { "%s", %s },' % (t["v"], r4(t["r"])) for t in x["tabs"]]; o.append("  },")
    o += ["  %s,   // %s" % (r4(x["el"][k]), k) for k in els]; o.append("  %s }," % ", ".join("%.2ff" % x["fs"][k] for k in fk))
o.append("};"); o.append("}"); open(os.path.join(root, "src/ui/LayoutGen.h"), "w").write("\n".join(o) + "\n")
print(n, els)
