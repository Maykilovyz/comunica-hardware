// Testes de fluxo de ponta a ponta com entradas reais (mouse, teclado, toque, gamepad simulado, varredura).
import { readFileSync, writeFileSync } from 'node:fs';
import { abrirChrome, viewport, navegar, wait, clicarEm, tecla, BASE } from './lib.mjs';
const so = process.argv[2] || '';
const c = await abrirChrome(process.cwd() + '/prof-fluxos', 9380);
await c.cmd('Page.addScriptToEvaluateOnNewDocument', { source: readFileSync('inpage.js', 'utf8') });
await viewport(c, 1300, 1000);
const ev = c.ev;
const res = []; let atual = '';
const ok = (cond, nome, det = '') => { res.push({ teste: atual, nome, ok: Boolean(cond), det: cond ? '' : String(det) }); if (!cond) console.log(`  ✗ [${atual}] ${nome} ${det}`); };
let base;
// about:blank antes: mudar só o #voz=... seria navegação na mesma página (sem recarregar a voz simulada)
async function abrir(q = 'abertura=0', hash = '') { await c.cmd('Page.navigate', { url: 'about:blank' }); await wait(150); await navegar(c, q + hash, 300); base = await ev('__salvar()'); ok(await ev(`location.hash === ${JSON.stringify(hash)}`), 'abriu ' + q + hash); }
const reset = async (js = '') => { await ev(`(() => { __restaurar(${JSON.stringify(base)}); ${js}; render(); return 1; })()`); await wait(60); };
async function centro(sel) {
  return ev(`(() => { const b = [...document.querySelectorAll(${JSON.stringify(sel)})].find(e => __mostrado(e)); if (!b) return null; b.scrollIntoView({ block: 'nearest', inline: 'nearest' }); const r = b.getBoundingClientRect(); return { x: r.left + r.width / 2, y: r.top + r.height / 2 }; })()`);
}
async function clicar(sel, tremor = 3, esperar = 140) { const p = await centro(sel); if (!p) { ok(false, 'achar ' + sel, 'não encontrado/visível'); return false; } await clicarEm(c, p.x, p.y, tremor, 60); await wait(esperar); return true; }
const s = expr => ev(expr);
async function teclaRepetida(key) { // keydown com autoRepeat (tecla segurada)
  const code = { Backspace: 8, Enter: 13, ArrowRight: 39 }[key] || key.toUpperCase().charCodeAt(0);
  await c.cmd('Input.dispatchKeyEvent', { type: key.length === 1 ? 'keyDown' : 'rawKeyDown', key, code: key.length === 1 ? 'Key' + key.toUpperCase() : key, windowsVirtualKeyCode: code, autoRepeat: true, text: key.length === 1 ? key : undefined });
  await c.cmd('Input.dispatchKeyEvent', { type: 'keyUp', key, windowsVirtualKeyCode: code });
}
const testes = {};
const T = (nome, fn) => { testes[nome] = fn; };

T('carrossel', async () => {
  await reset(`S.tela='comunicar'; S.modo='carrossel'; S.frase=[]`);
  const w1 = await s(`document.querySelector('.car-card').dataset.arg`);
  await clicar('.car-card');
  ok(await s(`S.frase.length === 1 && S.frase[0] === ${JSON.stringify(w1)}`), 'cartão do meio entra na frase', await s('JSON.stringify(S.frase)'));
  ok(await s(`__falas.at(-1)?.t === ${JSON.stringify(w1)}`), 'palavra é falada', await s('JSON.stringify(__falas.slice(-2))'));
  const antes = await s(`document.querySelector('.car-card').dataset.arg`);
  await clicar('.car-seta[aria-label="Próxima palavra"]');
  ok(await s(`document.querySelector('.car-card').dataset.arg !== ${JSON.stringify(antes)} && S.frase.length === 1`), 'seta gira sem pôr palavra');
  await clicar('.car-seta[aria-label="Palavra anterior"]');
  ok(await s(`document.querySelector('.car-card').dataset.arg === ${JSON.stringify(antes)}`), 'seta anterior volta');
  const lado = await s(`[...document.querySelectorAll('.car-lado')].find(__mostrado)?.dataset.arg`);
  if (lado) { await clicar('.car-lado'); ok(await s(`S.frase.at(-1) === ${JSON.stringify(lado)} && S.frase.length === 2`), 'cartão do lado entra na frase', await s('JSON.stringify(S.frase)')); }
  await clicar('[data-act="falar"]');
  const txt = await s('textoFrase()');
  ok(await s(`__falas.some(f => f.t === ${JSON.stringify(txt)})`), 'FALAR fala a frase', await s('JSON.stringify(__falas.slice(-2))'));
  ok(await s(`S.exibindo === ${JSON.stringify(txt)} && !!document.querySelector('.c-frase.exibindo')`), 'frase aparece grande para o interlocutor');
  ok(await s(`!!document.querySelector('[data-act="parar"]')`), 'botão vira PARAR durante a fala');
  await wait(2700);
  ok(await s(`!S.exibindo && !document.querySelector('.c-frase.exibindo')`), 'barra volta ao normal depois de falar');
  ok(await s(`S.falada === true && !!document.querySelector('.selo-falado')`), 'selo "falado" aparece');
  await clicar('.car-card');
  ok(await s(`S.frase.length === 1 && !S.falada`), 'próxima palavra começa frase nova', await s('JSON.stringify(S.frase)'));
  await clicar('[data-act="apagar"]');
  ok(await s(`S.frase.length === 0`), 'Apagar palavra tira a última');
  const h = await s('__estado()'); await clicar('[data-act="apagar"]');
  ok(await s(`__estado() === ${h}`), 'Apagar desligado não faz nada com frase vazia');
  // falar sem frase: nada acontece
  const nf = await s('__falas.length'); await clicar('[data-act="falar"]');
  ok(await s(`__falas.length === ${nf} && !S.exibindo`), 'FALAR com frase vazia não fala');
});

