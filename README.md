# PhysEQ — equalizador VST3 com modelagem física

Equalizador paramétrico de 6 bandas em que **cada banda é um sistema massa-mola-amortecedor real**
(`m·x'' + c·x' + k·x = F`), discretizado com a transformada bilinear (estrutura TPT / zero-delay feedback).

| Grandeza física | Papel no EQ |
|---|---|
| rigidez da mola `k = ω0²` | frequência central |
| amortecimento `c = ω0 / (A·Q)`, `A = 10^(dB/40)` | largura de banda (Q) — o ganho também altera o amortecimento |
| força `F` | sinal de entrada |
| velocidade da massa `v` | saída: `y = x + (G−1)·c·v` |

O resultado é exatamente o protótipo analógico "bell" (peaking), com resposta simétrica entre boost e cut.
A interface anima, em câmera lenta, a massa/mola/amortecedor de cada banda usando a velocidade real da massa
calculada no áudio (massa maior = grave, mola mais rígida = agudo).

> Observação: o plugin é um **efeito** (EQ). A modelagem física está na estrutura dos filtros, não em síntese de som.

## Interface
- Analisador de espectro em tempo real (pós-EQ) + curva de resposta combinada
- Arraste os nós no gráfico: X = frequência, Y = ganho
- Roda do mouse sobre um nó = Q · duplo clique = liga/desliga a banda
- Knobs por banda (Freq / Gain / Q), controle de saída

## Compilar no GitHub (recomendado)
1. Crie um repositório e envie o conteúdo desta pasta (`git add . && git commit && git push`).
2. Aba **Actions** → workflow **Build VST3** (roda sozinho a cada push; também em *Run workflow*).
3. Ao terminar, baixe os artefatos `PhysEQ-Windows-VST3`, `PhysEQ-macOS-VST3` e `PhysEQ-Linux-VST3`.

Instalação do `PhysEQ.vst3` (é uma pasta/bundle):
- **Windows:** `C:\Program Files\Common Files\VST3\`
- **macOS:** `~/Library/Audio/Plug-Ins/VST3/` — binário sem assinatura: rode
  `xattr -dr com.apple.quarantine PhysEQ.vst3` (a build é universal arm64 + x86_64)
- **Linux:** `~/.vst3/`

## Compilar localmente
Requer CMake ≥ 3.22, compilador C++17 e internet (o CMake baixa o JUCE 8.0.4).
```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release
```
O bundle fica em `build/PhysEQ_artefacts/.../VST3/PhysEQ.vst3`.

## Estrutura
```
Source/PhysicalResonator.h   núcleo DSP (massa-mola-amortecedor + resposta em magnitude)
Source/Params.h              parâmetros (6 bandas × on/freq/gain/Q + output)
Source/PluginProcessor.*     processamento, suavização de parâmetros, FIFO do analisador
Source/PluginEditor.*        janela principal
Source/GraphComponent.h      espectro, curva, nós arrastáveis
Source/BandCard.h            card de cada banda
Source/SpringView.h          animação massa/mola/amortecedor
Source/LookAndFeel.h         knobs, toggles e slider
```

## Licença
O JUCE é licenciado sob AGPLv3 ou licença comercial. Se for distribuir o plugin, escolha a licença adequada.
