import { readFileSync, writeFileSync } from 'node:fs';
import { abrirChrome, viewport, navegar, captura, contraste, mistura, wait } from './lib.mjs';
import { ESTADOS, FIXOS, LIVRES } from './estados.mjs';
const OUT = process.argv[2] || 'out/sweep.json';
const RAPIDO = process.argv.includes('--rapido');
const c = await abrirChrome(process.cwd() + '/prof-sweep', 9360);
await c.cmd('Page.addScriptToEvaluateOnNewDocument', { source: readFileSync('inpage.js', 'utf8') });
const achados = []; let renders = 0;
const anotar = (combo, p) => achados.push({ ...p, combo });

async function aplicar(base, cfg, js) {
  await c.ev(`(() => { __restaurar(${JSON.stringify(base)}); Object.assign(S, ${JSON.stringify(cfg)}); ${js} render(); return 1; })()`);
  await c.ev(`new Promise(r => requestAnimationFrame(() => requestAnimationFrame(r)))`);
  await c.ev(`(() => { const d = document.getElementById('device'); window.scrollTo(0, d.getBoundingClientRect().top + scrollY); return 1; })()`);
  await wait(60);
}

async function contrasteDe(res) {
  const [dx, dy, dw, dh] = res.D;
  const img = await captura(c, { x: dx + res.sx, y: dy + res.sy, width: dw, height: dh });
  const ruins = [];
  for (const t of res.contraste) {
    let fundo = t.fundo;
    const [l, tp, r, b] = t.ret.map((v, i) => v - (i % 2 ? dy : dx));
    if (!fundo) { // amostra o fundo nas bordas da linha de texto, longe dos traços das letras
      const pts = [];
      for (let k = 1; k <= 5; k++) { const x = l + (r - l) * k / 6; pts.push(img.px(x, tp - 1), img.px(x, b + 1)); }
      pts.sort((p, q) => dist(q, t.fg) - dist(p, t.fg));
      const metade = pts.slice(0, Math.max(3, pts.length / 2));
      fundo = [0, 1, 2].map(i => metade.map(p => p[i]).sort((a, b) => a - b)[Math.floor(metade.length / 2)]);
    }
    const fg = t.alfa < 0.999 ? mistura(t.fg, fundo, t.alfa) : t.fg;
    const cr = contraste(fg, fundo);
    const grande = t.fs >= 24 || (t.fs >= 18.66 && t.peso >= 700);
    const min = grande ? 3 : 4.5;
    if (cr < min) ruins.push({ cat: 'contraste', msg: `${cr.toFixed(2)}:1 (mín ${min}) "${t.texto}" ${rgb(fg)} sobre ${rgb(fundo)}`, alvo: t.alvo });
  }
  return ruins;
}
const dist = (a, b) => Math.abs(a[0] - b[0]) + Math.abs(a[1] - b[1]) + Math.abs(a[2] - b[2]);
const rgb = p => '#' + p.map(v => Math.round(v).toString(16).padStart(2, '0')).join('');

async function estadosForcados(combo) {
  const { root } = await c.cmd('DOM.getDocument', { depth: 0 });
  const raizSel = (await c.ev(`!!document.querySelector('#app .dlg')`)) ? '#app .dlg button' : '#app button';
  const { nodeIds } = await c.cmd('DOM.querySelectorAll', { nodeId: root.nodeId, selector: raizSel });
  const call = async (objectId, fn, args = []) => (await c.cmd('Runtime.callFunctionOn', { objectId, functionDeclaration: fn, arguments: args.map(value => ({ value })), returnByValue: true })).result.value;
  for (const nodeId of nodeIds) {
    const { object } = await c.cmd('DOM.resolveNode', { nodeId });
    const ler = `function(){ const s=getComputedStyle(this); return [s.outlineStyle, s.outlineWidth, s.outlineColor, s.boxShadow, s.backgroundColor].join(' / '); }`;
    const a = await call(object.objectId, `function(){ if(!__mostrado(this)) return null; this.scrollIntoView({block:'nearest', inline:'nearest'}); const r=this.getBoundingClientRect(); const cx0=r.left+r.width/2, cy0=r.top+r.height/2; if (cx0<0||cy0<0||cx0>=innerWidth||cy0>=innerHeight) return null; const e0=document.elementFromPoint(cx0,cy0); if(!e0||!(e0===this||this.contains(e0))) return null; return { cx:r.left+r.width/2, cy:r.top+r.height/2, d: __desc(this), off: this.getAttribute('aria-disabled')==='true' }; }`);
    if (!a) continue;
    const estilo0 = await call(object.objectId, ler);
    await c.cmd('CSS.forcePseudoState', { nodeId, forcedPseudoClasses: ['active', 'hover'] });
    const p = await call(object.objectId, `function(cx,cy){ const r=this.getBoundingClientRect(); const e=document.elementFromPoint(cx,cy); return { dentro: cx>=r.left&&cx<=r.right&&cy>=r.top&&cy<=r.bottom, alvo: !!e && (e===this||this.contains(e)), r:[Math.round(r.left),Math.round(r.top),Math.round(r.width),Math.round(r.height)] }; }`, [a.cx, a.cy]);
    await c.cmd('CSS.forcePseudoState', { nodeId, forcedPseudoClasses: ['hover'] });
    const h = await call(object.objectId, `function(cx,cy){ const r=this.getBoundingClientRect(); return cx>=r.left&&cx<=r.right&&cy>=r.top&&cy<=r.bottom; }`, [a.cx, a.cy]);
    await c.cmd('CSS.forcePseudoState', { nodeId, forcedPseudoClasses: ['focus', 'focus-visible'] });
    const estiloF = await call(object.objectId, ler);
    await c.cmd('CSS.forcePseudoState', { nodeId, forcedPseudoClasses: [] });
    if (!a.off && (!p.dentro || !p.alvo)) anotar(combo, { cat: 'pressionar-move', msg: `ao pressionar o centro sai do botão (novo ret ${p.r.join(',')})`, alvo: a.d });
    if (!a.off && !h) anotar(combo, { cat: 'hover-move', msg: 'passar o mouse tira o botão de baixo do ponteiro', alvo: a.d });
    if (estiloF === estilo0) anotar(combo, { cat: 'sem-foco-visivel', msg: 'foco não muda o visual', alvo: a.d });
  }
}

