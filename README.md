# Comunica

App de **Comunicação Alternativa e Aumentativa (CAA)** para pessoas com paralisia cerebral e outras deficiências motoras. A pessoa monta a frase por toque, joystick ou varredura, e o aparelho fala por ela.

Este repositório reúne tudo o que faço em torno do Comunica: a nova interface, o controle de joystick e as versões do app que rodam com ele.

**[Abrir a interface](https://maykilovyz.github.io/comunica/)** · **[Ver o controle em 3D](https://maykilovyz.github.io/comunica/controle-3d/)**

![Tela da nova interface do Comunica](docs/interface.png)

## O que tem aqui

| Pasta | O que é | Situação |
|---|---|---|
| [`interface/`](interface/) | Protótipo da nova interface, com perfis Sênior e Júnior | em desenvolvimento |
| [`controle/`](controle/) | Joystick USB com ESP32-C3: firmware, ligações e testes | funcionando pelo cabo |
| [`controle-3d/`](controle-3d/) | Visualizador 3D do controle, com vista explodida e ficha das peças | pronto |
| [`app-com-controle/`](app-com-controle/) | App completo com o joystick integrado, em servidor local | funcionando |
| [`app-light/`](app-light/) | Versão leve do app para mini computador, com voz offline | em testes |
| [`historico/primeira-versao/`](historico/primeira-versao/) | A primeira versão da roda de palavras (24/09/2026) | só consulta |

## Por onde começar

**Só quero ver a interface.** Abra o link acima ou, no computador:

```sh
cd interface
python3 -m http.server 8000
```

**Tenho o controle montado.** Grave o firmware ([`controle/`](controle/)), ligue a placa no USB e rode:

```sh
cd app-com-controle
python3 servidor_controle.py
```

Nos dois casos, abra http://localhost:8000. Rode um servidor por vez, porque eles usam a mesma porta.

## Créditos

O Comunica nasceu no [JOGO-COMUNICA](https://github.com/claradeaquinno/JOGO-COMUNICA), de **claradeaquinno, Felipe Braga e Tayssa Beatriz**. O app, as figuras e a identidade visual vêm de lá. As pastas `app-com-controle/`, `app-light/` e `historico/` são cópias desse app com as adaptações descritas no README de cada uma.

A nova interface, o controle e o visualizador 3D são de [Mayke Wendrell](https://github.com/Maykilovyz).
