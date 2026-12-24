// Teste do macaco: milhares de ações aleatórias (cliques trêmulos, toques, teclas, ajustes, esperas)
// e, depois de cada uma, verifica invariantes do app. Guarda os últimos passos para reproduzir.
import { readFileSync, writeFileSync } from 'node:fs';
import { abrirChrome, viewport, navegar, wait, clicarEm, tocarEm, tecla } from './lib.mjs';
const [N = '1500', semente = '7', porta = '9390'] = process.argv.slice(2);
let seed = Number(semente); const rnd = () => ((seed = (seed * 1103515245 + 12345) % 2147483648) / 2147483648);
const pega = l => l[Math.floor(rnd() * l.length)];
const c = await abrirChrome(process.cwd() + '/prof-macaco-' + porta, Number(porta));
await c.cmd('Page.addScriptToEvaluateOnNewDocument', { source: readFileSync('inpage.js', 'utf8') });
await c.cmd('Emulation.setTouchEmulationEnabled', { enabled: true, maxTouchPoints: 5 });
await viewport(c, 1300, 1000);
await navegar(c, '');
const passos = [], falhas = new Map();
const INV = `(() => { const p = [];
  if (!TELAS.includes(S.tela)) p.push('tela inválida: ' + S.tela);
  if (!Array.isArray(S.frase) || !S.frase.every(w => typeof w === 'string' && w.trim())) p.push('frase inválida: ' + JSON.stringify(S.frase));
  if (!Array.isArray(S.hist) || !S.hist.every(t => TELAS.includes(t))) p.push('histórico inválido: ' + JSON.stringify(S.hist));
  if (S.hist.length > 12) p.push('histórico crescendo: ' + S.hist.length + ' ' + S.hist.slice(-6).join('>'));
  if (S.tela !== 'abertura' && !__botoes().filter(usavel).length) p.push('nenhum botão usável na tela ' + S.tela);
  if (!!S.dialogo !== !!document.querySelector('#app .dlg')) p.push('diálogo dessincronizado');
  const k = Number(device.style.getPropertyValue('--caber') || 1); if (!(k >= 0.7 && k <= 1)) p.push('caber fora do limite: ' + k);
  const ids = [...document.querySelectorAll('[id]')].map(e => e.id); const dup = ids.filter((x, i) => ids.indexOf(x) !== i); if (dup.length) p.push('id repetido: ' + dup[0]);
  if (S.digitando.length > 24) p.push('palavra com mais de 24 letras');
  if (RAPIDAS[0].id !== 'sim' || RAPIDAS[1].id !== 'nao') p.push('Sim/Não foram trocados');
  if (new Set(RAPIDAS.map(r => r.id)).size !== RAPIDAS.length) p.push('frase rápida repetida');
  if (new Set(S.favs).size !== S.favs.length) p.push('favorita repetida');
  if (new Set(S.minhas.map(m => semAcento(m.label))).size !== S.minhas.length) p.push('palavra minha repetida');
  if (S.tela === 'desafio' && S.des && !DESAFIOS[S.des.i]) p.push('desafio inválido');
  if (document.activeElement && document.activeElement !== document.body && !document.activeElement.isConnected) p.push('foco em elemento removido');
  if (S.falando && !S.exibindo) p.push('falando sem exibir');
  const est = estoura(); if (est && k > 0.7) p.push('layout estourado (' + est + ') em ' + S.tela + ' ' + S.tam + ' letra ' + S.escala + ' caber ' + k);
  if (S.tela === 'comunicar' && S.modo === 'roda') { const pag = document.querySelector('.roda-pag')?.textContent || ''; const [a, b] = pag.split(' de ').map(Number); if (!(a >= 1 && a <= b)) p.push('página da roda inválida: ' + pag); }
  if (S.tela === 'comunicar' && S.modo === 'carrossel') { const pos = document.querySelector('.car-pos')?.textContent || ''; const [a, b] = pos.split(' de ').map(Number); if (!(a >= 1 && a <= b)) p.push('posição do carrossel inválida: ' + pos); }
  return p; })()`;
