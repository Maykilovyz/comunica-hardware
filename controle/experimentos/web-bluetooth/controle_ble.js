/*
  Roda de Palavras - controle por Web Bluetooth (direto no navegador)
  -------------------------------------------------------------------
  Não precisa parear no sistema. O navegador conecta direto na placa.
  O script faz o site enxergar o controle como um gamepad em
  navigator.getGamepads(), então o código de gamepad do site não muda.
  O SW (clique do analógico) aparece como os botões 10 (L3) e 11 (R3) do
  padrão de gamepad. O site já aceita o botão 10 como "selecionar".

  Uso no site (colocar ANTES do script do site):
    <button id="btnConectarControle">Conectar controle</button>
    <script src="controle_ble.js"></script>

  Eventos opcionais na window:
    'controleble'  -> detail: 'conectado' | 'desconectado' | 'reconectando'

  Funciona no Chrome/Edge, em https:// ou localhost. No Linux o Chrome pode
  exigir ativar chrome://flags/#enable-experimental-web-platform-features.
*/
(function () {
  const SERVICE_UUID = '6e400001-b5a3-f393-e0a9-e50e24dcca9e';
  const CHAR_UUID = '6e400002-b5a3-f393-e0a9-e50e24dcca9e';
  const INDICES_BOTAO_SW = [10, 11];  // L3 e R3 (clique do analógico)
  const TOTAL_BOTOES = 12;

  const botoes = Array.from({ length: TOTAL_BOTOES }, () => ({ pressed: false, touched: false, value: 0 }));
  const pad = {
    id: 'Roda de Palavras (Bluetooth)',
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
    return pad.connected ? [pad, ...reais] : reais;
  };

  function aviso(estado) {
    window.dispatchEvent(new CustomEvent('controleble', { detail: estado }));
  }

  function aoReceber(evento) {
    const v = evento.target.value;
    if (v.byteLength < 5) return;
    const sw = v.getUint8(4) === 1;
    pad.axes[0] = v.getInt16(0, true) / 1000;
    pad.axes[1] = v.getInt16(2, true) / 1000;
    INDICES_BOTAO_SW.forEach(i => {
      botoes[i].pressed = sw;
      botoes[i].touched = sw;
      botoes[i].value = sw ? 1 : 0;
    });
    pad.timestamp = performance.now();
  }

  async function abrirConexao(dispositivo) {
    const servidor = await dispositivo.gatt.connect();
    const servico = await servidor.getPrimaryService(SERVICE_UUID);
    const caracteristica = await servico.getCharacteristic(CHAR_UUID);
    caracteristica.addEventListener('characteristicvaluechanged', aoReceber);
    await caracteristica.startNotifications();
    pad.connected = true;
    window.dispatchEvent(Object.assign(new Event('gamepadconnected'), { gamepad: pad }));
    aviso('conectado');
  }

  async function reconectar(dispositivo) {
    aviso('reconectando');
    for (let tentativa = 0; tentativa < 20 && !pad.connected; tentativa++) {
      try {
        await abrirConexao(dispositivo);
        return;
      } catch (e) {
        await new Promise(r => setTimeout(r, 1500));
      }
    }
    aviso('desconectado');
  }

  async function conectar() {
    if (!('bluetooth' in navigator)) {
      alert('Este navegador não tem Web Bluetooth. Use o Chrome ou o Edge.');
      return;
    }
    let dispositivo;
    try {
      dispositivo = await navigator.bluetooth.requestDevice({ filters: [{ services: [SERVICE_UUID] }] });
      dispositivo.addEventListener('gattserverdisconnected', () => {
        pad.connected = false;
        window.dispatchEvent(Object.assign(new Event('gamepaddisconnected'), { gamepad: pad }));
        pad.axes[0] = pad.axes[1] = 0;
        INDICES_BOTAO_SW.forEach(i => { botoes[i].pressed = false; });
        reconectar(dispositivo);
      });
      await abrirConexao(dispositivo);
    } catch (e) {
      if (e.name !== 'NotFoundError') alert('Não foi possível conectar: ' + e.message);
    }
  }

  window.conectarControleBle = conectar;
  function ligarBotao() {
    const btn = document.getElementById('btnConectarControle');
    if (btn) btn.addEventListener('click', conectar);
  }
  if (document.readyState === 'loading') document.addEventListener('DOMContentLoaded', ligarBotao);
  else ligarBotao();
})();
