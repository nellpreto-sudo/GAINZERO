# GainZero

Plugin **VST3** de pré-mix para **Windows** (feito para o Studio One / Fender Studio Pro).

Escolhes onde o pico do teu kick está a bater e o GainZero mostra onde cada elemento da faixa deve bater, num mapa de frequência x volume (grave, médio, agudo) e numa lista com a faixa de ±1,5 dB. A faixa do master (-6 a -3 dBFS) fica marcada.

- **Zero processamento:** o áudio passa intacto. O plugin só mede o pico, por isso gasta quase nada de CPU.
- **Medidor de pico:** põe o GainZero no canal que estás a ajustar e vê o pico em tempo real, com retenção do máximo (clica para repor).
- **Leve:** desenho por software, sem GPU, e runtime estático (não precisa do Visual C++ Redistributable).

## Como usar

1. Põe o GainZero em cada canal (ou no master) e escolhe o pico do kick (botões ou slider).
2. Solta o kick sozinho e ajusta o fader até o pico bater no valor escolhido.
3. Sobe os outros elementos um por um, cada um perto do alvo indicado. O ouvido decide o ajuste fino.
4. Com tudo a tocar, o master deve ficar entre -6 e -3 dBFS. Se passar, baixa tudo junto.

Os offsets são referências típicas de pré-mix de trap (ficheiro `Source/MixData.h`) e podem ser editados lá.

## Instalar

1. Compila no GitHub (separador **Actions**, workflow *Build GainZero*) e descarrega o artefacto `GainZero-VST3-Windows`.
2. Copia a pasta `GainZero.vst3` para `C:\Program Files\Common Files\VST3\`.
3. No Studio One: **Configurações > Localizações > Plug-ins VST** e clica em *Reexaminar*.

## Compilar localmente (opcional)

Precisas do Visual Studio 2022 (carga de trabalho C++) e do CMake:

```
cmake -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
```

O plugin fica em `build/GainZero_artefacts/Release/VST3/GainZero.vst3`.

Feito com [JUCE](https://juce.com).
