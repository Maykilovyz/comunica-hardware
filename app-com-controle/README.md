# App com controle

O app Comunica completo, no navegador do computador, controlado pelo joystick feito para o projeto. Também funciona com mouse e toque.

![Roda de palavras do app: eu, você, ele, ela, nós, eles, elas, isso e aquilo em círculo, com a frase ao lado](../docs/app-com-controle.png)

- **Situação:** funcionando. A navegação só com o joystick ainda está sendo aperfeiçoada.
- **Feito com:** site em HTML, CSS e JavaScript, e um [servidor local](../docs/GLOSSARIO.md#o-app-no-computador) em Python 3, sem pacotes para instalar.
- **Liga com:** [`controle/`](../controle/), o joystick com ESP32-C3.

## Como abrir

**Pela internet, sem instalar nada:** [abrir o app](https://maykilovyz.github.io/comunica-hardware/app-com-controle/). Para usar o joystick, abra no Chrome ou no Edge do computador e clique em **Conectar controle (USB)**.

**No computador, com o joystick conectando sozinho:**

```sh
python3 servidor_controle.py
```

Abra http://localhost:8000 no Edge ou no Chrome. O `iniciar-controle.sh` faz as duas coisas com um clique.

## Saiba mais

- Como usar, gestos e requisitos: [docs/LEIA-ME.md](docs/LEIA-ME.md)
- Firmware e montagem do joystick: [`../controle/`](../controle/)
- Descrição técnica: [docs/controle-comunica-descricao-tecnica.pdf](docs/controle-comunica-descricao-tecnica.pdf)

## Origem

Baseado no commit `09e7ee4` (28/10/2026) do [JOGO-COMUNICA](https://github.com/claradeaquinno/JOGO-COMUNICA), "Adiciona controle por joystick USB com roda de palavras estilo roda de armas", com as melhorias feitas depois: gesto cima-baixo-cima-baixo para abrir o menu de ações, roda de palavras maior, firmware com autocentro e desligamento.

## Direitos de uso

O app original é da equipe do [JOGO-COMUNICA](https://github.com/claradeaquinno/JOGO-COMUNICA). As minhas adaptações têm todos os direitos reservados. Veja [Direitos de uso](../README.md#direitos-de-uso) no README principal.
