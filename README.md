# PCalc — Perspicio Calculator

Calculadora nativa, compacta e minimalista do **Perspicio OS** (versão 0.1.2).
C++17, Qt 6, QML e Perspicio UI. Licença MIT.

![Básico](docs/images/basico.png) ![Conversor](docs/images/conversor.png)

![Científico](docs/images/cientifico.png)

## O que faz

- **Básico:** as quatro operações, porcentagem, inversão de sinal, apagar e limpar.
- **Científico:** potências, raízes (√, ³√ e de qualquer índice), ln, log, log₂, sin, cos, tan e
  inversas em graus ou radianos, π, e, fatorial, parênteses.
- **Conversor:** comprimento, massa, temperatura, área, volume, velocidade, tempo e
  armazenamento digital. Os fatores são fixos e vão dentro do programa.
- **Histórico** local: clicar numa conta usa o resultado; o botão ao lado copia; dá para limpar.

O modo, o histórico e as configurações ficam no menu ⋯. Sem telemetria e sem internet.

## Instalar no Perspicio OS (Debian 13)

A PCalc depende do Perspicio UI (`qml6-module-perspicio-ui`), que os outros aplicativos do
Perspicio já usam. Na pasta da PCalc:

```sh
./build-deb.sh                          # instala as dependências de compilação e gera o .deb
sudo apt install ../pcalc_0.1.2_amd64.deb
```

Só compilar e testar, sem instalar: `./build.sh` (abre com `./build.sh --run`).
Instalar a PCalc não remove nem altera a KCalc.

## Teclado

| Tecla | Ação |
|---|---|
| 0–9 , . + − * / % | digitar (teclado numérico também) |
| Enter ou = | calcular |
| Backspace / Esc ou Delete | apagar / limpar |
| Ctrl+C / Ctrl+V | copiar o resultado / colar número ou conta |
| Ctrl+1 / Ctrl+2 / Ctrl+3 | Básico / Científico / Conversor |
| Ctrl+H / Ctrl+, / Ctrl+Q | histórico / configurações / sair |
| ( ) ^ ! p e s c t l n r | no científico: π, e, sin, cos, tan, log, ln, √ |

Clique direito no visor: Copiar e Colar.

## Abrir com uma conta pronta

`pcalc --expression "15%*200"` abre com a conta escrita e o resultado, sem gravar no histórico. É o que o Scout 0.2.0
usa em Ctrl+Enter. O `pcalc.desktop` declara `X-Perspicio-OpenExpression=true` para que ele saiba que pode.

## Como as contas funcionam

- Precedência matemática em todos os modos: 2 + 3 × 4 = 14.
- `200 + 10%` = 220 e `200 − 10%` = 180; nos outros casos, 10% vale 0,1.
- As contas são em decimal com 100 dígitos; a tela mostra 16. Depois do =, a conta seguinte usa
  todos os dígitos: 1 ÷ 3 = × 3 = 1.
- `−3²` = −9 (o menos vem depois da potência), mas inverter o sinal com ± dá (−3)² = 9.
- Raiz de outro índice: digite o índice, depois ⁿ√ e o número. Ex.: 4 ⁿ√ 16 = 2.
- Limites: de 10⁻¹⁰⁰⁰⁰ a 10¹⁰⁰⁰⁰; fatorial até 3248.
- kB, MB, GB são múltiplos de 1000; KiB, MiB, GiB, de 1024. Mês e ano são a média do calendário
  gregoriano (365,2425 dias). Galão, onça líquida, xícara, pinta e quarto são os dos EUA.

## Onde ficam os dados

- Preferências: `~/.config/Perspicio/PCalc.conf`
- Histórico: `~/.local/state/pcalc/history.json` (até 200 contas, só o dono lê)

## Estrutura

```
src/core   motor: números, expressão, avaliador, unidades (C++ puro, sem Qt)
src/app    ligação com a interface: teclas, histórico, preferências, formato regional
src/ui     ícones das teclas na cor do tema
qml        interface (Perspicio UI)
tests      testes automáticos (ctest)
```

Dependência só de compilação: Boost.Multiprecision (cabeçalhos, licença BSL-1.0).
Testes, medições e limitações: [docs/RELATORIO.md](docs/RELATORIO.md).