T('parar-fala', async () => {
  await abrir('abertura=0', '#voz=lenta');
  await reset(`S.tela='comunicar'; S.frase=['Eu','Quero','Água']`);
  await clicar('[data-act="falar"]');
  ok(await s(`S.falando && !!document.querySelector('[data-act="parar"]')`), 'fala lenta mostra PARAR');
  await clicar('[data-act="parar"]');
  ok(await s(`!S.falando && !S.exibindo`), 'PARAR interrompe e limpa a barra');
  await clicar('[data-act="falar"]'); await wait(2700);
  ok(await s(`S.falando === true`), 'com voz lenta, a barra espera a voz terminar');
  await wait(1800);
  ok(await s(`S.falando === false`), 'barra volta quando a voz lenta termina');
  await abrir();
});

T('limpar-dialogo', async () => {
  await reset(`S.tela='comunicar'; S.frase=['Eu','Quero']`);
  await clicar('[data-act="limpar"]');
  ok(await s(`!!document.querySelector('.dlg') && document.activeElement?.dataset.act === 'dlgNao'`), 'diálogo abre com foco em "Manter"');
  for (let i = 0; i < 5; i++) await tecla(c, 'Tab');
  ok(await s(`!!document.activeElement?.closest('.dlg')`), 'Tab fica preso no diálogo');
  await tecla(c, 'Escape'); await wait(80);
  ok(await s(`!document.querySelector('.dlg') && S.frase.length === 2`), 'Escape fecha e mantém a frase');
  await clicar('[data-act="limpar"]'); await clicar('[data-act="dlgNao"]');
  ok(await s(`!S.dialogo && S.frase.length === 2`), '"Manter frase" mantém');
  await clicar('[data-act="limpar"]'); await clicar('[data-act="dlgSim"]');
  ok(await s(`!S.dialogo && S.frase.length === 0`), '"Limpar frase" limpa');
  // clicar no fundo escuro do diálogo não aciona botões de trás
  await reset(`S.tela='comunicar'; S.frase=['Eu']`); await clicar('[data-act="limpar"]');
  const p = await centro('[data-act="apagar"]');
  if (p) { await clicarEm(c, p.x, p.y, 0, 40); await wait(100); ok(await s(`S.frase.length === 1`), 'botão atrás do diálogo não é acionado', await s('JSON.stringify(S.frase)')); }
});

T('salvar', async () => {
  await reset(`S.tela='comunicar'; S.frase=['Eu','Estou','Feliz']`);
  const n = await s('S.favs.length');
  await clicar('[data-act="salvar"]');
  ok(await s(`S.favs.length === ${n + 1} && S.favs.includes('Eu estou feliz')`), 'frase salva nas favoritas');
  ok(await s(`document.getElementById('aviso').classList.contains('ver')`), 'aviso de salvo aparece');
  await clicar('[data-act="salvar"]');
  ok(await s(`S.favs.length === ${n + 1} && /já está/.test(document.getElementById('aviso').textContent)`), 'não duplica e avisa');
  await reset(`S.tela='favoritos'; S.hist=['comunicar','menu']`);
  await clicar('[data-act="favFalar"]');
  ok(await s(`__falas.length > 0 && !!S.exibindo === false || __falas.length > 0`), 'favorita fala');
  const nf = await s('S.favs.length');
  await clicar('[data-act="favRemover"]');
  ok(await s(`!!document.querySelector('.dlg')`), 'remover pede confirmação');
  await clicar('[data-act="dlgSim"]');
  ok(await s(`S.favs.length === ${nf - 1}`), 'favorita removida');
});

