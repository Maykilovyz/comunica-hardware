#!/usr/bin/env python3
"""
Servidor da versão light do Comunica.

Faz tudo num processo só, sem Node.js:
  - serve o site (index.html = Sênior, infantil.html = Júnior);
  - repassa o joystick ESP32-C3 em /controle (igual ao servidor_controle.py);
  - fala as frases com a voz Piper, offline, em /api/voz;
  - opcional: usa um modelo de linguagem local (llama.cpp ou outro servidor
    compatível com a API da OpenAI) no lugar do Gemini, em /api/gemini.
    Ele pode rodar no mesmo aparelho ou numa placa separada na rede.

Uso:
    python3 servidor_light.py
    python3 servidor_light.py --voz vozes/pt_BR-faber-medium.onnx
    python3 servidor_light.py --llm http://192.168.0.50:8080

Variáveis de ambiente equivalentes: COMUNICA_VOZ e COMUNICA_LLM.
"""
import argparse
import io
import json
import os
import threading
import urllib.error
import urllib.request
import wave
from functools import partial
from http.server import ThreadingHTTPServer

import servidor_controle as controle

PASTA = os.path.dirname(os.path.abspath(__file__))
MAX_CORPO = 64 * 1024

voz = None            # PiperVoice carregada uma vez só
trava_voz = threading.Lock()
llm_url = None


# ---------------- Voz Piper ----------------
def carregar_voz(caminho):
    global voz
    if not caminho:
        return
    if not os.path.exists(caminho):
        print(f'Voz Piper não encontrada em {caminho}. Usando a voz do sistema.', flush=True)
        return
    try:
        from piper import PiperVoice
    except ImportError:
        print('Pacote piper-tts não instalado (pip install piper-tts). Usando a voz do sistema.', flush=True)
        return
    voz = PiperVoice.load(caminho)
    print(f'Voz Piper carregada: {os.path.basename(caminho)}', flush=True)


def sintetizar(texto, velocidade):
    """Devolve um WAV com o texto falado. velocidade: 0.5 (lenta) a 1.5 (rápida)."""
    velocidade = min(1.5, max(0.5, float(velocidade or 1)))
    escala = 1.0 / velocidade  # no Piper, length_scale maior = fala mais devagar
    saida = io.BytesIO()
    with trava_voz, wave.open(saida, 'wb') as wav:
        try:  # piper-tts 1.3 ou mais novo
            from piper import SynthesisConfig
            voz.synthesize_wav(texto, wav, syn_config=SynthesisConfig(length_scale=escala))
        except ImportError:  # versões antigas
            voz.synthesize(texto, wav, length_scale=escala)
    return saida.getvalue()


# ---------------- IA local (no lugar do Gemini) ----------------
def gemini_para_openai(pedido):
    mensagens = []
    for item in pedido.get('contents', []):
        papel = 'assistant' if item.get('role') == 'model' else 'user'
        texto = ''.join(p.get('text', '') for p in item.get('parts', []))
        mensagens.append({'role': papel, 'content': texto})
    corpo = {'messages': mensagens, 'temperature': 0.3, 'max_tokens': 256}
    cfg = pedido.get('generationConfig') or {}
    if 'temperature' in cfg:
        corpo['temperature'] = cfg['temperature']
    if 'maxOutputTokens' in cfg:
        corpo['max_tokens'] = cfg['maxOutputTokens']
    if cfg.get('responseMimeType') == 'application/json':
        corpo['response_format'] = {'type': 'json_object'}
    return corpo


def perguntar_llm(pedido):
    req = urllib.request.Request(
        llm_url.rstrip('/') + '/v1/chat/completions',
        data=json.dumps(gemini_para_openai(pedido)).encode(),
        headers={'Content-Type': 'application/json'},
    )
    with urllib.request.urlopen(req, timeout=60) as r:
        resposta = json.load(r)
    texto = resposta['choices'][0]['message']['content']
    # Devolve no mesmo formato do Gemini, que é o que o site espera.
    return {'candidates': [{'content': {'role': 'model', 'parts': [{'text': texto}]}}]}


