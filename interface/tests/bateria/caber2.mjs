// Ajuste automático da letra: para cada tela, estado, letra e perfil, mostra a letra final (--caber), o motivo e o tamanho das teclas da roda.
// Espera 2 quadros depois de cada render, como no app real (o ResizeObserver atualiza a escala da tela e reajusta antes de pintar).
// Uso: BASE=... PORTA=... node caber2.mjs [VPS-json]
import { readFileSync } from 'node:fs';
import { abrirChrome, viewport, navegar } from './lib.mjs';
import { ESTADOS } from './estados.mjs';
const porta = Number(process.env.PORTA || 9363);
const c = await abrirChrome(process.cwd() + '/prof-caber2-' + porta, porta);
await c.cmd('Page.addScriptToEvaluateOnNewDocument', { source: readFileSync('inpage.js', 'utf8') });
const linhas = [];
const VPS = process.argv[2] ? JSON.parse(process.argv[2]) : [[[1300, 1000], ['800x480', '1024x600', '375x667']], [[360, 740], ['livre']], [[667, 375], ['livre']], [[1920, 1080], ['livre']], [[320, 568], ['livre']]];
const quadros = () => c.ev('new Promise(r => requestAnimationFrame(() => requestAnimationFrame(r)))');
for (const [vp, tams] of VPS) {
  await viewport(c, ...vp); await navegar(c, 'abertura=0'); const base = await c.ev('__salvar()');
  for (const tam of tams) for (const escala of [1, 1.15, 1.3]) for (const perfil of ['senior', 'junior']) {
    const res = [];
    for (const [nome, js] of ESTADOS) {
      await c.ev(`(() => { __restaurar(${JSON.stringify(base)}); Object.assign(S, ${JSON.stringify({ tam, perfil, escala })}); ${js} render(); return 1; })()`);
      await quadros();
      const v = await c.ev(`(() => { const k = device.style.getPropertyValue('--caber') || '1'; device.classList.add('medindo'); device.style.setProperty('--caber', '1'); const mot = estoura(); device.style.setProperty('--caber', k); const fim = estoura(); device.classList.remove('medindo');
        const ks = [...document.querySelectorAll('.roda-tecla')].map(b => b.getBoundingClientRect()); const menor = ks.length ? Math.min(...ks.map(r => Math.min(r.width, r.height))).toFixed(1) : '';
        const peq = [...(document.querySelector('#app .dlg') || document.getElementById('app')).querySelectorAll('button')].filter(b => b.getClientRects().length && (typeof parteVisivel !== 'function' || (r => r.right - r.left > 0 && r.bottom - r.top > 0)(parteVisivel(b)))).map(b => [b, b.getBoundingClientRect()]).filter(([b, r]) => r.width < 43.5 || r.height < 43.5).map(([b, r]) => __desc(b).slice(0, 28) + ' ' + Math.round(r.width) + 'x' + Math.round(r.height));
        return k + (mot ? '(' + mot + ')' : '') + (menor ? '[tecla ' + menor + ']' : '') + (peq.length ? '{<44: ' + peq.length + ' ex ' + peq[0] + '}' : '') + (fim ? ' !!' + fim + ':' + __estouraDetalhe().slice(0, 1).join('') : ''); })()`);
      if (v !== '1') res.push(`${nome}=${v}`);
    }
    linhas.push(`${tam === 'livre' ? 'livre ' + vp.join('x') : tam} letra ${escala} ${perfil}: ${res.join('  ') || 'tudo cabe'}`);
  }
}
console.log(linhas.join('\n'));
if (c.erros.length) console.log('ERROS', c.erros.filter(e => !/favicon/.test(e.msg)).slice(0, 5));
c.fechar();
