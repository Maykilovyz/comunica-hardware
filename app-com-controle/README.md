# App com controle

O app Comunica com o joystick USB (ESP32-C3) integrado, rodando num servidor local.

```sh
python3 servidor_controle.py
```

Abra http://localhost:8000 no Edge ou no Chrome. O `iniciar-controle.sh` faz as duas coisas com um clique.

- Como usar, gestos e requisitos: [docs/LEIA-ME.md](docs/LEIA-ME.md)
- Firmware e montagem do joystick: [`../controle/`](../controle/)
- Descrição técnica: [docs/controle-comunica-descricao-tecnica.pdf](docs/controle-comunica-descricao-tecnica.pdf)

## Origem

Baseado no commit `09e7ee4` (28/10/2026) do [JOGO-COMUNICA](https://github.com/claradeaquinno/JOGO-COMUNICA), "Adiciona controle por joystick USB com roda de palavras estilo roda de armas", com as melhorias feitas depois: gesto cima-baixo-cima-baixo para abrir o menu de ações, roda de palavras maior, firmware com autocentro e desligamento.

## Direitos de uso

O app original é da equipe do [JOGO-COMUNICA](https://github.com/claradeaquinno/JOGO-COMUNICA). As minhas adaptações têm todos os direitos reservados. Veja [Direitos de uso](../README.md#direitos-de-uso) no README principal.