T('roda', async () => {
  await reset(`S.tela='comunicar'; S.modo='roda'; S.frase=[]`);
  const n = await s(`document.querySelectorAll('.roda-tecla').length`);
  ok(n >= 4, 'roda mostra palavras', n);
  ok(await s(`document.querySelector('.roda-centro').getAttribute('aria-disabled') === 'true'`), 'centro desligado na 1ª página sem frase');
  const pag = await s(`document.querySelector('.roda-pag').textContent`);
  const total = Number(pag.split(' de ')[1]);
  ok(pag === '1 de ' + total && total > 1, 'contador de páginas', pag);
  const p1 = await s(`[...document.querySelectorAll('.roda-tecla')].map(b => b.dataset.arg).join()`);
  await clicar('[data-act="rodaMais"]');
  ok(await s(`document.querySelector('.roda-pag').textContent === '2 de ${total}'`), 'Mais palavras vai à página 2');
  ok(await s(`[...document.querySelectorAll('.roda-tecla')].map(b => b.dataset.arg).join() !== ${JSON.stringify(p1)}`), 'página 2 tem outras palavras');
  ok(await s(`document.querySelector('.roda-centro').getAttribute('aria-disabled') !== 'true'`), 'centro ligado fora da 1ª página');
  await clicar('.roda-centro');
  ok(await s(`document.querySelector('.roda-pag').textContent === '1 de ${total}'`), 'centro volta às palavras iniciais');
  for (let i = 0; i < total; i++) await clicar('[data-act="rodaMais"]', 2, 60);
  ok(await s(`document.querySelector('.roda-pag').textContent === '1 de ${total}'`), 'depois da última página volta à primeira', await s(`document.querySelector('.roda-pag').textContent`));
  // todas as palavras de todas as páginas aparecem uma vez
  const todas = await s(`(() => { const out = []; for (let p = 0; p < ${total}; p++) { S.rodaPag = p; render(); out.push(...[...document.querySelectorAll('.roda-tecla')].map(b => b.dataset.arg)); } S.rodaPag = 0; render(); return out; })()`);
  ok(new Set(todas).size === todas.length, 'nenhuma palavra repetida entre as páginas', todas.length + ' vs ' + new Set(todas).size);
  const w = await s(`document.querySelector('.roda-tecla').dataset.arg`);
  await clicar('.roda-tecla');
  ok(await s(`S.frase.at(-1) === ${JSON.stringify(w)}`), 'tecla da roda entra na frase');
  // cada tecla de cada página, por clique real, entra na frase
  const nt = await s(`document.querySelectorAll('.roda-tecla').length`);
  for (let k = 0; k < nt; k++) {
    const arg = await s(`document.querySelectorAll('.roda-tecla')[${k}].dataset.arg`);
    const p = await s(`(() => { const r = document.querySelectorAll('.roda-tecla')[${k}].getBoundingClientRect(); return { x: r.left + r.width / 2, y: r.top + r.height / 2 }; })()`);
    const antes = await s('S.frase.length');
    await clicarEm(c, p.x, p.y, 4, 80); await wait(120);
    ok(await s(`S.frase.length === ${antes + 1} && S.frase.at(-1) === ${JSON.stringify(arg)}`), `tecla ${arg} (clique com tremor) entra`, await s('JSON.stringify(S.frase.slice(-2))'));
  }
});

T('letras', async () => {
  await reset(`S.tela='comunicar'; S.modo='roda'; S.frase=['Eu']`);
  await clicar('[data-act="rodaLetras"]');
  ok(await s(`S.tela === 'letras'`), 'Aa Letras abre o teclado');
  for (const l of 'GAT') await clicar(`[data-act="tecla"][data-arg="${l}"]`, 2, 60);
  ok(await s(`S.digitando === 'GAT'`), 'teclas na tela escrevem', await s('S.digitando'));
  await tecla(c, 'o'); await wait(60);
  ok(await s(`S.digitando === 'GATO'`), 'teclado físico escreve', await s('S.digitando'));
  await teclaRepetida('o'); await wait(60);
  ok(await s(`S.digitando === 'GATO'`), 'tecla segurada não repete', await s('S.digitando'));
  await tecla(c, 'Backspace'); await wait(60);
  ok(await s(`S.digitando === 'GAT'`), 'Backspace apaga uma letra');
  for (let i = 0; i < 6; i++) await tecla(c, 'Backspace');
  await wait(80);
  ok(await s(`S.digitando === '' && S.tela === 'letras'`), 'Backspace a mais não sai da tela', await s('S.tela + " " + S.digitando'));
  await clicar('[data-act="tecla"][data-arg="A"]'); await clicar('[data-act="acento"]');
  ok(await s(`S.digitando === 'Á'`), 'acento troca a última letra', await s('S.digitando'));
  await clicar('[data-act="acento"]'); await clicar('[data-act="acento"]'); await clicar('[data-act="acento"]'); await clicar('[data-act="acento"]');
  ok(await s(`S.digitando === 'A'`), 'acento dá a volta (a á â ã à a)', await s('S.digitando'));
  await ev(`S.digitando = 'X'.repeat(24); render()`); await clicar('[data-act="tecla"][data-arg="B"]');
  ok(await s(`S.digitando.length === 24 && /grande/.test(document.getElementById('aviso').textContent)`), 'limite de 24 letras avisa');
  await ev(`S.digitando = 'BOLA'; render()`);
  await clicar('[data-act="letrasPor"]');
  ok(await s(`S.tela === 'comunicar' && S.frase.at(-1) === 'Bola'`), '"Usar palavra" volta e põe na frase', await s('S.tela + JSON.stringify(S.frase)'));
  await reset(`S.tela='letras'; S.digitando=''; S.hist=['comunicar']`);
  await tecla(c, 'Escape'); await wait(80);
  ok(await s(`S.tela === 'comunicar'`), 'Escape volta');
});

T('prancha', async () => {
  await reset(`S.tela='comunicar'; S.modo='prancha'; S.cat=null; S.frase=[]`);
  const cats = await s(`[...document.querySelectorAll('[data-act="cat"]')].map(b => b.dataset.arg)`);
  ok(cats.length >= 5, 'categorias aparecem', cats.join());
  for (const cat of cats) {
    await reset(`S.tela='comunicar'; S.modo='prancha'; S.cat=null; S.frase=[]`);
    await clicar(`[data-act="cat"][data-arg="${cat}"]`);
    ok(await s(`S.cat === ${JSON.stringify(cat)}`), `abre ${cat}`);
    if (cat === 'fav') { await clicar('[data-act="favFalar"]'); ok(await s('__falas.length > 0 || !!S.exibindo'), 'favorita na prancha fala'); }
    else {
      const n = await s(`document.querySelectorAll('.pr-tile[data-act="add"]').length`);
      ok(n > 0, `${cat} tem palavras`, n);
      const w = await s(`document.querySelector('.pr-tile[data-act="add"]').dataset.arg`);
      await clicar('.pr-tile[data-act="add"]');
      ok(await s(`S.frase.at(-1) === ${JSON.stringify(w)}`), `palavra de ${cat} entra`);
    }
    await clicar('[data-act="catVoltar"]');
    ok(await s(`S.cat === null`), 'volta às categorias');
  }
});

