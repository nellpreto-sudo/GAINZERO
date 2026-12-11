# GainZero

Plugin **VST3** de pré-mix para **Windows** (feito para o Studio One / Fender Studio Pro).

Escolhes onde o pico do teu kick está a bater e o GainZero calcula onde cada elemento da faixa deve bater (lista à direita, faixa de ±1,5 dB). Clicas num elemento da lista (snare, voz, hi-hat...) e o medidor de pico passa a medir contra o alvo dele; o gráfico mostra só esse elemento, na sua banda (grave, médio, agudo). A faixa do master (-6 a -3 dBFS) fica marcada.

- **Zero processamento:** o áudio passa intacto. O plugin só mede o pico, por isso gasta quase nada de CPU.
- **Medidor de pico:** põe o GainZero no canal que estás a ajustar e vê o pico em tempo real, com retenção do máximo (clica para repor).
- **Janela redimensionável:** arrasta o canto inferior direito; tudo escala em proporção e o tamanho fica guardado no projeto (abre a 80% por defeito).
- **Leve:** desenho por software, sem GPU, e runtime estático (não precisa do Visual C++ Redistributable).

## Como usar

1. Escolhe o pico do kick (botões ou slider). Os alvos dos outros elementos acompanham.
2. Põe uma instância do GainZero em cada canal e, em cada uma, clica no elemento que o canal representa (a escolha fica guardada no projeto).
3. Toca o canal e ajusta o fader até o pico ficar verde (dentro do alvo). O ouvido decide o ajuste fino.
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
