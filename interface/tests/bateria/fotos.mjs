// Fotos de estados específicos: node fotos.mjs saida "nome|vp|tam|perfil|tema|escala|estado" ...
import { readFileSync, writeFileSync, mkdirSync } from 'node:fs';
import { abrirChrome, viewport, navegar, wait } from './lib.mjs';
import { ESTADOS } from './estados.mjs';
const [dir, ...pedidos] = process.argv.slice(2); mkdirSync(dir, { recursive: true });
const c = await abrirChrome(process.cwd() + '/prof-fotos', 9361);
await c.cmd('Page.addScriptToEvaluateOnNewDocument', { source: readFileSync('inpage.js', 'utf8') });
let vpAtual = '', base;
for (const p of pedidos) {
  const [nome, vp, tam, perfil, tema, escala, estado, extra] = p.split('|');
  if (vp !== vpAtual) { const [w, h] = vp.split('x').map(Number); await viewport(c, w, h); await navegar(c, 'abertura=0'); base = await c.ev('__salvar()'); vpAtual = vp; }
  const js = ESTADOS.find(e => e[0] === estado)[1];
  await c.ev(`(() => { __restaurar(${JSON.stringify(base)}); Object.assign(S, ${JSON.stringify({ tam, perfil, tema, escala: Number(escala) })}); ${js} ${extra || ''} render(); return 1; })()`);
  await wait(250);
  const r = JSON.parse(await c.ev(`(() => { const d = document.getElementById('device'); window.scrollTo(0, d.getBoundingClientRect().top + scrollY); const b = d.getBoundingClientRect(); return JSON.stringify({ x: b.left + scrollX, y: b.top + scrollY, w: b.width, h: b.height }); })()`));
  await wait(80);
  const img = await c.cmd('Page.captureScreenshot', { format: 'png', clip: { x: r.x, y: r.y, width: r.w, height: r.h, scale: 1 } });
  writeFileSync(`${dir}/${nome}.png`, Buffer.from(img.data, 'base64'));
}
c.fechar();