T('rapidas', async () => {
  await reset(`S.tela='comunicar'`);
  const ids = await s(`[...document.querySelectorAll('[data-act="rapida"]')].filter(__mostrado).map(b => b.dataset.arg)`);
  ok(ids.length >= 4, 'frases rápidas visíveis', ids.join());
  for (const id of ids) {
    await reset(`S.tela='comunicar'`);
    await clicar(`[data-act="rapida"][data-arg="${id}"]`);
    const fala = await s(`RAPIDAS.find(r => r.id === ${JSON.stringify(id)}).fala`);
    ok(await s(`__falas.some(f => f.t === ${JSON.stringify(fala)}) && S.exibindo === ${JSON.stringify(fala)}`), `rápida ${id} fala e mostra`);
  }
  await reset(`S.tela='rapidas'; S.hist=['comunicar','menu','ajustes']`);
  ok(await s(`document.querySelectorAll('[data-act="slotEscolher"]').length === RAPIDAS.length - 2`), 'só as trocáveis têm botão (Sim e Não fixos)');
  await clicar('[data-act="slotEscolher"][data-arg="3"]');
  ok(await s(`S.tela === 'rapidaEscolher' && S.slot === 3`), 'abre a escolha do espaço 3');
  const nova = await s(`[...document.querySelectorAll('[data-act="slotTrocar"]')].find(b => b.getAttribute('aria-pressed') !== 'true')?.dataset.arg`);
  await clicar(`[data-act="slotTrocar"][data-arg="${nova}"]`);
  ok(await s(`RAPIDAS[3].id === ${JSON.stringify(nova)} && S.tela === 'rapidas'`), 'troca e volta', await s('RAPIDAS[3].id + " " + S.tela'));
  ok(await s(`new Set(RAPIDAS.map(r => r.id)).size === RAPIDAS.length`), 'sem frases repetidas');
  await ev(`ACOES.slotEscolher('0')`); await wait(50);
  ok(await s(`S.tela === 'rapidas'`), 'Sim (espaço 0) não pode ser trocado');
});

T('personalizar', async () => {
  await reset(`S.tela='personalizar'; S.digitando=''; S.hist=['comunicar','menu']`);
  ok(await s(`document.querySelector('[data-act="pzEscolherCat"]').getAttribute('aria-disabled') === 'true'`), 'Guardar desligado sem palavra');
  for (const l of 'BOLA') await clicar(`[data-act="tecla"][data-arg="${l}"]`, 2, 60);
  await clicar('[data-act="pzEscolherCat"]');
  ok(await s(`S.tela === 'pzCategoria'`), 'escolher categoria');
  const cat = await s(`document.querySelector('[data-act="pzGuardar"]').dataset.arg`);
  await clicar(`[data-act="pzGuardar"][data-arg="${cat}"]`);
  ok(await s(`S.tela === 'personalizar' && S.minhas.some(m => m.label === 'Bola' && m.cat === ${JSON.stringify(cat)}) && CATEGORIAS.find(c => c.id === ${JSON.stringify(cat)}).palavras.includes('Bola')`), 'palavra guardada na categoria', await s('S.tela + JSON.stringify(S.minhas)'));
  // guardar de novo não duplica
  await ev(`S.digitando = 'bola'; render()`); await clicar('[data-act="pzEscolherCat"]'); await clicar(`[data-act="pzGuardar"][data-arg="${cat}"]`);
  ok(await s(`S.minhas.filter(m => m.label === 'Bola').length === 1 && CATEGORIAS.find(c => c.id === ${JSON.stringify(cat)}).palavras.filter(p => p === 'Bola').length === 1`), 'não duplica a palavra');
  await ev(`go('pzLista')`); await wait(60);
  const i = await s(`S.minhas.findIndex(m => m.label === 'Bola')`);
  await clicar(`[data-act="pzRemover"][data-arg="${i}"]`); await clicar('[data-act="dlgSim"]');
  ok(await s(`!S.minhas.some(m => m.label === 'Bola') && !CATEGORIAS.find(c => c.id === ${JSON.stringify(cat)}).palavras.includes('Bola')`), 'remover tira da lista e da prancha');
});

