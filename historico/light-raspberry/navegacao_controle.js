/*
  Navegacao pelo joystick (controle USB/Bluetooth ou gamepad comum).
  Usado pelo initGamepadControls do index.html e do infantil.html.

  - Um passo por empurrao: o foco anda 1 e so repete se o joystick voltar ao
    centro, ou depois de segurar 500 ms (ai repete a cada 350 ms).
  - Zona morta com histerese: entra em 0,5 e sai em 0,25; diagonal usa o eixo
    dominante (com margem) para nao ficar oscilando.
  - Clique (botoes 0, 10, 11) vale ao soltar. Enquanto estiver apertado e por
    250 ms depois, o movimento fica travado para o clique nao entortar o foco.
  - Segurar o clique por 1 s vale como "voltar" (igual ao botao 1 / B).
  - moverEspacial escolhe o elemento que esta de fato na direcao na tela.
*/
(function () {
  const ENTRAR = 0.5;
  const SAIR = 0.25;
  const MARGEM_DIAGONAL = 1.3;
  const ATRASO_REPETIR_MS = 500;
  const INTERVALO_REPETIR_MS = 350;
  const TRAVA_CLIQUE_MS = 250;
  const SEGURAR_VOLTAR_MS = 1000;
  const BOTOES_CLIQUE = [0, 10, 11];
  const BOTAO_VOLTAR = 1;

  function criar() {
    let direcao = null;
    let bloqueada = false;
    let inicio = 0;
    let ultimoPasso = 0;
    let cliqueDesde = null;
    let voltarDisparado = false;
    let travaAte = 0;
    let voltarAntes = false;

    return function ler(pad, agora) {
      const ev = { mover: null, clicar: false, voltar: false };

      const apertado = BOTOES_CLIQUE.some(i => pad.buttons[i]?.pressed);
      if (apertado) {
        if (cliqueDesde === null) {
          cliqueDesde = agora;
          voltarDisparado = false;
        } else if (!voltarDisparado && agora - cliqueDesde >= SEGURAR_VOLTAR_MS) {
          voltarDisparado = true;
          ev.voltar = true;
        }
        travaAte = agora + TRAVA_CLIQUE_MS;
      } else if (cliqueDesde !== null) {
        if (!voltarDisparado) ev.clicar = true;
        cliqueDesde = null;
        travaAte = agora + TRAVA_CLIQUE_MS;
      }

      const voltarAgora = Boolean(pad.buttons[BOTAO_VOLTAR]?.pressed);
      if (voltarAgora && !voltarAntes) ev.voltar = true;
      voltarAntes = voltarAgora;

      const x = pad.axes[0] || 0;
      const y = pad.axes[1] || 0;
      const ax = Math.abs(x);
      const ay = Math.abs(y);
      let atual = direcao;
      if (direcao) {
        const valor = direcao === 'left' || direcao === 'right' ? ax : ay;
        if (valor < SAIR) atual = null;
      }
      if (!atual) {
        if (ax >= ENTRAR && ax >= ay * MARGEM_DIAGONAL) atual = x > 0 ? 'right' : 'left';
        else if (ay >= ENTRAR && ay >= ax * MARGEM_DIAGONAL) atual = y > 0 ? 'down' : 'up';
      }

      const travado = cliqueDesde !== null || agora < travaAte;
      ev.travado = travado;
      if (atual !== direcao) {
        direcao = atual;
        // Empurrao que comecou durante o clique nao conta ate voltar ao centro.
        bloqueada = Boolean(atual) && travado;
        if (atual && !bloqueada) {
          ev.mover = atual;
          inicio = ultimoPasso = agora;
        }
      } else if (atual && !bloqueada && !travado
        && agora - inicio >= ATRASO_REPETIR_MS
        && agora - ultimoPasso >= INTERVALO_REPETIR_MS) {
        ev.mover = atual;
        ultimoPasso = agora;
      }
      return ev;
    };
  }

  function centro(elemento) {
    const r = elemento.getBoundingClientRect();
    return { x: r.left + r.width / 2, y: r.top + r.height / 2 };
  }

  // Elemento mais proximo na direcao pedida; null se nao houver nada para la.
  function moverEspacial(direcao, alvos) {
    const visiveis = alvos.filter(el => el.offsetParent !== null || el.getClientRects().length);
    const atual = document.activeElement;
    if (!visiveis.includes(atual)) return visiveis[0] || null;

    const origem = centro(atual);
    let melhor = null;
    let melhorPontos = Infinity;
    for (const el of visiveis) {
      if (el === atual) continue;
      const c = centro(el);
      const dx = c.x - origem.x;
      const dy = c.y - origem.y;
      const frente = { right: dx, left: -dx, down: dy, up: -dy }[direcao];
      const lado = direcao === 'left' || direcao === 'right' ? Math.abs(dy) : Math.abs(dx);
      if (frente <= 4) continue;
      // Cone de ~65 graus para a direcao; fora dele so se nao houver opcao.
      const pontos = frente + lado * 2 + (lado > frente * 2 ? 100000 : 0);
      if (pontos < melhorPontos) {
        melhorPontos = pontos;
        melhor = el;
      }
    }
    return melhor;
  }

  // Caixa de confirmacao: esquerda/cima volta, direita/baixo avanca.
  function moverCiclo(direcao, alvos) {
    if (!alvos.length) return null;
    const atual = alvos.indexOf(document.activeElement);
    if (atual < 0) return alvos[0];
    const passo = direcao === 'left' || direcao === 'up' ? -1 : 1;
    return alvos[(atual + passo + alvos.length) % alvos.length];
  }

  /* ---------- Roda de palavras: seletor por angulo (estilo roda de armas) ----------
     Nas telas com teclado circular (.teclado com .tecla), o angulo do joystick
     escolhe direto a tecla daquele lado da roda. Ao soltar, a selecao fica.
     Segurar o empurrao 700 ms passa para a outra argola (dentro <-> fora).
     Segurar o clique 1 s alterna entre a roda e o menu de acoes (falar,
     excluir, ...); no menu o joystick anda pela tela como nas outras telas. */
  const RODA_ENTRAR = 0.45;
  const RODA_SAIR = 0.25;
  const RODA_HISTERESE = 0.2;
  const RODA_TROCAR_ARGOLA_MS = 700;
  const RODA_AMOSTRAS = 3;

  const roda = {
    amostras: [],
    inclinado: false,
    desde: 0,
    trocouArgola: false,
    noMenu: false,
    ultimaTecla: null,
    anel: null,
    indicador: null,
  };

  function visivel(el) {
    return el.offsetParent !== null || el.getClientRects().length > 0;
  }

  function tecladoVisivel() {
    return [...document.querySelectorAll('#app .teclado')].find(t => visivel(t)
      && [...t.querySelectorAll('.tecla')].some(visivel)) || null;
  }

  // Argolas = grupos de teclas pelo elemento pai, da mais interna para a externa.
  function argolas(teclado) {
    const r = teclado.getBoundingClientRect();
    const cx = r.left + r.width / 2;
    const cy = r.top + r.height / 2;
    const grupos = new Map();
    teclado.querySelectorAll('.tecla').forEach(tecla => {
      if (!visivel(tecla) || tecla.disabled) return;
      const c = centro(tecla);
      const item = {
        tecla,
        angulo: Math.atan2(c.y - cy, c.x - cx),
        raio: Math.hypot(c.x - cx, c.y - cy),
        vazia: !(tecla.textContent || tecla.getAttribute('aria-label') || '').trim(),
      };
      if (!grupos.has(tecla.parentElement)) grupos.set(tecla.parentElement, []);
      grupos.get(tecla.parentElement).push(item);
    });
    // Argola escondida ou sem nenhuma palavra nao entra na roda.
    return [...grupos.entries()]
      .filter(([pai, itens]) => {
        const estilo = getComputedStyle(pai);
        const escondida = pai.classList.contains('anel-externo') && !pai.classList.contains('visivel');
        return estilo.visibility !== 'hidden' && !escondida && itens.some(i => !i.vazia);
      })
      .map(([, itens]) => itens)
      .map(itens => ({ itens, raio: itens.reduce((s, i) => s + i.raio, 0) / itens.length }))
      .sort((a, b) => a.raio - b.raio);
  }

  function distanciaAngular(a, b) {
    return Math.abs(Math.atan2(Math.sin(a - b), Math.cos(a - b)));
  }

  function desenharIndicador(teclado, angulo) {
    let linha = roda.indicador;
    if (!linha || !teclado.contains(linha)) {
      linha = document.createElement('div');
      linha.className = 'roda-indicador';
      linha.setAttribute('aria-hidden', 'true');
      linha.style.cssText = 'position:absolute;left:50%;top:50%;width:40%;height:4px;margin-top:-2px;'
        + 'transform-origin:0 50%;border-radius:2px;pointer-events:none;z-index:5;'
        + 'background:linear-gradient(90deg,rgba(255,212,0,0),#ffd400);'
        + 'transition:transform 120ms ease-out,opacity 120ms ease-out;opacity:0;';
      if (getComputedStyle(teclado).position === 'static') teclado.style.position = 'relative';
      teclado.appendChild(linha);
      roda.indicador = linha;
    }
    if (angulo === null) {
      linha.style.opacity = '0';
      return;
    }
    linha.style.opacity = '1';
    linha.style.transform = `rotate(${angulo}rad)`;
  }

  function marcar(tecla) {
    if (!tecla || document.activeElement === tecla) return;
    tecla.tabIndex = 0;
    tecla.focus();
    document.querySelectorAll('.accessibility-focus').forEach(item => item.classList.remove('accessibility-focus'));
    tecla.classList.add('accessibility-focus');
    roda.ultimaTecla = tecla;
  }

  // Chamado a cada quadro pelo initGamepadControls. Devolve true quando a roda
  // cuidou do joystick (ai a pagina nao faz a navegacao comum).
  function passoRoda(pad, agora, ev) {
    const teclado = document.querySelector('.confirm-dialog') ? null : tecladoVisivel();
    if (!teclado) {
      roda.noMenu = false;
      roda.amostras = [];
      roda.inclinado = false;
      return false;
    }
    const focoNaTecla = document.activeElement?.classList?.contains('tecla')
      && teclado.contains(document.activeElement);

    if (ev.voltar) {
      // Na roda, segurar o clique abre/fecha o menu de acoes em vez de sair.
      ev.voltar = false;
      roda.noMenu = !roda.noMenu;
      if (roda.noMenu) {
        const menu = [...document.querySelectorAll('#app .satelite, #app .botao-alfabeto')].filter(visivel);
        const primeiro = menu[0] || null;
        if (primeiro) {
          primeiro.focus();
          document.querySelectorAll('.accessibility-focus').forEach(item => item.classList.remove('accessibility-focus'));
          primeiro.classList.add('accessibility-focus');
        }
        desenharIndicador(teclado, null);
      } else {
        marcar(roda.ultimaTecla && teclado.contains(roda.ultimaTecla) ? roda.ultimaTecla : null);
      }
      return true;
    }
    if (roda.noMenu) {
      if (focoNaTecla) roda.noMenu = false;
      else return false;
    }
    ev.mover = null;

    roda.amostras.push([pad.axes[0] || 0, pad.axes[1] || 0]);
    if (roda.amostras.length > RODA_AMOSTRAS) roda.amostras.shift();
    const x = roda.amostras.reduce((s, a) => s + a[0], 0) / roda.amostras.length;
    const y = roda.amostras.reduce((s, a) => s + a[1], 0) / roda.amostras.length;
    const forca = Math.hypot(x, y);

    if (roda.inclinado ? forca < RODA_SAIR : forca < RODA_ENTRAR) {
      roda.inclinado = false;
      desenharIndicador(teclado, null);
      return true;
    }
    const angulo = Math.atan2(y, x);
    desenharIndicador(teclado, angulo);
    if (ev.travado) return true;

    const lista = argolas(teclado);
    if (!lista.length) return true;
    if (!roda.inclinado) {
      roda.inclinado = true;
      roda.desde = agora;
      roda.trocouArgola = false;
      const ativa = focoNaTecla ? lista.findIndex(g => g.itens.some(i => i.tecla === document.activeElement)) : -1;
      roda.anel = ativa >= 0 ? ativa : 0;
    } else if (!roda.trocouArgola && lista.length > 1 && agora - roda.desde >= RODA_TROCAR_ARGOLA_MS) {
      roda.trocouArgola = true;
      roda.anel = (roda.anel + 1) % lista.length;
    }
    const grupo = lista[Math.min(roda.anel, lista.length - 1)];
    const largura = 2 * Math.PI / grupo.itens.length;
    const atual = grupo.itens.find(i => i.tecla === document.activeElement);
    if (atual && distanciaAngular(atual.angulo, angulo) <= (largura / 2) * (1 + RODA_HISTERESE)) return true;
    let melhor = null;
    grupo.itens.forEach(i => {
      if (!melhor || distanciaAngular(i.angulo, angulo) < distanciaAngular(melhor.angulo, angulo)) melhor = i;
    });
    if (melhor && !melhor.vazia && distanciaAngular(melhor.angulo, angulo) <= largura) marcar(melhor.tecla);
    return true;
  }

  window.NavControle = { criar, moverEspacial, moverCiclo, passoRoda };
})();