const combosPorVp = [];
combosPorVp.push({ vp: [1300, 1000], tams: FIXOS });
for (const [w, h] of LIVRES) combosPorVp.push({ vp: [w, h], tams: ['livre'] });
const PERFIS = [['senior', 'escuro'], ['senior', 'claro'], ['junior', 'escuro'], ['junior', 'claro']];
const t0 = Date.now();
for (const { vp, tams } of combosPorVp) {
  await viewport(c, vp[0], vp[1]);
  await navegar(c, 'abertura=0');
  const base = await c.ev(`__salvar()`);
  for (const tam of tams) for (const [perfil, tema] of PERFIS) for (const escala of (tam === 'livre' ? [1] : [1, 1.15, 1.3])) {
    for (const [nome, js] of ESTADOS) {
      if (RAPIDO && !(tema === 'escuro')) continue;
      const combo = `${nome} · ${tam === 'livre' ? 'livre ' + vp.join('x') : tam} · ${perfil}/${tema}${escala !== 1 ? ' · letra ' + escala : ''}`;
      c.erros.length = 0;
      await aplicar(base, { tam, perfil, tema, escala }, js);
      renders++;
      const res = await c.ev(`__auditar()`);
      res.problemas.forEach(p => anotar(combo, p));
      if (escala === 1) (await contrasteDe(res)).forEach(p => anotar(combo, p));
      if (escala === 1 && tema === 'escuro' && (tam !== 'livre' || vp[0] === 1920 || vp[0] === 360)) {
        await estadosForcados(combo);
        const al = await c.ev(`__alcance()`);
        al.inalcancaveis.forEach(d => anotar(combo, { cat: 'joystick-inalcancavel', msg: 'setas/joystick não chegam', alvo: d }));
        if (!al.inalcancaveis.length) al.presos.forEach(p => anotar(combo, { cat: 'joystick-preso', msg: `daqui não se chega a ${p.faltam.join(' | ')}`, alvo: p.de }));
        await c.ev(`render()`);
        const vc = await c.ev(`__varreduraCobre()`);
        vc.fora.forEach(d => anotar(combo, { cat: 'varredura-fora', msg: 'acionador nunca destaca este botão', alvo: d }));
        vc.repetidos.forEach(d => anotar(combo, { cat: 'varredura-repetido', msg: 'botão aparece em dois blocos', alvo: d }));
        if (vc.numerosRepetidos.length) anotar(combo, { cat: 'varredura-ordem', msg: `data-scan repetido: ${vc.numerosRepetidos.join(', ')}`, alvo: nome });
      }
      c.erros.forEach(e => anotar(combo, { cat: 'erro', msg: `${e.tipo}: ${e.msg}`.slice(0, 300), alvo: '' }));
    }
  }
  process.stdout.write(`vp ${vp.join('x')} ok (${renders} telas, ${((Date.now() - t0) / 1000).toFixed(0)}s)\n`);
}
writeFileSync(OUT, JSON.stringify(achados, null, 1));
console.log('renders', renders, 'achados', achados.length, 'tempo', ((Date.now() - t0) / 1000).toFixed(0) + 's');
c.fechar();
