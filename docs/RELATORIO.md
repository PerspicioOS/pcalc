# PCalc 0.1.0 — relatório resumido

21/12/2026. Só entram aqui resultados que foram de fato obtidos.

## Ambiente dos testes

Máquina virtual com 2 núcleos (Xeon 2,3 GHz), **sem placa de vídeo**, Ubuntu 24.04, Qt 6.8.4,
sessão X11 virtual (Xvfb) e a Perspicio UI 0.1.0 do repositório oficial, sem mudanças. Não é o
Debian 13 com KDE Plasma e Wayland do Perspicio OS.

## Testes automáticos (`ctest`): todos passaram

| Conjunto | O que confere |
|---|---|
| engine | 157 contas comparadas com outra biblioteca (mpmath, 60 dígitos), nos 16 algarismos da tela; casos exatos, porcentagem, precedência; 20 contas que devem dar erro; edição da expressão; colagem; limites |
| engine (conversões) | 35 fatores conhecidos, temperatura e zero absoluto; ida e volta em 652 pares de unidades |
| app | copiar e colar, continuar a partir do resultado, histórico em disco (permissões, limite, arquivo danificado), graus e radianos, preferências |
| window | a janela de verdade: teclado físico e numérico, cliques, troca de modos com os tamanhos certos, histórico |
| cli | `--help` e `--version` |

Também conferidos à mão, por captura de tela: os três modos, temas claro e escuro, menu, janelinhas
e janela maximizada.

## Medições

Mediana de 10 aberturas, depois de uma primeira descartada. Memória dois segundos após abrir.

| Desenho da janela | Até o primeiro quadro | Memória (PSS) | Exclusiva do processo |
|---|---|---|---|
| OpenGL emulado pelo processador | 145 ms | 145 MB | 127 MB |
| Renderizador "software" do Qt | 81 ms | 57 MB | 57 MB |

Na primeira linha está incluído o driver de vídeo emulado, que não existe num computador com
placa de vídeo. O valor real precisa ser medido no Perspicio OS. Parada, a PCalc não usou
processador em 10 s. O executável tem cerca de 0,8 MB.

Para medir no seu computador: `PCALC_BENCH=1 pcalc` (mostra a memória e sai em 2 s).

## Empacotamento

O pacote foi montado num ensaio aqui, com o Qt deste ambiente, e o conteúdo está certo. **Esse .deb
não é entregue**, porque não foi ligado às bibliotecas do Debian 13. O pacote definitivo sai do
`./build-deb.sh` no Perspicio OS.

## Não testado

- KDE Plasma, Wayland, desfoque do KWin e placa de vídeo real.
- Tema, cor de destaque e região trocados ao vivo no KDE.
- Tecla ^ de um teclado ABNT2 físico (o tratamento existe e foi testado por simulação).
- Leitor de tela.

## Para aprovação visual

Componentes novos, feitos só com cores, raios e fontes do tema da Perspicio UI:

- tecla da calculadora (`Key`), com os operadores em tom de destaque e o = na cor de destaque;
- visor (`Display`), com números de até 40 px, acima da escala atual da biblioteca;
- seletor Graus/Radianos (`AngleSwitch`) e cartão de unidade (`UnitCard`);
- submenu "Modo", que abre no lugar do menu porque a janela é estreita.

O seletor de opções, a linha de configuração e o botão liga/desliga são cópias dos que já existem
no Vox e no Textus.

## Limitações

- A expressão é editada pelo fim: não há cursor no meio da conta.
- Os textos da interface estão só em português, como nos outros aplicativos.
