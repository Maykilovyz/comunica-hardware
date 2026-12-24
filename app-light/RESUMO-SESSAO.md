# Contexto do projeto — Comunica light em mini computador

> **Para quem recebe este arquivo (pessoa ou assistente de IA):** este é o resumo
> de uma sessão anterior de trabalho, escrito para continuar o projeto sem precisar
> do histórico. Leia tudo antes de agir. Os dados valem até **05/12/2026**.
> Responda em português do Brasil.

## 1. O projeto em uma frase

O **Comunica** é um app web de Comunicação Alternativa e Aumentativa (CAA),
criado pela equipe da Clara (claradeaquinno, Felipe Braga e Tayssa Beatriz).
O objetivo deste trabalho é uma **versão light**, que rode **offline e localmente
num mini computador barato** (Raspberry Pi ou similar), com tela de toque,
som e joystick.

## 2. Onde está tudo

| O quê | Onde |
|---|---|
| **Código da versão light (fonte principal)** | **https://github.com/Maykilovyz/comunica-light-testes**, público, ramo `versao-light` (padrão) |
| Repositório original da Clara | `github.com/claradeaquinno/JOGO-COMUNICA`, **fora do ar (404)** desde o fim de novembro de 2026 |
| Clone local do original | `/home/mayke/Documentos/git/JOGO-COMUNICA` (ramo `main`, último commit em 28/10/2026) |
| Cópia de trabalho da sessão anterior | `JOGO-COMUNICA-copia`, numa pasta temporária do app Claude, que **pode já não existir**. Use o GitHub. |

**Estado do git no fim da sessão:**
- No GitHub está o commit `500e228` ("Versão light do Comunica para mini computador").
- Os relatórios abaixo foram escritos **depois** desse commit. Se não estiverem no
  GitHub, peça os arquivos a quem enviou este resumo:
  `HARDWARE.md`, `SIMULACAO-RASPBERRY.md`, `PLACAS-ALTERNATIVAS.md`,
  `COMPONENTES-COMPARATIVO.md` e `RESUMO-SESSAO.md`.

## 3. Decisões já tomadas (não reabrir sem motivo)

1. **Sem rastreamento ocular** (MediaPipe e webcam): era a parte mais pesada.
2. **Os dois perfis ficam:** Sênior (`index.html`) e Júnior, a versão criança (`infantil.html`).
3. **Voz:** Piper offline, voz `pt_BR-faber-medium`. A `pt_BR-edresson-low`
   foi testada e descartada: não foi mais rápida e não reconhece o til (`̃`).
4. **IA:** local e opcional, no lugar do Gemini. Pode rodar no mesmo aparelho ou
   numa placa separada, com llama.cpp ou outro servidor compatível com a API da
   OpenAI. Sem ela, o app usa as sugestões prontas.
5. **Repositório de testes público**, com o aval da equipe. Não tem licença;
   a escolha é da Clara e da equipe.

## 4. Como a versão light funciona

- **Removidos:** `mediapipe/`, `ocular-tracking.js`, `ocular-controls.css` e `eye-control.js`.
- **Imagens:** reduzidas de 58 MB para 4,3 MB (máximo de 384 px; mascote e
  fundos até 1254 px). O projeto caiu de 77 MB para 9 MB.
- **`light.js`** (carregado no fim dos dois HTML):
  - desliga o `backdrop-filter` e as animações;
  - intercepta `speechSynthesis.speak()` e `cancel()` e manda a fala para
    `/api/voz`; se o Piper não estiver disponível, usa a voz do navegador.
- **`servidor_light.py`** (Python, sem Node): reaproveita o `servidor_controle.py`
  e serve:
  - o site estático, bloqueando arquivos que começam com ponto, como `.git`;
  - `/controle`: joystick ESP32-C3 por Server-Sent Events;
  - `GET /api/voz/status` e `POST /api/voz` (`{texto, velocidade}`, devolve um WAV do Piper);
  - `GET /api/gemini/status` e `POST /api/gemini`: traduz o formato do Gemini para
    `/v1/chat/completions` (OpenAI) e devolve a resposta no formato do Gemini.
- **Opções do servidor:** `--http` (ou a variável `PORT`; padrão 8000), `--host`,
  `--porta` (porta serial), `--voz` (ou `COMUNICA_VOZ`), `--llm URL` (ou
  `COMUNICA_LLM`) e `--sem-controle`.
- **Instalação:** passo a passo em `VERSAO-LIGHT.md` (venv, `pip install piper-tts`,
  baixar a voz do Hugging Face `rhasspy/piper-voices` e o arquivo de início
  automático em tela cheia no Raspberry). A pasta `vozes/` fica fora do git.

