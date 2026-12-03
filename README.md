# Resonanz EQ

Equalizador VST3 para Windows, desenvolvido em C++ com JUCE e CMake.

## Conceito sonoro

O Resonanz EQ foi estruturado como um equalizador de modelagem física inspirada em circuitos analógicos. Os modos **Passive Tube**, **Inductor** e **L-C Resonant** alteram o amortecimento/Q da seção de ressonância para sugerir diferentes comportamentos de circuitos. A implementação atual é uma primeira versão de protótipo: usa filtros IIR digitais com coeficientes recalculados em tempo real, não uma simulação SPICE ou um modelo completo de componentes não lineares.

## Recursos

- Plugin VST3, Windows x64
- Quatro bandas de tonalidade: Low Shelf, Low-Mid, High-Mid e High Shelf
- Seção de ressonância ajustável (frequência, ganho e Q)
- Filtros Low Cut e High Cut
- Controle de saída
- Três perfis de circuito
- Parâmetros salvos no estado do plugin
- Interface escura moderna com detalhes em verde-água
- GitHub Actions para compilar e publicar o VST3 como artefato

## Requisitos para compilar localmente

- Windows 10/11 x64
- Visual Studio 2022 com workload **Desktop development with C++**
- CMake 3.22 ou superior
- Git
- Conexão com a internet na primeira configuração (o CMake baixa JUCE 8.0.10)

## Compilação local

No Developer PowerShell for VS 2022, na pasta do projeto:

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release --target ResonanzEQ_VST3
```

O plugin gerado ficará em:

```text
build\ResonanzEQ_artefacts\Release\VST3\Resonanz EQ.vst3
```

Copie a pasta `.vst3` para:

```text
C:\Program Files\Common Files\VST3\
```

Depois, atualize a lista de plugins do seu DAW.

## Compilar pelo GitHub

1. Crie um repositório vazio no GitHub.
2. Extraia este ZIP e envie todos os arquivos para a raiz do repositório.
3. Abra a aba **Actions**.
4. O workflow `Build Resonanz EQ (Windows)` será executado automaticamente em push ou pull request.
5. Ao terminar, abra a execução e baixe o artefato `Resonanz-EQ-VST3-Windows`.

## Observações técnicas importantes

- O projeto é configurado intencionalmente apenas para Windows.
- O workflow compila em Windows Server 2022 x64.
- JUCE é obtido via FetchContent. Verifique os termos de licença da JUCE e os requisitos aplicáveis ao distribuir o plugin.
- Esta é uma base funcional inicial para desenvolvimento. Antes de uso comercial, faça testes em DAWs diferentes, valide automação e estabilidade, e implemente suavização de parâmetros e atualização de coeficientes sem alocação/bloqueio no thread de áudio.
- A versão inicial não inclui analisador FFT nem gráfico interativo da curva de resposta.