T('desafio', async () => {
  await reset(`S.tela='desafio'; S.desInicial=0; S.des=null; S.hist=['comunicar','menu']`);
  const alvo = await s(`DESAFIOS[S.des.i].alvo`); const est = await s('S.estrelas');
  await clicar(`[data-act="desEscolher"][data-arg="${alvo[0]}"]`);
  ok(await s(`S.des.frase.length === 1`), 'palavra certa entra');
  const errada = await s(`S.des.opcoes.find(w => !DESAFIOS[S.des.i].alvo.includes(w))`);
  await clicar(`[data-act="desEscolher"][data-arg="${errada}"]`);
  ok(await s(`S.des.erros === 1 && S.des.frase.length === 1`), 'palavra errada não entra');
  await clicar(`[data-act="desEscolher"][data-arg="${errada}"]`);
  ok(await s(`!!document.querySelector('.dica-certa')`), 'depois de 2 erros a certa brilha');
  for (const w of alvo.slice(1)) await clicar(`[data-act="desEscolher"][data-arg="${w}"]`);
  ok(await s(`S.des.feito && S.estrelas === ${est + 1}`), 'completar ganha estrela');
  await clicar('[data-act="desOutro"]');
  ok(await s(`!S.des.feito && S.des.frase.length === 0`), 'outro desafio começa');
});

T('ajustes', async () => {
  await reset(`S.tela='ajustes'; S.hist=['comunicar','menu']`);
  const args = await s(`[...document.querySelectorAll('[data-act="set"]')].map(b => b.dataset.arg)`);
  ok(args.length > 10, 'opções de ajuste', args.length);
  for (const a of args) {
    await reset(`S.tela='ajustes'; S.hist=['comunicar','menu']`);
    const [k, v] = a.split(':');
    await clicar(`[data-act="set"][data-arg="${a}"]`, 2, 90);
    const val = await s(`String(S[${JSON.stringify(k)}])`);
    ok(val === v || (v === 'true' && val === 'true') || (Number(v) === Number(val)), `ajuste ${a}`, 'ficou ' + val);
    ok(await s(`S.tela === 'ajustes' && document.querySelector('[data-act="set"][data-arg="${a}"]')?.getAttribute('aria-pressed') === 'true'`), `ajuste ${a} aparece marcado`);
  }
  await ev(`S.varredura = false; render()`);
});

T('debounce', async () => {
  await reset(`S.tela='comunicar'; S.modo='carrossel'; S.frase=[]; S.debounce=1000`);
  await wait(1100);
  const p = await centro('.car-card');
  await clicarEm(c, p.x, p.y, 0, 30); await wait(120); await clicarEm(c, p.x, p.y, 0, 30); await wait(120);
  ok(await s(`S.frase.length === 1`), 'toque repetido em menos de 1 s é ignorado', await s('S.frase.length'));
  await wait(1000); await clicarEm(c, p.x, p.y, 0, 30); await wait(120);
  ok(await s(`S.frase.length === 2`), 'toque depois do tempo funciona', await s('S.frase.length'));
  await ev(`S.debounce = 0`);
});

T('varredura', async () => {
  await reset(`S.tela='comunicar'; S.modo='carrossel'; S.frase=[]; S.varredura=true; S.velocidade=500`);
  await wait(700);
  ok(await s(`!!document.querySelector('.scan-grupo, .scan-item')`), 'varredura destaca sozinha');
  // espera o bloco das palavras e seleciona com Espaço; depois espera um item e seleciona
  let achou = false;
  for (let i = 0; i < 40 && !achou; i++) { await wait(100); achou = await s(`!!document.querySelector('.c-modo.scan-grupo')`); }
  ok(achou, 'bloco "Palavras" é destacado');
  await tecla(c, ' '); await wait(120);
  let item = false;
  for (let i = 0; i < 30 && !item; i++) { await wait(50); item = await s(`!!document.querySelector('.c-modo .scan-item')`); }
  ok(item, 'dentro do bloco, os itens são destacados');
  ok(await s(`!!document.querySelector('.c-modo .car-card.scan-item')`), 'a palavra do meio vem antes das setas', await s(`__desc(document.querySelector('.scan-item'))`));
  const antes = await s('S.frase.length');
  await tecla(c, ' '); await wait(150);
  ok(await s(`S.frase.length === ${antes + 1}`), 'Espaço escolhe a palavra destacada', await s('JSON.stringify(S.frase)'));
  // sai do bloco sozinho depois de 2 voltas
  await reset(`S.tela='comunicar'; S.frase=[]; S.varredura=true; S.velocidade=300`);
  for (let i = 0; i < 40; i++) { await wait(80); if (await s(`!!document.querySelector('.c-edit.scan-grupo, .c-modo.scan-grupo')`)) break; }
  await tecla(c, 'Enter');
  let saiu = false; for (let i = 0; i < 60 && !saiu; i++) { await wait(100); saiu = await s(`V.nivel === 1`); }
  ok(saiu, 'sem escolha, volta aos blocos depois de 2 voltas');
  await ev(`S.varredura = false; reiniciarVarredura()`);
});

