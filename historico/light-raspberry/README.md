# Comunica light para Raspberry Pi (guardado)

> **Esta versão está guardada.** O Comunica light de agora é o do console SF3000, em [`app-light/`](../../app-light/). Esta aqui continua completa e pode ser retomada se o projeto voltar para um mini computador.

Versão do Comunica para rodar num mini computador (Raspberry Pi), sem internet.
Os dois perfis continuam: Sênior (`index.html`) e Júnior (`infantil.html`).

## O que mudou em relação ao main

| Item | Antes | Light |
|---|---|---|
| Rastreamento ocular (MediaPipe + webcam) | incluído | **removido** (`mediapipe/`, `ocular-tracking.js`, `ocular-controls.css`, `eye-control.js`) |
| Tamanho do projeto (sem `.git`) | 77 MB | **9 MB** (sem contar a voz) |
| Imagens | PNG de até 1920 px e 2,7 MB | máx. 384 px (mascote e fundos 768–1254 px); de 58 MB para 4,3 MB |
| Efeitos visuais | desfoque de fundo e animações | desligados pelo `light.js` (pesam na GPU da placa) |
| Voz | voz do navegador (no Raspberry sai robótica) | **Piper offline**, voz `pt_BR-faber-medium`; se o Piper faltar, volta para a voz do navegador |
| Gemini | `server.js` (Node) + chave + internet | **IA local opcional** (llama.cpp ou outro servidor compatível com a API da OpenAI), no próprio aparelho ou numa placa separada. Sem ela, o teclado usa as sugestões prontas |
| Servidores | `server.js` (Node) + `servidor_controle.py` | **um só**: `servidor_light.py` (site + joystick + voz + IA) |

Arquivos novos: `light.js`, `servidor_light.py`.
O `light.js` não muda a lógica do app: ele só intercepta `speechSynthesis` para
mandar a fala ao Piper, e acrescenta um CSS que desliga os efeitos.

## Rodar no computador (teste)

```bash
python3 -m venv .venv
.venv/bin/pip install piper-tts
mkdir -p vozes && cd vozes
curl -LO https://huggingface.co/rhasspy/piper-voices/resolve/main/pt/pt_BR/faber/medium/pt_BR-faber-medium.onnx
curl -LO https://huggingface.co/rhasspy/piper-voices/resolve/main/pt/pt_BR/faber/medium/pt_BR-faber-medium.onnx.json
cd ..
.venv/bin/python servidor_light.py
```

Abra http://localhost:8000 (Sênior) ou http://localhost:8000/infantil.html (Júnior).
A pasta `vozes/` fica fora do git (cerca de 63 MB).

## Raspberry Pi (Raspberry Pi OS com área de trabalho, 64 bits)

1. Copie a pasta do projeto para `/home/pi/comunica` e faça os passos acima.
2. Usuário no grupo do joystick: `sudo usermod -aG dialout pi` (reinicie).
3. Abra o app em tela cheia ao ligar, por exemplo em `~/.config/autostart/comunica.desktop`:

   ```ini
   [Desktop Entry]
   Type=Application
   Name=Comunica
   Exec=sh -c "cd /home/pi/comunica && .venv/bin/python servidor_light.py & sleep 3 && chromium-browser --kiosk --noerrdialogs --autoplay-policy=no-user-gesture-required http://localhost:8000"
   ```

Opções do servidor: `--host 0.0.0.0` (abre para a rede local; sem senha, use só
em rede confiável), `--sem-controle` (sem joystick), `--voz caminho.onnx`,
`--llm URL`. A porta também pode vir da variável `PORT`.

## IA local (opcional)

O site continua chamando `/api/gemini`; o `servidor_light.py` traduz o pedido
para um servidor local compatível com a API da OpenAI e devolve no formato do
Gemini. Exemplo com llama.cpp:

```bash
llama-server -m modelo.gguf --host 0.0.0.0 --port 8080
python3 servidor_light.py --llm http://IP-DA-PLACA:8080
```

Para uma placa só, um modelo pequeno (ex.: Qwen2.5 1.5B Instruct, quantizado em
Q4) é o limite razoável num Raspberry Pi 5 de 8 GB. Para respostas mais rápidas,
rode o modelo numa segunda placa ou num mini PC e aponte `--llm` para ela.
Nenhum desses números foi medido ainda: testar na placa antes de comprar várias.

## O que foi testado (01/12/2026, no computador)

- Os dois perfis abrem as 11 telas sem imagem quebrada, também em tela de celular (375 px).
- A fala sai pelo Piper (0,14 s por frase neste computador; na placa será mais lento).
- `/api/gemini` foi testado com um servidor falso que imita o llama.cpp.
- Não testado ainda: Raspberry Pi de verdade, joystick ESP32 e um modelo de IA real.
- Já faltava no main: `assets/imagens/imagens-outrastelas.png` (fundo do carrossel e do teclado no Júnior).

## Mais detalhes

- [Hardware recomendado](docs/HARDWARE.md) · [Componentes comparados](docs/COMPONENTES-COMPARATIVO.md) · [Outras placas](docs/PLACAS-ALTERNATIVAS.md)
- [Simulação de Raspberry Pi](docs/SIMULACAO-RASPBERRY.md) · [Como deixar mais leve](docs/ESTUDO-LEVEZA.md) · [Joystick](docs/CONTROLE-JOYSTICK.md) · [Gemini](docs/CONFIGURAR-GEMINI.md)

## Origem

Cópia adaptada do [JOGO-COMUNICA](https://github.com/claradeaquinno/JOGO-COMUNICA), de claradeaquinno, Felipe Braga e Tayssa Beatriz.

## Direitos de uso

O app original é da equipe do [JOGO-COMUNICA](https://github.com/claradeaquinno/JOGO-COMUNICA). As minhas adaptações têm todos os direitos reservados. Veja [Direitos de uso](../../README.md#direitos-de-uso) no README principal.