**Rodar para testar:**
```bash
git clone https://github.com/Maykilovyz/comunica-light-testes.git
cd comunica-light-testes
python3 -m venv .venv && .venv/bin/pip install piper-tts
mkdir -p vozes && cd vozes
curl -LO https://huggingface.co/rhasspy/piper-voices/resolve/main/pt/pt_BR/faber/medium/pt_BR-faber-medium.onnx
curl -LO https://huggingface.co/rhasspy/piper-voices/resolve/main/pt/pt_BR/faber/medium/pt_BR-faber-medium.onnx.json
cd .. && .venv/bin/python servidor_light.py --sem-controle
# Abra http://localhost:8000 (Sênior) ou /infantil.html (Júnior)
```

**Testado no computador:**
- os dois perfis abrem as 11 telas, também em tela de celular (375 px);
- a fala sai pelo Piper;
- a ponte da IA foi testada com um servidor falso que imita o llama.cpp.

**Ainda não testado:** Raspberry real, joystick físico e um modelo de IA real.

**Problema herdado do original:** falta `assets/imagens/imagens-outrastelas.png`
(fundo do carrossel e do teclado no Júnior).

## 5. Hardware — conclusões

- **Método da simulação:** Chrome e Piper rodaram num PC Ryzen 7 5825U dentro de
  um cgroup (`systemd-run` com `CPUQuota` e `MemoryMax`), limitados à força de
  cada placa pelo Geekbench 6. Pi 4 = base (~300 pontos num núcleo, ~700 em todos).
  Repetições variaram até 2×, então leia por faixa.
- **Pi 4 (4 GB) com a versão light:** abre em 1,7 a 3 s, troca de tela em 0,15 a 0,3 s,
  e a voz leva de 0,8 s (frase curta) a 2,2 s (frase longa). **Roda.**
- **Memória no aparelho:** cerca de 1,3 a 1,8 GB no total (app ~250 MB, servidor com a voz ~184 MB).
- **Faixas:**

| Faixa | Aparelhos | Veredito |
|---|---|---|
| A (abaixo do Pi 4) | Orange Pi Zero 3 e 3B, Radxa Rock 3C, TV box S905X3 | ❌ voz até 8 s, telas até 3 s |
| B (igual ao Pi 4) | **Pi 4** (kit R$ 665–975), **HP t630 usado** (R$ 170–400), mini PC N4020 (R$ 970–1.050), Wyse 5070 / J4125 (R$ 800–1.500) | ✅ |
| C (Pi 5) | Pi 5 (R$ 730–2.630), **Galaxy Tab A9** (R$ 790–890, já com tela, bateria e som, mas exige adaptar o app para Android), Pi 500 (caro) | ✅ |
| D (acima do Pi 5) | Orange Pi 5 (R$ 1.000–1.270), mini PC N100 (R$ 1.300–2.000), Lenovo M720q / OptiPlex micro usados | ✅ para IA local |

- **Recomendação de compra para os testes:** um HP t630 usado mais um kit
  Raspberry Pi 4 com 4 GB, de R$ 900 a 1.400 no total.
- **Aparelho completo com Pi 4,** com tela de 7", som e joystick: cerca de R$ 1.250 a 2.250.
- Os preços são de anúncios sem data. As placas com selo Anatel custam quase o dobro.
- **Detalhes:** `HARDWARE.md` (resumo completo, com as fontes).

## 6. Próximos passos (em ordem sugerida)

1. Enviar os relatórios de hardware para o GitHub, se ainda não estiverem lá.
2. Comprar o kit de teste e medir na placa real:
   - tempo do botão de ligar até o app aberto;
   - todas as telas dos dois perfis;
   - tempo da voz (meta: menos de 1 s nas frases curtas);
   - temperatura com `vcgencmd measure_temp` depois de 15 minutos de uso;
   - memória livre com `free -h`;
   - joystick, som e tela de toque.
3. Implementar um **cache de falas** no `servidor_light.py` e pré-gerar as
   palavras dos botões (eu, você, quero…), para tirar a espera da voz no Pi 4.
4. Se a equipe quiser IA: escolher e medir um modelo pequeno (ex.: Qwen2.5 1.5B
   em Q4) num Pi 5 de 8 GB ou numa segunda placa.
5. Decidir se vale uma versão para tablet Android: voz do Android, joystick
   Bluetooth e site servido de algum lugar.
6. Definir uma licença para o código com a Clara e a equipe.

## 7. Cuidados

- Nunca colocar chave de API em HTML, JS ou commits. O `server.js` original lia
  `GEMINI_API_KEY` de um `.env`; a versão light não precisa disso.
- O `servidor_light.py` não tem senha. Use `--host 0.0.0.0` só em rede confiável.
- O repositório da Clara pode ter ficado privado de propósito. Confirme com a
  equipe antes de divulgar o código em outros lugares.