T('gamepad', async () => {
  await reset(`S.tela='comunicar'; S.modo='carrossel'; S.frase=[]`);
  await ev(`(() => { window.__pad = { connected: true, id: 'falso', index: 0, buttons: Array.from({ length: 16 }, () => ({ pressed: false, value: 0 })), axes: [0, 0, 0, 0], timestamp: 0, mapping: 'standard' };
    navigator.getGamepads = () => [window.__pad]; window.dispatchEvent(new Event('gamepadconnected')); })()`);
  await wait(100);
  await ev(`__pad.buttons[0].pressed = true`); await wait(80); await ev(`__pad.buttons[0].pressed = false`); await wait(80);
  ok(await s(`app.contains(document.activeElement) && document.activeElement.matches('button')`), 'botão A foca o primeiro botão');
  await ev(`document.querySelector('.car-card').focus()`);
  const f0 = await s(`__desc(document.activeElement)`);
  await ev(`__pad.axes[0] = 1`); await wait(150); await ev(`__pad.axes[0] = 0`); await wait(100);
  const f1 = await s(`__desc(document.activeElement)`);
  ok(f1 !== f0, 'alavanca para a direita move o foco', f0 + ' → ' + f1);
  await ev(`__pad.axes[0] = -1`); await wait(400);
  const f2 = await s(`__desc(document.activeElement)`);
  ok(f2 !== f1, 'segundo passo depois de voltar ao centro', f1 + ' → ' + f2);
  await wait(400); const f3 = await s(`__desc(document.activeElement)`);
  ok(f3 === f2, 'alavanca segurada não continua andando', f2 + ' → ' + f3);
  await ev(`__pad.axes[0] = 0`); await wait(80);
  await ev(`document.querySelector('.car-card').focus()`);
  const n = await s('S.frase.length');
  await ev(`__pad.buttons[0].pressed = true`); await wait(80); await ev(`__pad.buttons[0].pressed = false`); await wait(120);
  ok(await s(`S.frase.length === ${n + 1}`), 'botão A aciona o botão focado');
  await ev(`go('menu')`); await wait(60);
  await ev(`__pad.buttons[1].pressed = true`); await wait(80); await ev(`__pad.buttons[1].pressed = false`); await wait(120);
  ok(await s(`S.tela === 'comunicar'`), 'botão B volta', await s('S.tela'));
});

T('teclado-geral', async () => {
  await reset(`S.tela='comunicar'; S.modo='carrossel'; S.frase=[]`);
  await ev(`document.activeElement?.blur()`);
  await tecla(c, 'Enter'); await wait(80);
  ok(await s(`app.contains(document.activeElement)`), 'Enter sem foco foca o app');
  await ev(`document.querySelector('.car-card').focus()`);
  await tecla(c, 'Enter'); await wait(100);
  ok(await s(`S.frase.length === 1`), 'Enter aciona o botão focado');
  await teclaRepetida('Enter'); await wait(100);
  ok(await s(`S.frase.length === 1`), 'Enter segurado não aciona de novo', await s('S.frase.length'));
  await ev(`go('menu')`); await wait(60); await ev(`go('ajustes')`); await wait(60);
  await tecla(c, 'Escape'); await wait(60);
  ok(await s(`S.tela === 'menu'`), 'Escape volta uma tela');
  await tecla(c, 'Backspace'); await wait(60);
  ok(await s(`S.tela === 'comunicar'`), 'Backspace volta uma tela');
  await tecla(c, 'Escape'); await wait(60);
  ok(await s(`S.tela === 'comunicar'`), 'na tela inicial, Voltar não sai');
  await teclaRepetida('Backspace'); await wait(60);
  ok(await s(`S.tela === 'comunicar'`), 'Backspace segurado não faz nada');
  // setas andam por todos os botões (sem ficar preso)
  for (const tela of ['comunicar', 'menu', 'ajustes', 'personalizar', 'desafio', 'perfil', 'favoritos', 'sobre', 'rapidas']) {
    await reset(`S.tela=${JSON.stringify(tela)}; S.hist = ${tela === 'comunicar' ? '[]' : "['comunicar','menu']"}`);
    const r = await s('__alcance()');
    ok(!r.inalcancaveis.length && !r.presos.length, `setas alcançam tudo em ${tela}`, JSON.stringify(r.inalcancaveis.concat(r.presos.map(p => p.de))).slice(0, 200));
  }
});

T('sugestao', async () => {
  await reset(`S.tela='perfil'; S.hist=['comunicar','menu']`);
  const p = await centro('#sugestao');
  await clicarEm(c, p.x, p.y, 0, 30); await wait(60);
  for (const ch of 'Mais fotos') { await c.cmd('Input.insertText', { text: ch }); }
  await wait(60);
  ok(await s(`S.tela === 'perfil'`), 'digitar no campo não aciona atalhos', await s('S.tela'));
  await tecla(c, 'Escape'); await wait(80);
  ok(await s(`S.tela === 'menu'`), 'Escape no campo volta', await s('S.tela'));
  await ev(`go('perfil')`); await wait(60);
  ok(await s(`document.getElementById('sugestao').value === 'Mais fotos'`), 'rascunho não se perde ao sair', await s(`document.getElementById('sugestao').value`));
  await clicar('[data-act="sugestaoSalvar"]');
  ok(await s(`S.sugestao === 'Mais fotos'`), 'sugestão salva');
});

T('historico', async () => {
  await abrir('abertura=0&abrir=inicio');
  ok(await s(`S.tela === 'inicio'`), 'abre no Início simples');
  await clicar('.ini-com');
  ok(await s(`S.tela === 'comunicar'`), 'Comunicar agora');
  await tecla(c, 'Escape'); await wait(60);
  ok(await s(`S.tela === 'inicio'`), 'Voltar leva ao Início');
  await clicar('[data-act="go"][data-arg="menu"]');
  ok(await s(`S.tela === 'menu'`), 'Menu pelo Início');
  await clicar('[data-act="modo"][data-arg="roda"]');
  ok(await s(`S.tela === 'comunicar' && S.modo === 'roda'`), 'escolher modo no menu');
  await tecla(c, 'Escape'); await wait(60);
  ok(await s(`S.tela === 'inicio'`), 'do modo, Voltar leva ao Início', await s('S.tela + JSON.stringify(S.hist)'));
  await abrir();
});

