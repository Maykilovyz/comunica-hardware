# Controle por joystick (ESP32-C3 pelo cabo USB)

O Comunica pode ser usado com o controle de joystick feito com um ESP32-C3
SuperMini, ligado ao computador pelo cabo USB.

## Como usar

1. Ligue a placa no cabo USB.
2. Na pasta do projeto, rode:

   ```
   python3 servidor_controle.py
   ```

   Ou use o atalho `iniciar-controle.sh`, que liga o servidor e abre o site.
3. Abra http://localhost:8000 no Edge ou no Chrome. O botão no canto de baixo
   deve mostrar "Controle conectado".

O `servidor_controle.py` serve o site e lê a placa direto pela porta serial,
então não é preciso escolher a porta no navegador. No Linux, o usuário precisa
estar no grupo `dialout` (`sudo usermod -aG dialout $USER` e reiniciar).

## Navegação

- Joystick: anda para o botão que está naquela direção na tela, um passo por
  empurrão (segurando, repete devagar).
- Clique do joystick: entra na opção marcada.
- Segurar o clique por 1 segundo: volta (na roda de palavras, abre o menu de
  ações).
- Roda de palavras: apontar o joystick escolhe direto a palavra daquele lado da
  roda, como uma roda de troca de armas. Empurrar e segurar 0,7 s troca entre a
  argola de dentro e a de fora.
- Se as direções saírem trocadas, use o botão "Calibrar direções".

Um gamepad comum também funciona.

## Arquivos

- `servidor_controle.py`: servidor do site + leitura da placa.
- `controle_serial.js`: transforma a placa em um gamepad para o site, com a
  orientação e a calibração.
- `navegacao_controle.js`: navegação pela tela e roda de palavras.
- `iniciar-controle.sh`: liga tudo com um clique.
- `controle/firmware/cabo/`, na raiz do repositório: código da placa (PlatformIO). Envia linhas `J,x,y,sw` a
  115200 baud. Para gravar: `pio run -t upload` dentro dessa pasta.
