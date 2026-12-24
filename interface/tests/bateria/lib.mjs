// Utilitários CDP para a bateria de testes (Chrome headless, sem dependências).
import { spawn } from 'node:child_process';
import zlib from 'node:zlib';
export const wait = ms => new Promise(r => setTimeout(r, ms));
export const BASE = process.env.BASE || 'http://127.0.0.1:8000/';

export async function abrirChrome(perfilDir, porta) {
  const chrome = spawn('google-chrome', ['--headless=new', '--disable-gpu', '--hide-scrollbars', '--no-first-run',
    '--autoplay-policy=no-user-gesture-required', `--remote-debugging-port=${porta}`, '--user-data-dir=' + perfilDir, 'about:blank'], { stdio: 'ignore' });
  // O Chrome nunca fica órfão (ocupando memória) se o teste for interrompido ou der erro.
  const matar = () => { try { chrome.kill('SIGKILL'); } catch {} };
  process.on('exit', matar);
  for (const sinal of ['SIGINT', 'SIGTERM', 'SIGHUP']) process.on(sinal, () => { matar(); process.exit(130); });
  process.on('uncaughtException', e => { console.error(e); matar(); process.exit(1); });
  let ws;
  for (let i = 0; i < 60 && !ws; i++) {
    try { const l = await (await fetch(`http://127.0.0.1:${porta}/json`)).json(); const p = l.find(x => x.type === 'page'); if (p) ws = new WebSocket(p.webSocketDebuggerUrl); } catch {}
    if (!ws) await wait(250);
  }
  await new Promise(r => ws.onopen = r);
  let id = 0; const pend = new Map(); const ouvintes = [];
  ws.onmessage = m => {
    const d = JSON.parse(m.data);
    if (d.id && pend.has(d.id)) { pend.get(d.id)(d); pend.delete(d.id); }
    else if (d.method) ouvintes.forEach(f => f(d));
  };
  const cmd = (method, params = {}) => new Promise((res, rej) => { const i = ++id; pend.set(i, d => d.error ? rej(new Error(method + ': ' + d.error.message)) : res(d.result)); ws.send(JSON.stringify({ id: i, method, params })); });
  const ev = async (expr, awaitPromise = true) => {
    const r = await cmd('Runtime.evaluate', { expression: expr, returnByValue: true, awaitPromise });
    if (r.exceptionDetails) throw new Error('eval: ' + (r.exceptionDetails.exception?.description || r.exceptionDetails.text) + '\n  em: ' + expr.slice(0, 160));
    return r.result.value;
  };
  const erros = [];
  ouvintes.push(d => {
    if (d.method === 'Runtime.exceptionThrown') erros.push({ tipo: 'exceção JS', msg: d.params.exceptionDetails.exception?.description || d.params.exceptionDetails.text });
    if (d.method === 'Runtime.consoleAPICalled' && ['error', 'warning', 'assert'].includes(d.params.type)) erros.push({ tipo: 'console.' + d.params.type, msg: d.params.args.map(a => a.value ?? a.description).join(' ') });
    if (d.method === 'Log.entryAdded' && ['error', 'warning'].includes(d.params.entry.level)) erros.push({ tipo: 'log.' + d.params.entry.level, msg: d.params.entry.text + (d.params.entry.url ? ' ' + d.params.entry.url : '') });
    if (d.method === 'Network.responseReceived' && d.params.response.status >= 400) erros.push({ tipo: 'HTTP ' + d.params.response.status, msg: d.params.response.url });
    if (d.method === 'Network.loadingFailed' && !d.params.canceled) erros.push({ tipo: 'rede', msg: d.params.errorText + ' ' + (d.params.blockedReason || '') });
  });
  await cmd('Runtime.enable'); await cmd('Log.enable'); await cmd('Network.enable'); await cmd('Page.enable'); await cmd('DOM.enable'); await cmd('CSS.enable');
  return { chrome, ws, cmd, ev, erros, ouvintes, fechar: () => { try { ws.close(); } catch {} chrome.kill('SIGKILL'); } };
}

export async function viewport(c, w, h, extra = {}) {
  await c.cmd('Emulation.setDeviceMetricsOverride', { width: w, height: h, deviceScaleFactor: 1, mobile: false, ...extra });
}

export async function navegar(c, query, esperar = 600) {
  await c.cmd('Page.navigate', { url: BASE + '?' + query });
  for (let i = 0; i < 40; i++) { await wait(100); try { if (await c.ev(`typeof S === 'object' && typeof render === 'function' && document.readyState === 'complete'`)) break; } catch {} }
  try { await c.ev(`document.fonts.ready.then(() => 1)`); } catch {}
  await wait(esperar);
}

