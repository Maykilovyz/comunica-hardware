/*
  Comunica — versão light.
  Carregado no fim do index.html e do infantil.html.

  1. Desliga os efeitos visuais que mais pesam em placas pequenas
     (desfoque de fundo e animações longas).
  2. Liga a voz Piper do servidor local (servidor_light.py) sem mexer no
     resto do código: todas as chamadas a speechSynthesis.speak() passam por
     aqui. Se o servidor não tiver o Piper, usa a voz do sistema.
*/
(function () {
  'use strict';

  // ---------- 1. Efeitos visuais ----------
  const estilo = document.createElement('style');
  estilo.id = 'comunica-light';
  estilo.textContent = `
    *, *::before, *::after {
      backdrop-filter: none !important;
      -webkit-backdrop-filter: none !important;
    }
    * { animation-duration: 0.01ms !important; animation-iteration-count: 1 !important; }
  `;
  document.head.appendChild(estilo);

  // ---------- 2. Voz Piper ----------
  if (!('speechSynthesis' in window)) return;

  const sintese = window.speechSynthesis;
  const falarOriginal = sintese.speak.bind(sintese);
  const cancelarOriginal = sintese.cancel.bind(sintese);
  let piperDisponivel = null; // null = ainda não verificado
  let audioAtual = null;
  let pedidoAtual = 0;

  const verificacao = fetch('/api/voz/status', { cache: 'no-store' })
    .then(r => (r.ok ? r.json() : { piper: false }))
    .then(d => { piperDisponivel = Boolean(d && d.piper); })
    .catch(() => { piperDisponivel = false; });

  function pararAudio() {
    if (audioAtual) {
      audioAtual.pause();
      URL.revokeObjectURL(audioAtual.src);
      audioAtual = null;
    }
  }

  async function falarComPiper(fala) {
    const id = ++pedidoAtual;
    const resposta = await fetch('/api/voz', {
      method: 'POST',
      headers: { 'Content-Type': 'application/json' },
      body: JSON.stringify({ texto: fala.text, velocidade: fala.rate || 1 })
    });
    if (!resposta.ok) throw new Error('Piper respondeu ' + resposta.status);
    const blob = await resposta.blob();
    if (id !== pedidoAtual) return; // outra fala começou nesse meio-tempo
    pararAudio();
    audioAtual = new Audio(URL.createObjectURL(blob));
    audioAtual.onended = () => { if (typeof fala.onend === 'function') fala.onend(new Event('end')); };
    if (typeof fala.onstart === 'function') fala.onstart(new Event('start'));
    await audioAtual.play();
  }

  sintese.speak = function (fala) {
    const tentar = () => {
      if (!piperDisponivel || !fala || !fala.text) return falarOriginal(fala);
      falarComPiper(fala).catch(() => falarOriginal(fala));
    };
    if (piperDisponivel === null) verificacao.then(tentar);
    else tentar();
  };

  sintese.cancel = function () {
    pedidoAtual++;
    pararAudio();
    cancelarOriginal();
  };
})();