T('abertura', async () => {
  await c.cmd('Page.navigate', { url: BASE + '?' }); await wait(600);
  ok(await s(`S.tela === 'abertura'`), 'abre na abertura');
  await wait(2600);
  ok(await s(`S.tela === 'comunicar'`), 'entra sozinha', await s('S.tela'));
  await c.cmd('Page.navigate', { url: BASE + '?' }); await wait(500);
  await tecla(c, ' '); await wait(100);
  ok(await s(`S.tela === 'comunicar'`), 'Espaço entra na hora');
  await c.cmd('Page.navigate', { url: BASE + '?' }); await wait(500);
  await clicarEm(c, 650, 500, 2, 60); await wait(120);
  ok(await s(`S.tela === 'comunicar'`), 'toque entra na hora', await s('S.tela'));
  await abrir();
});

T('voz', async () => {
  for (const modo of ['nenhuma', 'quebra', 'erro', 'semvozes']) {
    c.erros.length = 0;
    await abrir('abertura=0', '#voz=' + modo);
    await reset(`S.tela='comunicar'; S.frase=['Eu','Quero']`);
    await clicar('.car-card');
    await clicar('[data-act="falar"]');
    ok(await s(`!!S.exibindo`), `voz ${modo}: a frase aparece mesmo assim`);
    await clicar('[data-act="rapida"][data-arg="sim"]');
    await wait(2700);
    ok(await s(`!S.exibindo && !S.falando`), `voz ${modo}: a barra volta sozinha`);
    const ex = c.erros.filter(e => e.tipo === 'exceção JS');
    ok(!ex.length, `voz ${modo}: sem exceções`, ex.map(e => e.msg).join(' | ').slice(0, 200));
  }
  await abrir();
});

T('url', async () => {
  const casos = ['tela=xyz', 'tela=%3Cimg%20src%3Dx%20onerror%3Dwindow.__xss%3D1%3E', 'modo=foo&abertura=0', 'cat=bar&modo=prancha&tela=comunicar', 'perfil=x&tema=y&tam=z&abertura=0',
    'slot=0&tela=rapidaEscolher', 'slot=abc&tela=rapidaEscolher', 'slot=99&tela=rapidaEscolher', 'des=999&tela=desafio', 'des=-1&tela=desafio', 'des=abc&tela=desafio',
    'frase=,,,&abertura=0', 'frase=%3Cb%3Eoi%3C%2Fb%3E,%22x%22&abertura=0', 'dig=%3Cscript%3Ewindow.__xss%3D1%3C%2Fscript%3E&tela=letras', 'dig=' + 'A'.repeat(100) + '&tela=personalizar',
    'varredura=1&abertura=0', 'figuras=1&abertura=0', 'abrir=foo&abertura=0', 'tela=pzCategoria', 'tela=rapidaEscolher', 'tela=menu', 'abertura=0&frase=' + Array(80).fill('Quero').join(',')];
  for (const q of casos) {
    c.erros.length = 0;
    await c.cmd('Page.navigate', { url: BASE + '?' + q }); await wait(450);
    const r = await s(`({ tela: S.tela, ok: TELAS.includes(S.tela), bts: __botoes().length, perfil: device.dataset.perfil, tema: device.dataset.tema, tam: device.dataset.tam, xss: !!window.__xss, digitando: S.digitando.length, est: estoura() })`);
    const ex = c.erros.filter(e => e.tipo === 'exceção JS');
    ok(!ex.length && r.ok && r.bts > 0 && ['senior', 'junior'].includes(r.perfil) && ['escuro', 'claro'].includes(r.tema) && !r.xss, `endereço ?${q.slice(0, 60)}`, JSON.stringify(r) + ' ' + ex.map(e => e.msg).join('|').slice(0, 160));
  }
  await abrir();
});

T('file', async () => {
  c.erros.length = 0;
  const caminho = decodeURIComponent(new URL('../../index.html', import.meta.url).pathname); // index.html na raiz do repositório
  await c.cmd('Page.navigate', { url: 'file://' + encodeURI(caminho) + '?abertura=0' }); await wait(1500);
  const r = await s(`({ tela: S.tela, bts: __botoes().length, imgs: [...document.images].filter(i => i.complete && i.naturalWidth === 0 && __mostrado(i)).map(i => i.src.split('/').pop()) })`);
  const ex = c.erros.filter(e => e.tipo === 'exceção JS');
  ok(!ex.length && r.bts > 0 && !r.imgs.length, 'abre direto do arquivo (file://)', JSON.stringify(r) + ex.map(e => e.msg).join('|'));
  await abrir();
});

T('sem-fontes', async () => {
  await c.cmd('Network.setBlockedURLs', { urls: ['*fonts.googleapis.com*', '*fonts.gstatic.com*'] });
  c.erros.length = 0;
  await c.cmd('Page.navigate', { url: BASE + '?abertura=0' }); await wait(1500);
  const r = await s(`({ tela: S.tela, bts: __botoes().length, est: (() => { const k = device.style.getPropertyValue('--caber'); return estoura() + '@' + k; })() })`);
  ok(r.bts > 0 && r.est.startsWith('@'), 'sem internet (fontes bloqueadas) o app abre e cabe', JSON.stringify(r));
  for (const tela of ['comunicar', 'menu', 'ajustes', 'personalizar', 'desafio']) {
    await reset(`S.tela=${JSON.stringify(tela)}; S.hist=['comunicar','menu']`);
    ok(await s(`estoura() === ''`), `sem fontes: ${tela} cabe`, await s('estoura()'));
  }
  await c.cmd('Network.setBlockedURLs', { urls: [] });
  await abrir();
});