// Clique real: move, pressiona, treme alguns px e solta (como um dedo ou mão com tremor).
export async function clicarEm(c, x, y, tremor = 4, segurarMs = 60) {
  await c.cmd('Input.dispatchMouseEvent', { type: 'mouseMoved', x, y });
  await c.cmd('Input.dispatchMouseEvent', { type: 'mousePressed', x, y, button: 'left', buttons: 1, clickCount: 1 });
  const passos = tremor ? 3 : 0;
  for (let k = 1; k <= passos; k++) { await c.cmd('Input.dispatchMouseEvent', { type: 'mouseMoved', x: x + (tremor * k) / passos, y: y + (tremor * k) / (passos * 2), button: 'left', buttons: 1 }); await wait(segurarMs / Math.max(1, passos)); }
  if (!passos) await wait(segurarMs);
  await c.cmd('Input.dispatchMouseEvent', { type: 'mouseReleased', x: x + tremor, y: y + tremor / 2, button: 'left', buttons: 0, clickCount: 1 });
}
export async function tocarEm(c, x, y, tremor = 3, segurarMs = 80) {
  await c.cmd('Input.dispatchTouchEvent', { type: 'touchStart', touchPoints: [{ x, y, radiusX: 8, radiusY: 8, force: 1 }] });
  if (tremor) { await wait(segurarMs / 2); await c.cmd('Input.dispatchTouchEvent', { type: 'touchMove', touchPoints: [{ x: x + tremor, y: y + tremor / 2, radiusX: 8, radiusY: 8, force: 1 }] }); await wait(segurarMs / 2); }
  else await wait(segurarMs);
  await c.cmd('Input.dispatchTouchEvent', { type: 'touchEnd', touchPoints: [] });
}
export async function tecla(c, key) {
  const mapa = { ArrowUp: [38, 'ArrowUp'], ArrowDown: [40, 'ArrowDown'], ArrowLeft: [37, 'ArrowLeft'], ArrowRight: [39, 'ArrowRight'], Enter: [13, 'Enter'], Escape: [27, 'Escape'], Backspace: [8, 'Backspace'], ' ': [32, 'Space'], Tab: [9, 'Tab'] };
  const [code, nome] = mapa[key] || [key.toUpperCase().charCodeAt(0), 'Key' + key.toUpperCase()];
  const txt = key.length === 1 ? key : (key === 'Enter' ? '\r' : undefined);
  await c.cmd('Input.dispatchKeyEvent', { type: txt ? 'keyDown' : 'rawKeyDown', key, code: nome, windowsVirtualKeyCode: code, nativeVirtualKeyCode: code, text: txt, unmodifiedText: txt });
  await c.cmd('Input.dispatchKeyEvent', { type: 'keyUp', key, code: nome, windowsVirtualKeyCode: code, nativeVirtualKeyCode: code });
}

export async function captura(c, clip) {
  const r = await c.cmd('Page.captureScreenshot', { format: 'png', clip: { ...clip, scale: 1 } });
  return decodificarPNG(Buffer.from(r.data, 'base64'));
}
export function decodificarPNG(buf) {
  let pos = 8, w, h, tipo, idat = [];
  while (pos < buf.length) {
    const len = buf.readUInt32BE(pos), t = buf.toString('ascii', pos + 4, pos + 8), d = buf.subarray(pos + 8, pos + 8 + len);
    if (t === 'IHDR') { w = d.readUInt32BE(0); h = d.readUInt32BE(4); tipo = d[9]; }
    else if (t === 'IDAT') idat.push(d); else if (t === 'IEND') break;
    pos += 12 + len;
  }
  const raw = zlib.inflateSync(Buffer.concat(idat));
  const bpp = tipo === 6 ? 4 : tipo === 2 ? 3 : tipo === 4 ? 2 : 1, stride = w * bpp, out = Buffer.alloc(w * h * 4);
  let prev = Buffer.alloc(stride), p = 0;
  for (let y = 0; y < h; y++) {
    const f = raw[p++], line = Buffer.from(raw.subarray(p, p + stride)); p += stride;
    for (let x = 0; x < stride; x++) {
      const a = x >= bpp ? line[x - bpp] : 0, b = prev[x], cc = x >= bpp ? prev[x - bpp] : 0; let v = line[x];
      if (f === 1) v += a; else if (f === 2) v += b; else if (f === 3) v += (a + b) >> 1;
      else if (f === 4) { const pp = a + b - cc, pa = Math.abs(pp - a), pb = Math.abs(pp - b), pc = Math.abs(pp - cc); v += (pa <= pb && pa <= pc) ? a : (pb <= pc ? b : cc); }
      line[x] = v & 255;
    }
    for (let x = 0; x < w; x++) {
      const o = (y * w + x) * 4;
      if (bpp >= 3) { out[o] = line[x * bpp]; out[o + 1] = line[x * bpp + 1]; out[o + 2] = line[x * bpp + 2]; out[o + 3] = bpp === 4 ? line[x * bpp + 3] : 255; }
      else { out[o] = out[o + 1] = out[o + 2] = line[x * bpp]; out[o + 3] = 255; }
    }
    prev = line;
  }
  return { w, h, px: (x, y) => { x = Math.max(0, Math.min(w - 1, Math.round(x))); y = Math.max(0, Math.min(h - 1, Math.round(y))); const o = (y * w + x) * 4; return [out[o], out[o + 1], out[o + 2]]; } };
}
export const lum = ([r, g, b]) => { const f = v => { v /= 255; return v <= 0.03928 ? v / 12.92 : ((v + 0.055) / 1.055) ** 2.4; }; return 0.2126 * f(r) + 0.7152 * f(g) + 0.0722 * f(b); };
export const contraste = (a, b) => { const la = lum(a), lb = lum(b); return (Math.max(la, lb) + 0.05) / (Math.min(la, lb) + 0.05); };
export const mistura = (fg, bg, a) => fg.map((v, i) => Math.round(v * a + bg[i] * (1 - a)));
