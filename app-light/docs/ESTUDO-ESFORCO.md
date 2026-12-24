# Estudo de esforço

Quanto custa dizer alguma coisa? Este estudo compara jeitos de organizar o Comunica light antes de mudar o programa. As decisões da versão 0.4.0 saíram daqui.

## Em poucas palavras

Na versão 0.3.0, uma fala do dia a dia custava em média 12 gestos, e uma em cada cinco precisava ser escrita letra por letra. "Bom dia" não existia. Na 0.4.0 a média é de 5 a 6 gestos, e escrever virou exceção.

| Versão | Gestos por fala |
|---|---|
| Adulto, 0.3.0 | 12,4 |
| **Adulto, 0.4.0** | **5,9** no primeiro dia e **5,5** depois de um mês |
| Infantil, 0.3.0 | 10,7 |
| **Infantil, 0.4.0** | **6,2** no primeiro dia e **5,4** depois de um mês |

**Gesto** é um empurrão no joystick ou um toque para confirmar. Para quem tem dificuldade motora, cada um conta.

## Como foi medido

1. Uma lista de falas de um dia comum, com quantas vezes cada uma aparece: [`testes/dia-a-dia.txt`](../testes/dia-a-dia.txt).
2. Uma "pessoa" simulada, que conhece o caminho mais curto, diz essas falas por 30 dias. São dez pessoas, com hábitos diferentes.
3. As 97 falas da lista que não precisam de escrita foram feitas no programa de verdade, gesto por gesto. Todas saíram com a quantidade prevista.

Para repetir: `python3 testes/esforco.py` e `python3 testes/esforco.py --confere PASTA_DA_OBRA`.

### O que este estudo não prova

- **A lista é uma estimativa nossa**, não um registro de pessoas reais. As palavras novas foram escolhidas olhando para a mesma lista, então o ganho real pode ser menor.
- Ele conta gestos, e não tempo, cansaço ou facilidade de achar a palavra.
- A resposta final depende dos testes com usuários. A lista pode ser trocada pelas falas de cada pessoa, e a conta é refeita na hora.

## O que foi comparado

Valores do adulto, da primeira rodada de simulação, que usava uma conta mais pesada para a escrita. O que importa é a diferença entre as linhas.

| Ideia, somada às de cima | Gestos por fala, depois de um mês |
|---|---|
| Versão 0.3.0 | 16,7 |
| Palavras do dia a dia que faltavam | 8,6 |
| "Sim", "Não" e "Oi" falados na hora | 7,5 |
| Página de frases rápidas, sempre a mesma | 7,1 |
| **Página de frases rápidas que aprende** | **6,1** |
| Palavras em ordem de uso | 6,0 |

**Decisões:**

- **As palavras não mudam de ordem.** O ganho seria de 0,1 gesto, com mais de 200 trocas de lugar por mês. A pessoa teria que procurar de novo o que a mão já sabia.
- **Uma frase só entra na página rápida** quando foi dita pelo menos 2 vezes a mais que a menos usada. Assim a página muda cerca de 20 vezes no primeiro mês, e quem entrou não troca de posição.

### Teclado de letras

| Arrumação | Gestos por palavra |
|---|---|
| **ABC em 8 colunas (a atual)** | 22,0 |
| ABC em 6 colunas | 21,0 |
| Letras mais usadas primeiro | 21,0 |
| Roda de grupos de letras | 19,2 |

A diferença é pequena, e as outras obrigariam a reaprender o teclado. Ficou o ABC.

## Velocidade

Tempo para refazer a imagem depois de cada toque, no mesmo computador:

| O que a pessoa fez | De 0.3.0 para 0.4.0 |
|---|---|
| Andar na Roda de 8 | 0,33 → 0,09 ms |
| Andar na Prancha infantil | 0,41 → 0,08 ms |
| Andar em Frases | 0,41 → 0,06 ms |
| Pôr uma palavra na frase | 0,33 → 0,16 ms |

Em média, ficou 3,7 vezes mais rápido. No aparelho os números são maiores, e a medida de lá fica em `diagnostico.txt`, depois de 1 minuto de uso. Para repetir no computador: `testes/velocidade.py`.
