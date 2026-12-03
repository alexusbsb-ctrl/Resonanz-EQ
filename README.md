# Resonanz EQ — Windows VST3 (v1.0.1)

## Correção C1083: JuceHeader.h

Esta versão chama explicitamente `juce_generate_juce_header(ResonanzEQ)` após `juce_add_plugin`. A função gera o `JuceHeader.h` e configura o diretório de inclusão gerado no target. O workflow faz a configuração CMake completa antes de compilar.

## Requisitos
- Windows 10/11 x64
- Visual Studio 2022 com workload Desktop development with C++
- CMake 3.22 ou superior
- Git e internet na primeira configuração para baixar JUCE 8.0.10

## Compilar localmente
No Developer PowerShell for VS 2022, na raiz do projeto:
```powershell
cmake -S . -B build -A x64
cmake --build build --config Release --target ResonanzEQ_VST3 --parallel
```
Saída esperada:
`build\\ResonanzEQ_artefacts\\Release\\VST3\\Resonanz EQ.vst3`

## GitHub Actions
Substitua os arquivos do repositório pelo conteúdo deste ZIP, faça commit/push e abra Actions. Baixe o artefato `Resonanz-EQ-VST3-Windows` após a execução.

## Recursos
Low Shelf, Low-Mid, High-Mid, High Shelf, Resonance (freq/gain/Q), Low Cut, High Cut, Output e perfis Passive Tube, Inductor e L-C Resonant.

## Nota técnica
Os perfis são uma aproximação digital inspirada em circuitos analógicos, não uma simulação física completa de componentes não lineares. Esta versão ainda precisa de testes em DAWs e validação de áudio/automação antes de distribuição comercial. Verifique a licença JUCE antes de distribuir.
