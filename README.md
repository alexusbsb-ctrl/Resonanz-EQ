# Resonanz EQ (VST3, Windows)

Equalizador multibandas de 6 bandas com tecnologia de *physical modeling*: cada banda é um
filtro de variáveis de estado (TPT) cujos integradores são modelados como capacitores reais com
saturação dielétrica. O knob **CHARACTER** controla o quanto esse comportamento analógico aparece
(0 = totalmente limpo/linear).

## Recursos
- 6 bandas: Low Cut, Low Shelf, Bell, High Shelf, High Cut (tipo selecionável por banda)
- Curva de resposta interativa: arraste os pontos (frequência/ganho), roda do mouse = Q
- Input / Output gain com suavização
- Limiter de segurança (ceiling ajustável, release 80 ms) + soft clipper opcional
- Proteção na saída do `processBlock`: `ScopedNoDenormals`, remoção de NaN/Inf, flush de denormals,
  reset automático dos filtros em caso de instabilidade e clamp final em ±1.0
- Medidores de saída e redução de ganho
- Presets de fábrica (menu no topo e lista de programas do DAW): Voz, Guitarra, Violão, Baixo,
  Bateria, Teclado, Sopros, Violino, Sanfona e Percussão (definidos em `Source/Presets.h`)

## Compilar no GitHub (Windows)
1. Crie um repositório e envie esta pasta.
2. O workflow `.github/workflows/build-windows.yml` usa o runner fixo `windows-2022`, que inclui Visual Studio 2022 e as ferramentas C++ necessárias. Ele roda automaticamente (ou em Actions → Run workflow).
3. Baixe o artefato **ResonanzEQ-VST3-Windows-x64** e copie `Resonanz EQ.vst3` para
   `C:\Program Files\Common Files\VST3`.

## Compilar localmente (Windows)
```
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```
Requer CMake 3.22+ e Visual Studio 2022. O JUCE 8 é baixado automaticamente.
