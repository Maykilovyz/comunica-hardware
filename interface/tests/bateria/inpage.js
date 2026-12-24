// Injetado antes do app (Page.addScriptToEvaluateOnNewDocument).
(() => {
  // ---- Voz simulada: registra o que seria falado ----
  window.__falas = [];
  const modoVoz = (location.hash.match(/voz=(\w+)/) || [])[1] || 'ok';
  if (modoVoz === 'nenhuma') {
    try { delete window.speechSynthesis; delete window.SpeechSynthesisUtterance; } catch (e) {}
    try { Object.defineProperty(window, 'speechSynthesis', { get: undefined, configurable: true }); } catch (e) {}
  } else {
    // Fila de falas como no navegador: cancel() interrompe e avisa a fala cortada com um "erro" atrasado.
    const ativas = new Set();
    const fake = {
      get speaking() { return ativas.size > 0; }, pending: false, paused: false, onvoiceschanged: null,
      getVoices: () => modoVoz === 'semvozes' ? [] : [{ lang: 'pt-BR', name: 'Falsa PT', default: true, localService: true, voiceURI: 'falsa' }],
      speak(u) {
        if (modoVoz === 'quebra') throw new Error('voz quebrada (simulado)');
        window.__falas.push({ t: u.text, v: u.volume ?? 1 });
        const item = { u, timer: setTimeout(() => { ativas.delete(item); if (modoVoz === 'erro') u.onerror?.({ error: 'synthesis-failed' }); else u.onend?.({}); }, modoVoz === 'lenta' ? 4000 : 30) };
        ativas.add(item);
      },
      cancel() { for (const it of ativas) { clearTimeout(it.timer); setTimeout(() => it.u.onerror?.({ error: 'interrupted' }), 60); } ativas.clear(); },
      pause() {}, resume() {}, addEventListener() {}, removeEventListener() {}
    };
    try { Object.defineProperty(window, 'speechSynthesis', { value: fake, configurable: true, writable: true }); } catch (e) {}
    window.SpeechSynthesisUtterance = function (t) { this.text = t; this.lang = ''; this.rate = 1; this.volume = 1; this.voice = null; this.onend = null; this.onerror = null; };
  }
  // ---- Registro de cliques (antes de qualquer outro ouvinte) ----
  window.__sig = b => b ? `${b.dataset.act || ''}|${b.dataset.arg ?? ''}|${b.className}` : '';
  window.__ultimoClique = null; window.__cliques = 0;
  document.addEventListener('click', e => {
    const b = e.target.closest?.('button');
    window.__ultimoClique = b ? __sig(b) : 'fora:' + (e.target.tagName || '') + '.' + (e.target.className || '');
    window.__cliques++;
  }, true);
  window.__ctxmenu = 0;
  document.addEventListener('contextmenu', () => { window.__ctxmenu++; }, true);

  // ---- Auditoria ----
  const cs = el => getComputedStyle(el);
  window.__desc = el => {
    if (!el || !el.tagName) return String(el);
    const t = (el.getAttribute('aria-label') || el.innerText || el.textContent || el.getAttribute('alt') || '').replace(/\s+/g, ' ').trim().slice(0, 38);
    const cls = typeof el.className === 'string' && el.className.trim() ? '.' + el.className.trim().split(/\s+/).slice(0, 3).join('.') : '';
    const act = el.dataset?.act ? `[${el.dataset.act}${el.dataset.arg != null ? '=' + el.dataset.arg : ''}]` : '';
    return `${el.tagName.toLowerCase()}${cls}${act}${t ? ` "${t}"` : ''}`;
  };
  const srOnly = el => { for (let e = el; e && e.tagName !== 'BODY'; e = e.parentElement) { const s = cs(e); if ((s.clipPath || '').startsWith('inset(50%')) return true; if (e.classList.contains('sr')) return true; } return false; };
  window.__mostrado = el => {
    if (!el.getClientRects().length) return false;
    for (let e = el; e && e !== document.documentElement; e = e.parentElement) { const s = cs(e); if (s.display === 'none' || s.visibility === 'hidden' || s.opacity === '0') return false; }
    return !srOnly(el);
  };
  const clipAnc = el => { const l = []; for (let e = el.parentElement; e && e.tagName !== 'BODY'; e = e.parentElement) { const s = cs(e); if (s.overflowX !== 'visible' || s.overflowY !== 'visible') l.push(e); if (e.id === 'device') break; } return l; };
  const rolavel = e => { const s = cs(e); return /(auto|scroll)/.test(s.overflowX + ' ' + s.overflowY); };
  const inter = (a, b) => Math.max(0, Math.min(a.right, b.right) - Math.max(a.left, b.left)) * Math.max(0, Math.min(a.bottom, b.bottom) - Math.max(a.top, b.top));
  const area = r => r.width * r.height;
  const encolher = (r, fx, fy) => { const dx = r.width * fx, dy = r.height * fy; return { left: r.left + dx, right: r.right - dx, top: r.top + dy, bottom: r.bottom - dy, width: r.width - 2 * dx, height: r.height - 2 * dy }; };
  const visivelEm = (el, r) => { // parte visível do retângulo, depois dos recortes dos ancestrais
    let v = { left: r.left, top: r.top, right: r.right, bottom: r.bottom };
    for (const c of clipAnc(el)) { const q = c.getBoundingClientRect(); v = { left: Math.max(v.left, q.left), top: Math.max(v.top, q.top), right: Math.min(v.right, q.right), bottom: Math.min(v.bottom, q.bottom) }; }
    v.width = Math.max(0, v.right - v.left); v.height = Math.max(0, v.bottom - v.top); return v;
  };
  const parseCor = s => {
    let m = s.match(/^rgba?\(([^)]+)\)/);
    if (m) { const p = m[1].split(/[\s,\/]+/).filter(Boolean).map(Number); return [p[0], p[1], p[2], p[3] ?? 1]; }
    m = s.match(/^color\(srgb ([^)]+)\)/);
    if (m) { const p = m[1].split(/[\s\/]+/).filter(Boolean).map(Number); return [p[0] * 255, p[1] * 255, p[2] * 255, p[3] ?? 1]; }
    return null;
  };
  const nomeAcessivel = b => {
    if (b.getAttribute('aria-labelledby')) return b.getAttribute('aria-labelledby').split(/\s+/).map(id => document.getElementById(id)?.textContent || '').join(' ').trim();
    if (b.getAttribute('aria-label')) return b.getAttribute('aria-label').trim();
    const cl = b.cloneNode(true); cl.querySelectorAll('[aria-hidden="true"]').forEach(e => e.remove());
    const alts = [...cl.querySelectorAll('img[alt]')].map(i => i.alt).join(' ');
    return (cl.textContent + ' ' + alts).replace(/\s+/g, ' ').trim();
  };
  const semAc = t => t.normalize('NFD').replace(/[̀-ͯ]/g, '').toLowerCase().replace(/[^\w ]+/g, ' ').replace(/\s+/g, ' ').trim();

  window.__botoes = (todos = false) => {
    const app = document.getElementById('app'); const raiz = app.querySelector('.dlg') || app;
    return [...raiz.querySelectorAll('button')].filter(b => __mostrado(b) && (todos || b.getAttribute('aria-disabled') !== 'true'));
  };

  window.__auditar = () => {
    const app = document.getElementById('app'), dev = document.getElementById('device');
    const D = dev.getBoundingClientRect();
    const dlg = app.querySelector('.dlg'); const raiz = dlg || app;
    const out = []; const add = (cat, msg, el) => out.push({ cat, msg, alvo: el ? __desc(el) : '' });
    const dims = (q, c) => ['esq', 'dir', 'cima', 'baixo'].map((n, i) => { const v = [c.left - q.left, q.right - c.right, c.top - q.top, q.bottom - c.bottom][i]; return v > 1 ? `${n} ${Math.round(v)}px` : ''; }).filter(Boolean).join(', ');

    // 1) textos quebrados
    const txt = raiz.innerText;
    const mm = txt.match(/undefined|NaN|\[object|\bnull\b|\$\{|&amp;|&lt;|&gt;|&quot;/);
    if (mm) add('texto-quebrado', `"${txt.slice(Math.max(0, mm.index - 25), mm.index + 25).replace(/\s+/g, ' ')}"`);
    for (const el of app.querySelectorAll('[aria-label],[alt],[data-nome],[title]')) for (const a of ['aria-label', 'alt', 'data-nome', 'title']) { const v = el.getAttribute(a); if (v && /undefined|NaN|\[object|\bnull\b|\$\{/.test(v)) add('texto-quebrado', `${a}="${v}"`, el); }

    // 2) elementos cortados ou fora da tela
    for (const el of raiz.querySelectorAll('*')) {
      if (!__mostrado(el)) continue;
      const r = el.getBoundingClientRect(); if (r.width < 1 || r.height < 1) continue;
      const c = clipAnc(el)[0];
      const cr = c ? c.getBoundingClientRect() : D;
      if (r.left < cr.left - 1.5 || r.right > cr.right + 1.5 || r.top < cr.top - 1.5 || r.bottom > cr.bottom + 1.5) {
        if (c && rolavel(c)) continue;
        add('cortado', `passa de ${c ? __desc(c) : 'tela'}: ${dims(r, cr)}`, el);
      }
    }
    // 3) conteúdo escondido por overflow (rolável com conteúdo a mais = só informação)
    for (const el of raiz.querySelectorAll('*')) {
      if (!__mostrado(el)) continue;
      const s = cs(el); if (s.overflowX === 'visible' && s.overflowY === 'visible') continue;
      const exH = el.scrollWidth - el.clientWidth, exV = el.scrollHeight - el.clientHeight;
      if (exH <= 1 && exV <= Math.max(3, parseFloat(s.fontSize) * 0.3)) continue;
      if (rolavel(el)) add('rola', `conteúdo rola (${exH > 1 ? 'horizontal ' + exH + 'px ' : ''}${exV > 2 ? 'vertical ' + exV + 'px' : ''})`, el);
      else if (el.innerText.trim() && (exH > 1 || exV > Math.max(3, parseFloat(s.fontSize) * 0.3))) add('conteudo-escondido', `overflow esconde ${exH > 1 ? exH + 'px na largura ' : ''}${exV > 2 ? exV + 'px na altura' : ''}`, el);
    }
    // 4) textos: corte, vazamento da caixa, sobreposição, tamanho
    const linhas = [];
    const tw = document.createTreeWalker(raiz, NodeFilter.SHOW_TEXT, { acceptNode: n => n.nodeValue.trim() ? 1 : 2 });
    for (let n; (n = tw.nextNode());) {
      const p = n.parentElement; if (!p || !__mostrado(p) || p.closest('script,style,textarea')) continue;
      const rg = document.createRange(); rg.selectNodeContents(n);
      const rects = [...rg.getClientRects()].filter(q => q.width > 0.5 && q.height > 0.5);
      if (!rects.length) continue;
      const s = cs(p), fs = parseFloat(s.fontSize), tol = Math.max(2, fs * 0.28);
      const clip = [p, ...clipAnc(p)].find(e => { const z = cs(e); return z.overflowX !== 'visible' || z.overflowY !== 'visible'; });
      const caixa = p.closest('button, .chip, .slot, .stat, .sobretitulo, .estrelas');
      const t30 = n.nodeValue.trim().slice(0, 30);
      for (const q of rects) {
        if (clip && !rolavel(clip)) { const cr = clip.getBoundingClientRect(); if (q.left < cr.left - 1.5 || q.right > cr.right + 1.5 || q.top < cr.top - tol || q.bottom > cr.bottom + tol) { add('texto-cortado', `"${t30}" passa de ${__desc(clip)}: ${dims(q, cr)}`, p); break; } }
        if (caixa && caixa !== clip) { const br = caixa.getBoundingClientRect(); if (q.left < br.left - 1.5 || q.right > br.right + 1.5 || q.top < br.top - tol || q.bottom > br.bottom + tol) { add('texto-vaza', `"${t30}" vaza de ${__desc(caixa)}: ${dims(q, br)}`, p); break; } }
      }
      if (fs < 11) add('letra-pequena', `${fs.toFixed(1)}px: "${t30}"`, p);
      else if (fs < 13) add('letra-pequena-aviso', `${fs.toFixed(1)}px: "${t30}"`, p);
      linhas.push({ n, p, rects: rects.map(q => encolher(visivelEm(p, q), 0.02, 0.22)).filter(q => q.width > 0.5 && q.height > 0.5), full: rects.map(q => encolher(q, 0.02, 0.22)), t30, fs, w: s.fontWeight });
    }
    for (let i = 0; i < linhas.length; i++) for (let j = i + 1; j < linhas.length; j++) {
      const a = linhas[i], b = linhas[j]; if (a.p === b.p) continue;
      for (const qa of a.rects) for (const qb of b.rects) if (inter(qa, qb) > 0.18 * Math.min(area(qa), area(qb))) { add('texto-sobreposto', `"${a.t30}" × "${b.t30}"`, a.p); qa.left = 1e9; }
    }
    // 5) figuras sobre textos e sobre botões alheios
    const figs = [...raiz.querySelectorAll('img, svg')].filter(f => !f.parentElement.closest('svg') && __mostrado(f)).map(f => ({ f, r: encolher(visivelEm(f, f.getBoundingClientRect()), 0.18, 0.18) })).filter(x => x.r.width > 6 && x.r.height > 6);
    for (const { f, r } of figs) {
      for (const l of linhas) for (const q of l.rects) if (inter(q, r) > 0.15 * area(q)) { add('figura-sobre-texto', `${__desc(f)} cobre "${l.t30}"`, f); q.left = 1e9; }
    }
    // 6) botões
    const bts = [...raiz.querySelectorAll('button')].filter(__mostrado);
    const ativos = bts.filter(b => b.getAttribute('aria-disabled') !== 'true');
    for (const b of bts) {
      const r = b.getBoundingClientRect();
      if (r.width < 44 || r.height < 44) add('alvo-pequeno', `${Math.round(r.width)}×${Math.round(r.height)}px`, b);
      if (!nomeAcessivel(b)) add('sem-nome', 'botão sem nome acessível', b);
      const al = b.getAttribute('aria-label');
      if (al) { const vis = semAc((b.innerText || '').split('\n')[0] || ''); if (vis && vis.length > 1 && !semAc(al).includes(vis)) add('rotulo-diferente', `visível "${vis}" não está no nome "${al}"`, b); }
      if (b.querySelector('button, a, input, textarea, select')) add('aninhado', 'controle dentro de botão', b);
      for (const { f, r: fr } of figs) if (!b.contains(f) && !f.closest('button') && inter(fr, r) > 0.08 * area(r)) add('figura-sobre-botao', `${__desc(f)} cobre o botão`, b);
    }
    for (let i = 0; i < bts.length; i++) for (let j = i + 1; j < bts.length; j++) {
      const a = visivelEm(bts[i], bts[i].getBoundingClientRect()), b = visivelEm(bts[j], bts[j].getBoundingClientRect());
      if (a.width <= 0 || a.height <= 0 || b.width <= 0 || b.height <= 0) continue; // rolado para fora da vista
      const ia = inter(a, b);
      if (ia > 4) add('botoes-sobrepostos', `${Math.round(ia)}px² com ${__desc(bts[j])}`, bts[i]);
      else {
        const gx = Math.max(a.left, b.left) - Math.min(a.right, b.right), gy = Math.max(a.top, b.top) - Math.min(a.bottom, b.bottom);
        const gap = gx > 0 && gy > 0 ? Math.hypot(gx, gy) : Math.max(gx, gy);
        if (gap >= 0 && gap < 4 && (gx < 0 || gy < 0)) add('botoes-colados', `${gap.toFixed(1)}px de ${__desc(bts[j])}`, bts[i]);
      }
    }
    for (const b of ativos) { // partes do botão cobertas por outra coisa
      const r = b.getBoundingClientRect(), v = visivelEm(b, r);
      if (v.width * v.height < 0.6 * area(r)) continue; // parcialmente rolado: não dá para julgar
      let falhas = [];
      for (const fx of [0.2, 0.5, 0.8]) for (const fy of [0.2, 0.5, 0.8]) {
        const x = r.left + r.width * fx, y = r.top + r.height * fy;
        if (x < v.left || x > v.right || y < v.top || y > v.bottom || x < 0 || y < 0 || x >= innerWidth || y >= innerHeight) continue;
        const e = document.elementFromPoint(x, y);
        if (!e || !(e === b || b.contains(e))) falhas.push(e ? __desc(e) : 'nada');
      }
      if (falhas.length) add('botao-coberto', `${falhas.length}/9 pontos caem em ${falhas[0]}`, b);
    }
    if (dlg) { const a = document.activeElement; if (!dlg.contains(a)) add('foco-dialogo', 'foco fora do diálogo aberto', a); }
    // 7) imagens, ids, estrutura
    for (const im of app.querySelectorAll('img')) {
      if (!im.hasAttribute('alt')) add('img-sem-alt', 'img sem atributo alt', im);
      if (__mostrado(im) && (!im.complete || !im.naturalWidth)) add('img-quebrada', `não carregou: ${im.getAttribute('src')}`, im);
    }
    const ids = [...document.querySelectorAll('[id]')].map(e => e.id); const dup = ids.filter((x, i) => ids.indexOf(x) !== i);
    if (dup.length) add('id-duplicado', [...new Set(dup)].join(', '));
    if (!dlg) { const h1 = [...app.querySelectorAll('h1')].length; if (h1 !== 1) add('titulos', `${h1} h1 na tela`); }
    for (const e of app.querySelectorAll('[aria-hidden="true"]')) if (e.querySelector('button, [tabindex]:not([tabindex="-1"]), a[href], input, textarea')) add('aria-hidden-focavel', 'aria-hidden contém controle', e);
    for (const e of app.querySelectorAll('[aria-labelledby]')) for (const id of e.getAttribute('aria-labelledby').split(/\s+/)) if (!document.getElementById(id)) add('aria-quebrado', `aria-labelledby aponta para #${id} inexistente`, e);
    // 8) dados de contraste (o Node mede os fundos na captura quando há imagem/transparência)
    const contraste = [];
    for (const l of linhas) {
      const p = l.p; if (p.closest('[aria-disabled="true"]')) continue;
      const s = cs(p); const fg = parseCor(s.color); if (!fg) continue;
      let alfa = fg[3], amostra = false, camadas = [];
      for (let e = p; e; e = e.parentElement) {
        const z = cs(e); const op = parseFloat(z.opacity); if (op < 1) { alfa *= op; amostra = true; }
        if (z.backgroundImage !== 'none' && !amostra) { amostra = true; }
        const bg = parseCor(z.backgroundColor);
        if (bg && bg[3] > 0) { camadas.push(bg); if (bg[3] >= 0.999) break; }
        if (e.tagName === 'HTML') camadas.push([255, 255, 255, 1]);
      }
      let fundo = null;
      if (!amostra && camadas.length) { fundo = camadas[camadas.length - 1].slice(0, 3); for (let k = camadas.length - 2; k >= 0; k--) { const c = camadas[k]; fundo = fundo.map((v, i) => c[i] * c[3] + v * (1 - c[3])); } }
      const q = l.full[0]; const vq = visivelEm(p, q);
      const vis = Math.max(0, Math.min(vq.right, innerWidth) - Math.max(vq.left, 0)) * Math.max(0, Math.min(vq.bottom, innerHeight) - Math.max(vq.top, 0));
      if (vis < 0.9 * area(q)) continue;
      contraste.push({ texto: l.t30, alvo: __desc(p), fg: fg.slice(0, 3), alfa, fundo, ret: [q.left, q.top, q.right, q.bottom], fs: l.fs, peso: Number(l.w) || 400 });
    }
    return { problemas: out, contraste, D: [D.left, D.top, D.width, D.height], sx: scrollX, sy: scrollY, nBotoes: bts.length, caber: dev.style.getPropertyValue('--caber') || '1', motivo: (typeof estoura === 'function' ? (() => { const k0 = dev.style.getPropertyValue('--caber'); dev.style.setProperty('--caber', '1'); const m = estoura(); dev.style.setProperty('--caber', k0); return m; })() : '') };
  };

  // ---- Alcance pelo joystick/setas (usa o mover() do app) ----
  window.__alcance = () => {
    const app = document.getElementById('app'); const raiz = app.querySelector('.dlg') || app;
    const alvos = [...raiz.querySelectorAll('button')].filter(usavel);
    if (!alvos.length) return { n: 0, inalcancaveis: [], presos: [] };
    const idx = new Map(alvos.map((e, i) => [e, i])); const viz = alvos.map(() => []);
    const ler = S.lerDestaque; S.lerDestaque = false;
    const tops = new Map([...raiz.querySelectorAll('*')].filter(e => e.scrollHeight > e.clientHeight).map(e => [e, e.scrollTop]));
    for (let i = 0; i < alvos.length; i++) for (const d of ['up', 'down', 'left', 'right']) {
      alvos[i].focus({ preventScroll: true }); mover(d); const j = idx.get(document.activeElement); if (j != null && j !== i) viz[i].push(j);
      tops.forEach((t, e) => { e.scrollTop = t; });
    }
    S.lerDestaque = ler; document.activeElement?.blur?.();
    const alc = s => { const v = new Set([s]), q = [s]; while (q.length) { const u = q.shift(); for (const w of viz[u]) if (!v.has(w)) { v.add(w); q.push(w); } } return v; };
    const r0 = alc(0);
    const presos = [];
    for (let i = 0; i < alvos.length; i++) { const r = alc(i); if (r.size < alvos.length) presos.push({ de: __desc(alvos[i]), faltam: alvos.filter((_, k) => !r.has(k)).map(__desc).slice(0, 3) }); }
    return { n: alvos.length, inalcancaveis: alvos.filter((_, i) => !r0.has(i)).map(__desc), presos };
  };
  // ---- Cobertura da varredura ----
  window.__varreduraCobre = () => {
    const app = document.getElementById('app'); const raiz = app.querySelector('.dlg') || app;
    const todos = [...raiz.querySelectorAll('button')].filter(usavel);
    const gs = grupos(); const vistos = gs.flatMap(g => g.itens); const cob = new Set(vistos);
    const nums = [...raiz.querySelectorAll('[data-scan]')].filter(visivel).map(e => e.dataset.scan);
    return { fora: todos.filter(b => !cob.has(b)).map(__desc), repetidos: vistos.filter((b, i) => vistos.indexOf(b) !== i).map(__desc),
      numerosRepetidos: [...new Set(nums.filter((x, i) => nums.indexOf(x) !== i))], grupos: gs.map(g => `${__desc(g.el)} (${g.itens.length})`) };
  };
  // ---- Estado para salvar/restaurar entre cliques ----
  window.__salvar = () => JSON.stringify({ S: Object.fromEntries(Object.entries(S).filter(([k]) => k !== 'dialogo')), RAPIDAS, cats: CATEGORIAS.map(c => c.palavras.slice()) });
  window.__restaurar = s => {
    const o = JSON.parse(s); try { pararFala(); } catch (e) {}
    Object.keys(o.S).forEach(k => { S[k] = o.S[k]; }); S.dialogo = null; S.foco = {};
    RAPIDAS.splice(0, RAPIDAS.length, ...o.RAPIDAS); CATEGORIAS.forEach((c, i) => { c.palavras = o.cats[i]; });
    clearTimeout(avisoTimer); document.getElementById('aviso')?.classList.remove('ver');
    document.activeElement?.blur?.(); render();
  };
  const hash = t => { let h = 0; for (let i = 0; i < t.length; i++) h = (h * 31 + t.charCodeAt(i)) | 0; return h; };
  window.__estado = () => hash(JSON.stringify([Object.fromEntries(Object.entries(S).filter(([k]) => !['foco', 'dialogo'].includes(k))), S.dialogo?.titulo || '', RAPIDAS.map(r => r.id), CATEGORIAS.map(c => c.palavras.length),
    window.__falas.length, document.getElementById('aviso')?.className + document.getElementById('aviso')?.textContent, document.getElementById('app').innerHTML]));
})();
// Detalhe do que faz o estoura() do app disparar (para depurar).
window.__estouraDetalhe = () => {
  const D = device.getBoundingClientRect(); const raiz = document.querySelector('#app .dlg') || document.getElementById('app'); const out = [];
  const bts = [...raiz.querySelectorAll('button')].filter(b => b.getClientRects().length); const rs = bts.map(b => typeof parteVisivel === 'function' ? parteVisivel(b) : b.getBoundingClientRect());
  for (let i = 0; i < bts.length; i++) {
    const r = rs[i], b = bts[i];
    if (b.scrollWidth > b.clientWidth + 2 || b.scrollHeight > b.clientHeight + 3) out.push(`texto: ${__desc(b)} scroll ${b.scrollWidth}x${b.scrollHeight} > ${b.clientWidth}x${b.clientHeight}`);
    { const t = b.querySelector('.txt'); if (t) { const tr = t.getBoundingClientRect(), br = b.getBoundingClientRect(); if (tr.width > 1 && (tr.left < br.left - 1 || tr.right > br.right + 1)) out.push(`texto (dos lados): ${__desc(b)} ${Math.round(tr.width)} > ${Math.round(br.width)}`); } }
    if (r.right - r.left <= 0 || r.bottom - r.top <= 0) continue;
    { const b0 = b.getBoundingClientRect(); if (b0.width < 43.5 || b0.height < 43.5) out.push(`alvo: ${__desc(b)} ${Math.round(b0.width)}x${Math.round(b0.height)}`); }
    if ((r.left < D.left - 1 || r.right > D.right + 1 || r.top < D.top - 1 || r.bottom > D.bottom + 1) && !rola(b)) out.push('fora: ' + __desc(b) + ` [${Math.round(r.left - D.left)},${Math.round(r.top - D.top)} ${Math.round(r.right - r.left)}x${Math.round(r.bottom - r.top)}]`);
    for (let j = i + 1; j < bts.length; j++) { const q = rs[j]; if (Math.min(r.right, q.right) - Math.max(r.left, q.left) > 2 && Math.min(r.bottom, q.bottom) - Math.max(r.top, q.top) > 2) out.push('sobrepostos: ' + __desc(b) + ' × ' + __desc(bts[j])); }
  }
  for (const el of raiz.querySelectorAll(AREAS_FIXAS)) if (el.scrollHeight > el.clientHeight + 3 || el.scrollWidth > el.clientWidth + 3) out.push(`area: ${__desc(el).slice(0, 40)} scroll ${el.scrollWidth}x${el.scrollHeight} > ${el.clientWidth}x${el.clientHeight}`);
  return out.slice(0, 6);
};
