/*
  Roda de Palavras - controle via cabo USB (Web Serial)
  -----------------------------------------------------
  Lê as linhas "J,x,y,sw" do ESP32-C3 e entrega como se fosse um
  gamepad em navigator.getGamepads(). O código do site que já lê
  o gamepad continua igual.

  Uso no site:
    <button id="btnConectarControle">Conectar controle</button>
    <script src="controle_serial.js"></script>

  Funciona só no Chrome ou no Edge, em https://, localhost ou arquivo local.
*/
(function () {
  // O clique do joystick (SW) vira os botões 10 (L3) e 11 (R3) do gamepad.
  // O site já aceita esses botões como "selecionar".
  const INDICES_BOTAO_SW = [10, 11];
  const TOTAL_BOTOES = 12;

  const botoes = Array.from({ length: TOTAL_BOTOES }, () => ({ pressed: false, touched: false, value: 0 }));
  const padSerial = {
    id: 'Roda de Palavras (USB Serial)',
    index: 0,
    connected: false,
    mapping: '',
    timestamp: 0,
    axes: [0, 0, 0, 0],
    buttons: botoes,
  };

  const getGamepadsOriginal = navigator.getGamepads ? navigator.getGamepads.bind(navigator) : () => [];
  navigator.getGamepads = function () {
    const reais = Array.from(getGamepadsOriginal()).filter(Boolean);
    return padSerial.connected ? [padSerial, ...reais] : reais;
  };

  function processarLinha(linha) {
    const partes = linha.trim().split(',');
    if (partes.length !== 4 || partes[0] !== 'J') return;
    const x = parseInt(partes[1], 10) / 1000;
    const y = parseInt(partes[2], 10) / 1000;
    const sw = partes[3] === '1';
    if (Number.isNaN(x) || Number.isNaN(y)) return;

    padSerial.axes[0] = x;
    padSerial.axes[1] = y;
    INDICES_BOTAO_SW.forEach(i => {
      botoes[i].pressed = sw;
      botoes[i].touched = sw;
      botoes[i].value = sw ? 1 : 0;
    });
    padSerial.timestamp = performance.now();
  }

  async function conectar() {
    if (!('serial' in navigator)) {
      alert('Este navegador não tem Web Serial. Use o Chrome ou o Edge.');
      return;
    }
    let porta;
    try {
      porta = await navigator.serial.requestPort();
      await porta.open({ baudRate: 115200 });
      // Evita que o ESP32-C3 reinicie ao abrir a porta
      await porta.setSignals({ dataTerminalReady: true, requestToSend: false });
    } catch (e) {
      alert('Não foi possível abrir a porta: ' + e.message +
            '\nFeche o Monitor Serial do VS Code e tente de novo.');
      return;
    }

    padSerial.connected = true;
    window.dispatchEvent(Object.assign(new Event('gamepadconnected'), { gamepad: padSerial }));
    window.dispatchEvent(new CustomEvent('controleserial', { detail: 'conectado' }));

    const leitor = porta.readable.pipeThrough(new TextDecoderStream()).getReader();
    let resto = '';
    try {
      while (true) {
        const { value, done } = await leitor.read();
        if (done) break;
        resto += value;
        const linhas = resto.split('\n');
        resto = linhas.pop();
        linhas.forEach(processarLinha);
      }
    } catch (e) {
      // cabo desconectado ou placa reiniciada
    } finally {
      padSerial.connected = false;
      padSerial.axes[0] = padSerial.axes[1] = 0;
      INDICES_BOTAO_SW.forEach(i => { botoes[i].pressed = false; });
      window.dispatchEvent(Object.assign(new Event('gamepaddisconnected'), { gamepad: padSerial }));
      window.dispatchEvent(new CustomEvent('controleserial', { detail: 'desconectado' }));
      try { leitor.releaseLock(); await porta.close(); } catch (e) {}
    }
  }

  window.conectarControleSerial = conectar;
  function ligarBotao() {
    const btn = document.getElementById('btnConectarControle');
    if (btn) btn.addEventListener('click', conectar);
  }
  if (document.readyState === 'loading') {
    document.addEventListener('DOMContentLoaded', ligarBotao);
  } else {
    ligarBotao();
  }
})();
