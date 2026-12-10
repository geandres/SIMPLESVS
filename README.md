# SIMPLESVS

Plugin VST3 de letras e cifras sincronizadas para REAPER no Windows 11.

O SIMPLESVS está sendo criado como uma alternativa original, com fluxo de preparação e apresentação ao vivo. Não reutiliza código, interface, modelos ou conteúdo proprietário do MultiTrackLyrics.

## Recursos desta primeira versão

- Importação de arquivos LRC com timestamps e TXT com uma linha por frase.
- Exibição da frase atual e da próxima acompanhando o transporte do host.
- Transposição de cifras em semitons, incluindo sustenidos e bemóis.
- Modo palco em janela separada, que pode ser movida para outro monitor.
- Leitura do transporte VST3; o áudio passa sem alteração pelo plugin.
- Interface em português e suporte a Windows x64.

## Compilar no Windows 11

Requisitos: Visual Studio 2022 com C++ Desktop, CMake 3.25+ e conexão à internet na primeira configuração.

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release
```

O CMake baixa JUCE 8.0.6 na primeira configuração. O plugin será gerado em `build/SIMPLESVS_artefacts/Release/VST3/SIMPLESVS.vst3`. Copie a pasta para `%LOCALAPPDATA%/Programs/Common/VST3` ou `C:/Program Files/Common Files/VST3`, e atualize a lista de plugins do REAPER.

## Formatos aceitos

- **LRC:** timestamps `[mm:ss.xx]texto`; linhas de metadados são ignoradas.
- **TXT:** uma frase por linha, exibida como uma sequência com espaçamento uniforme de 4 segundos. Para sincronização precisa, use LRC.

## Escopo

O repositório começa pela base funcional do plugin: sincronização, cifras e janela de palco. O plano do produto também cobre edição de tempos com a faixa de letras do REAPER, setlists por regiões, transposição seletiva de faixas e separação local de stems. Esses recursos exigem integração complementar com a API de projeto do REAPER e modelos locais; serão adicionados em etapas sem alterar o áudio do host na versão inicial.

## Licença

GPL-3.0-or-later. JUCE é obtido e compilado separadamente pela configuração CMake; consulte a licença JUCE para os termos aplicáveis.