# ---------------- HTTP ----------------
class Manipulador(controle.Manipulador):
    def _json(self, status, valor):
        corpo = json.dumps(valor).encode()
        self.send_response(status)
        self.send_header('Content-Type', 'application/json; charset=utf-8')
        self.send_header('Content-Length', str(len(corpo)))
        self.end_headers()
        self.wfile.write(corpo)

    def _ler_json(self):
        tamanho = int(self.headers.get('Content-Length') or 0)
        if tamanho > MAX_CORPO:
            raise ValueError('pedido grande demais')
        return json.loads(self.rfile.read(tamanho) or b'{}')

    def do_GET(self):
        caminho = self.path.split('?')[0]
        if any(parte.startswith('.') for parte in caminho.split('/') if parte):
            return self._json(404, {'error': {'message': 'Arquivo não encontrado.'}})
        if caminho == '/api/voz/status':
            return self._json(200, {'piper': voz is not None})
        if caminho == '/api/gemini/status':
            return self._json(200, {'configured': bool(llm_url), 'local': True})
        return super().do_GET()

    def do_POST(self):
        caminho = self.path.split('?')[0]
        try:
            pedido = self._ler_json()
        except (ValueError, json.JSONDecodeError):
            return self._json(400, {'error': {'message': 'JSON inválido.'}})

        if caminho == '/api/voz':
            texto = str(pedido.get('texto', '')).strip()[:500]
            if voz is None or not texto:
                return self._json(503 if voz is None else 400, {'error': {'message': 'Voz indisponível.'}})
            audio = sintetizar(texto, pedido.get('velocidade'))
            self.send_response(200)
            self.send_header('Content-Type', 'audio/wav')
            self.send_header('Content-Length', str(len(audio)))
            self.end_headers()
            self.wfile.write(audio)
            return

        if caminho == '/api/gemini':
            if not llm_url:
                return self._json(503, {'error': {'message': 'IA local não configurada.'}})
            try:
                return self._json(200, perguntar_llm(pedido))
            except (urllib.error.URLError, TimeoutError, KeyError, ValueError) as erro:
                return self._json(502, {'error': {'message': f'IA local não respondeu: {erro}'}})

        return self._json(404, {'error': {'message': 'Rota não encontrada.'}})


def main():
    global llm_url
    parser = argparse.ArgumentParser(description='Servidor da versão light do Comunica')
    parser.add_argument('--http', type=int, default=int(os.environ.get('PORT', 8000)), help='porta do site (padrão 8000 ou $PORT)')
    parser.add_argument('--host', default='127.0.0.1', help='endereço (use 0.0.0.0 para a rede local)')
    parser.add_argument('--porta', default=None, help='porta serial do joystick (padrão: detecta sozinho)')
    parser.add_argument('--voz', default=os.environ.get('COMUNICA_VOZ', os.path.join(PASTA, 'vozes', 'pt_BR-faber-medium.onnx')))
    parser.add_argument('--llm', default=os.environ.get('COMUNICA_LLM'), help='URL do servidor de IA local (opcional)')
    parser.add_argument('--sem-controle', action='store_true', help='não procura o joystick USB')
    args = parser.parse_args()

    llm_url = args.llm
    carregar_voz(args.voz)
    print(f'IA local: {llm_url}' if llm_url else 'IA local desligada: o teclado usa as sugestões prontas.', flush=True)
    if not args.sem_controle:
        threading.Thread(target=controle.ler_placa, args=(args.porta,), daemon=True).start()

    servidor = ThreadingHTTPServer((args.host, args.http), partial(Manipulador, directory=PASTA))
    print(f'Comunica light em http://localhost:{args.http}  (Ctrl+C para parar)', flush=True)
    try:
        servidor.serve_forever()
    except KeyboardInterrupt:
        pass


if __name__ == '__main__':
    main()