T('movimento-reduzido', async () => {
  await c.cmd('Emulation.setEmulatedMedia', { features: [{ name: 'prefers-reduced-motion', value: 'reduce' }] });
  await abrir();
  await reset(`S.tela='comunicar'; S.frase=[]`);
  await clicar('.car-card');
  ok(await s(`document.getAnimations().length === 0`), 'sem animações com movimento reduzido', await s(`document.getAnimations().map(a => a.animationName || a.transitionProperty).join()`));
  await c.cmd('Emulation.setEmulatedMedia', { features: [] });
});

T('desempenho', async () => {
  await abrir();
  await c.cmd('Emulation.setCPUThrottlingRate', { rate: 6 }); // aproxima um Raspberry Pi / tablet simples
  const telas = ['comunicar|carrossel', 'comunicar|roda', 'comunicar|prancha', 'menu|', 'ajustes|', 'personalizar|', 'desafio|', 'perfil|'];
  const out = [];
  for (const t of telas) {
    const [tela, modo] = t.split('|');
    const ms = await s(`(() => { S.tela=${JSON.stringify(tela)}; ${modo ? `S.modo=${JSON.stringify(modo)};` : ''} S.hist=['comunicar','menu']; render(); const t0 = performance.now(); for (let i = 0; i < 5; i++) render(); return (performance.now() - t0) / 5; })()`);
    out.push(`${t}: ${ms.toFixed(1)} ms`);
    ok(ms < 100, `render de ${t} rápido (CPU 6× mais lenta)`, ms.toFixed(1) + ' ms');
  }
  console.log('   tempos de render (CPU 6× mais lenta):', out.join(', '));
  // letra 1,3 no celular força a busca do --caber
  const ms2 = await s(`(() => { S.tam='375x667'; S.escala=1.3; S.tela='comunicar'; S.modo='prancha'; render(); const t0 = performance.now(); for (let i = 0; i < 3; i++) render(); const r = (performance.now() - t0) / 3; S.tam='800x480'; S.escala=1; render(); return r; })()`);
  console.log('   render com ajuste de letra (375x667, 1,3×):', ms2.toFixed(1), 'ms');
  ok(ms2 < 250, 'render com ajuste de letra aceitável', ms2.toFixed(1) + ' ms');
  await c.cmd('Emulation.setCPUThrottlingRate', { rate: 1 });
});

T('vazamentos', async () => {
  await abrir();
  const m = async () => Object.fromEntries((await c.cmd('Performance.getMetrics')).metrics.map(x => [x.name, x.value]));
  await c.cmd('Performance.enable');
  await ev(`(() => { for (let i = 0; i < 30; i++) { S.tela = ['comunicar','menu','ajustes','desafio'][i % 4]; render(); } })()`);
  await c.cmd('HeapProfiler.collectGarbage'); const a = await m();
  await ev(`(() => { for (let i = 0; i < 400; i++) { S.tela = ['comunicar','menu','ajustes','desafio','personalizar','perfil'][i % 6]; S.modo = ['carrossel','roda','prancha'][i % 3]; render(); } S.tela='comunicar'; render(); })()`);
  await wait(300); await c.cmd('HeapProfiler.collectGarbage'); const b = await m();
  console.log('   ouvintes', a.JSEventListeners, '→', b.JSEventListeners, '| nós', a.Nodes, '→', b.Nodes, '| heap MB', (a.JSHeapUsedSize / 1e6).toFixed(1), '→', (b.JSHeapUsedSize / 1e6).toFixed(1));
  ok(b.JSEventListeners - a.JSEventListeners < 20, 'ouvintes de evento não acumulam', a.JSEventListeners + ' → ' + b.JSEventListeners);
  ok(b.Nodes - a.Nodes < 3000, 'nós do DOM não acumulam', a.Nodes + ' → ' + b.Nodes);
  ok(b.JSHeapUsedSize - a.JSHeapUsedSize < 8e6, 'memória não cresce', ((b.JSHeapUsedSize - a.JSHeapUsedSize) / 1e6).toFixed(1) + ' MB');
});

await abrir();
for (const [nome, fn] of Object.entries(testes)) {
  if (so && !new RegExp(so).test(nome)) continue;
  atual = nome; c.erros.length = 0;
  try { await fn(); } catch (e) { ok(false, 'EXCEÇÃO NO TESTE', e.message.slice(0, 300)); }
  const ex = c.erros.filter(e => e.tipo === 'exceção JS' || e.tipo === 'console.error');
  if (ex.length && nome !== 'voz' && nome !== 'url') ok(false, 'erros de JS durante o teste', ex.map(e => e.msg).join(' | ').slice(0, 300));
  const f = res.filter(r => r.teste === nome); console.log(`${f.every(r => r.ok) ? '✓' : '✗'} ${nome}: ${f.filter(r => r.ok).length}/${f.length}`);
}
writeFileSync('out/fluxos.json', JSON.stringify(res, null, 1));
console.log(`\nTOTAL: ${res.filter(r => r.ok).length}/${res.length} verificações passaram`);
c.fechar();