for (let i = 0; i < Number(N); i++) {
  const r = rnd(); let acao = '';
  try {
    if (r < 0.5) {
      const alvos = await c.ev(`__botoes().filter(usavel).map((b, i) => { const q = b.getBoundingClientRect(); return { i, d: __desc(b).slice(0, 50), x: q.left + q.width / 2, y: q.top + q.height / 2, w: q.width, h: q.height }; }).filter(a => a.x > 0 && a.y > 0 && a.x < innerWidth && a.y < innerHeight)`);
      if (alvos.length) { const a = pega(alvos); const tr = Math.min(4, Math.max(0, Math.floor(Math.min(a.w, a.h) / 2) - 6)); acao = 'clique ' + a.d; await clicarEm(c, a.x + (rnd() - .5) * a.w * .5, a.y + (rnd() - .5) * a.h * .5, tr, 30 + rnd() * 150); }
    } else if (r < 0.62) {
      const alvos = await c.ev(`__botoes().filter(usavel).map(b => { const q = b.getBoundingClientRect(); return { d: __desc(b).slice(0, 50), x: q.left + q.width / 2, y: q.top + q.height / 2 }; }).filter(a => a.x > 0 && a.y > 0 && a.x < innerWidth && a.y < innerHeight)`);
      if (alvos.length) { const a = pega(alvos); const longo = rnd() < 0.25; acao = (longo ? 'toque longo ' : 'toque ') + a.d; await tocarEm(c, a.x, a.y, 2, longo ? 900 : 80); }
    } else if (r < 0.8) {
      const k = pega(['ArrowUp', 'ArrowDown', 'ArrowLeft', 'ArrowRight', 'ArrowRight', 'ArrowDown', 'Enter', 'Enter', ' ', 'Escape', 'Backspace', 'a', 'e', 'o', 'b', 'z', 'c', 'Tab']);
      acao = 'tecla ' + k; await tecla(c, k);
    } else if (r < 0.85) {
      const D = await c.ev(`(() => { const r = device.getBoundingClientRect(); return [r.left, r.top, r.width, r.height]; })()`);
      const x = D[0] + rnd() * D[2], y = D[1] + rnd() * D[3]; acao = `clique solto ${Math.round(x)},${Math.round(y)}`; await clicarEm(c, x, y, 3, 60);
    } else if (r < 0.91) {
      const mud = pega([`S.escala=${pega([1, 1.15, 1.3])}`, `S.perfil='${pega(['senior', 'junior'])}'`, `S.tema='${pega(['escuro', 'claro'])}'`, `S.tam='${pega(['800x480', '1024x600', '375x667', 'livre'])}'`, `S.modo='${pega(['carrossel', 'roda', 'prancha'])}'`]);
      acao = 'ajuste ' + mud; await c.ev(`${mud}; render()`);
    } else if (r < 0.93) {
      const vp = pega([[1300, 1000], [667, 375], [360, 740], [1024, 600], [800, 480]]); acao = 'janela ' + vp.join('x'); await viewport(c, ...vp);
    } else if (r < 0.95) {
      acao = 'varredura ' + (await c.ev(`(() => { S.varredura = !S.varredura; S.velocidade = 600; render(); return S.varredura; })()`));
    } else {
      const ms = Math.floor(200 + rnd() * 2600); acao = 'espera ' + ms; await wait(ms);
    }
    await wait(60);
    const p = await c.ev(INV);
    const erros = c.erros.splice(0).filter(e => !/favicon/.test(e.msg) && !(e.tipo === 'console.warning' && /Voz/.test(e.msg)));
    passos.push(`${i}: ${acao}`);
    for (const f of [...p, ...erros.map(e => e.tipo + ': ' + e.msg.slice(0, 160))]) {
      const chave = f.replace(/\d+(\.\d+)?/g, 'N').slice(0, 90);
      if (!falhas.has(chave)) { falhas.set(chave, { primeira: i, vezes: 0, msg: f, ultimos: passos.slice(-12) }); console.log(`  ✗ passo ${i}: ${f}\n     após: ${passos.slice(-4).join(' | ')}`); }
      falhas.get(chave).vezes++;
    }
  } catch (e) { const chave = 'EXC ' + e.message.slice(0, 60); if (!falhas.has(chave)) { falhas.set(chave, { primeira: i, vezes: 0, msg: e.message.slice(0, 300), ultimos: passos.slice(-12) }); console.log('  ✗ exceção no passo', i, e.message.slice(0, 200)); } falhas.get(chave).vezes++; await wait(300); }
}
await c.ev(`S.varredura = false; render()`).catch(() => {});
writeFileSync(`out/macaco-${semente}.json`, JSON.stringify([...falhas.values()], null, 1));
console.log(`macaco semente ${semente}: ${N} passos, ${falhas.size} tipos de falha`);
c.fechar();
