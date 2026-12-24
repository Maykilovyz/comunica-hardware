// Bateria de cliques reais: cada botão visível de cada estado, com mouse trêmulo, toque curto ou toque longo.
// Verifica: o clique chega ao botão certo, o botão faz algo, botão desligado não age, sem erro de JS, sem menu de contexto.
import { readFileSync, writeFileSync } from 'node:fs';
import { abrirChrome, viewport, navegar, wait, clicarEm, tocarEm } from './lib.mjs';
import { ESTADOS } from './estados.mjs';
const [modoEntrada = 'mouse', vpArg = '800x480', porta = '9370', saida = 'out/cliques.json', filtro = '', escala = '1', perfil = 'senior'] = process.argv.slice(2);
const c = await abrirChrome(process.cwd() + '/prof-cl-' + porta, Number(porta));
await c.cmd('Page.addScriptToEvaluateOnNewDocument', { source: readFileSync('inpage.js', 'utf8') });
const [vw, vh] = vpArg === 'livre-667' ? [667, 375] : [1300, 1000];
const tam = vpArg === 'livre-667' ? 'livre' : vpArg;
if (modoEntrada !== 'mouse') await c.cmd('Emulation.setTouchEmulationEnabled', { enabled: true, maxTouchPoints: 5 });
await viewport(c, vw, vh, modoEntrada !== 'mouse' ? { mobile: true } : {});
await navegar(c, 'abertura=0');
const base = await c.ev(`(() => { S.tam = ${JSON.stringify(tam)}; S.escala = ${Number(escala)}; S.perfil = ${JSON.stringify(perfil)}; render(); return __salvar(); })()`);
const achados = []; let total = 0;
const preparar = js => c.ev(`(() => { __restaurar(${JSON.stringify(base)}); ${js} render(); return 1; })()`);
for (const [nome, js] of ESTADOS) {
  if (filtro && !new RegExp(filtro).test(nome)) continue;
  await preparar(js); await wait(60);
  const n = await c.ev(`__botoes(true).length`);
  for (let k = 0; k < n; k++) {
    await preparar(js); await wait(40);
    const info = await c.ev(`(() => { const b = __botoes(true)[${k}]; if (!b) return null; b.scrollIntoView({ block: 'nearest', inline: 'nearest' });
      const r = b.getBoundingClientRect(), D = device.getBoundingClientRect(); const x = r.left + r.width / 2, y = r.top + r.height / 2;
      const topo = document.elementFromPoint(x, y); const coberto = !(topo && (topo === b || b.contains(topo)));
      return { sig: __sig(b), desc: __desc(b), x, y, w: r.width, h: r.height, desligado: b.getAttribute('aria-disabled') === 'true' || b.disabled,
        fora: x < D.left || x > D.right || y < D.top || y > D.bottom, coberto, topo: coberto ? __desc(topo) : '', estado: __estado(), cliques: __cliques, ctx: __ctxmenu }; })()`);
    if (!info) continue;
    total++;
    const reg = (tipo, extra = '') => achados.push({ estado: nome, botao: info.desc, tipo, extra });
    if (info.fora) { reg('centro fora da tela'); continue; }
    if (info.coberto) { reg('coberto por outro elemento', info.topo); continue; }
    if (Math.min(info.w, info.h) < 44) reg('alvo menor que 44px', `${Math.round(info.w)}x${Math.round(info.h)}`);
    // tremor/arrasto de alguns px, como uma mão com espasmo; o soltar fica dentro do botão
    const tremor = Math.max(0, Math.min(5, Math.floor(Math.min(info.w, info.h) / 2) - 6));
    if (modoEntrada === 'mouse') await clicarEm(c, info.x, info.y, tremor, 70);
    else if (modoEntrada === 'toque') await tocarEm(c, info.x, info.y, Math.min(tremor, 3), 90);
    else await tocarEm(c, info.x, info.y, Math.min(tremor, 3), 1100); // toque longo (segura mais de 1 s)
    await wait(140);
    const depois = await c.ev(`({ ultimo: __ultimoClique, cliques: __cliques, estado: __estado(), ctx: __ctxmenu, sel: String(getSelection()).trim().slice(0, 30), lay: (() => { const k = Number(device.style.getPropertyValue('--caber') || 1); const e = estoura(); return e && k > 0.7 ? e + ' @' + k + ' ' + __estouraDetalhe().slice(0, 2).join(' / ') : ''; })() })`);
    // O layout é conferido depois que o botão volta do "afundar" (3 px por ~150 ms): o efeito de toque não é estouro.
    if (depois.lay) { await wait(400); const lay2 = await c.ev(`(() => { const k = Number(device.style.getPropertyValue('--caber') || 1); const e = estoura(); return e && k > 0.7 ? e + ' @' + k + ' ' + __estouraDetalhe().slice(0, 2).join(' / ') : ''; })()`); if (lay2) reg('layout estourou depois do clique', lay2); }
    const nCliques = depois.cliques - info.cliques;
    if (nCliques === 0) reg('clique perdido (nenhum click)');
    else if (depois.ultimo !== info.sig) reg('clique foi para outro lugar', depois.ultimo);
    else if (nCliques > 1) reg('clique duplicado', String(nCliques));
    if (depois.ctx > info.ctx) reg('abriu menu de contexto');
    if (depois.sel) reg('selecionou texto', depois.sel);
    if (info.desligado && depois.estado !== info.estado) {
      const mudou = await c.ev(`document.getElementById('aviso')?.classList.contains('ver') ? 'aviso: ' + document.getElementById('aviso').textContent : 'mudou o estado'`);
      if (!mudou.startsWith('aviso')) reg('botão desligado agiu', mudou);
    }
    if (!info.desligado && depois.estado === info.estado && nCliques) reg('sem efeito visível');
  }
  if (c.erros.length) { achados.push({ estado: nome, tipo: 'ERROS JS', extra: c.erros.splice(0).map(e => e.tipo + ': ' + e.msg).filter(m => !/favicon/.test(m)).join(' | ') }); }
}
const filtrados = achados.filter(a => !(a.tipo === 'ERROS JS' && !a.extra));
writeFileSync(saida, JSON.stringify({ modoEntrada, vpArg, total, achados: filtrados }, null, 1));
const cont = {}; filtrados.forEach(a => { cont[a.tipo] = (cont[a.tipo] || 0) + 1; });
console.log(`${modoEntrada} ${vpArg}: ${total} botões testados`, cont);
c.fechar();
