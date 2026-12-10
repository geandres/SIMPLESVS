# SIMPLESVS

Plugin VST3 de letras, cifras e apoio de palco para REAPER no Windows 11. Este projeto é uma implementação original inspirada no fluxo de apresentação do MultiTrackLyrics; não reutiliza o código, a interface ou os arquivos de áudio desse produto.

## Funções

| Recurso | Como usar |
| --- | --- |
| Letras sincronizadas | Abra arquivos LRC ou TXT no plugin. LRC aceita múltiplos timestamps na mesma linha. TXT usa intervalos iniciais de 4 segundos. |
| Ajuste fino | Use os botões de ±0,2 s ou o controle de offset para alinhar a exibição. |
| Cifras e tom | Cifras entre colchetes, como `[C]`, e linhas de cifras podem ser transpostas em semitons. |
| Janela de palco | Janela independente com tamanho da fonte, alinhamento, tema de cor e indicação de capo configuráveis; mova-a para o monitor de palco. |
| Edição de frases no REAPER | `Reaper/SIMPLESVS_Lyrics_to_MIDI.lua` cria uma faixa MIDI de letras com eventos no tempo do LRC. Abra o item no editor MIDI para ajustar os tempos arrastando os eventos. `SIMPLESVS_MIDI_to_LRC.lua` exporta os novos tempos para reimportar no plugin. |
| Transposição de áudio | `Reaper/SIMPLESVS_Transpose_Selected_Tracks.lua` aplica a transposição em takes das faixas selecionadas. Faixas cujo nome contenha `drum`, `percussion`, `perc`, `click`, `no-transpose` ou `nao transpor` são preservadas. |
| Separação local de stems | `Tools/separate_stems.py` usa Demucs localmente para separar vocal e instrumental, quatro stems ou seis stems. Há opção CPU e CUDA. |
| Setlist por regiões | `Reaper/SIMPLESVS_Setlist_Regions.lua` lista as regiões do projeto, toca a selecionada e avança automaticamente com pausa configurável. |

O áudio que atravessa o VST3 é mantido intacto. Transposição de áudio e controle do setlist operam no projeto por ReaScripts separados, pois o REAPER não expõe esses comandos do projeto ao processamento de áudio do VST3.

## Compilar e instalar o VST3

Requisitos: Windows 11 x64, Visual Studio 2022 com Desktop development with C++, CMake 3.25 ou mais recente e internet para baixar JUCE na primeira configuração.

```powershell
cmake -S . -B build -A x64
cmake --build build --config Release --target SIMPLESVS_VST3
```

O artefato fica em `build/SIMPLESVS_artefacts/Release/VST3/SIMPLESVS.vst3`. Copie a pasta para `%LOCALAPPDATA%/Programs/Common/VST3` ou `C:/Program Files/Common Files/VST3` e faça nova varredura de plugins no REAPER. O GitHub Actions também compila o plugin no Windows e publica um ZIP de artefato em cada execução.

## Instalar os ReaScripts

No REAPER, abra **Actions → Show action list → ReaScript → Load**, carregue cada arquivo `.lua` da pasta `Reaper/` e adicione-o à lista de ações. Os scripts aparecem com o prefixo `SIMPLESVS`. Para editar a sincronização, importe o LRC para criar a faixa MIDI, mova os eventos de letra no editor MIDI e rode o exportador com o editor MIDI ainda aberto; reimporte o LRC resultante no plugin. Use marcadores de região no projeto para o setlist e nomeie explicitamente as faixas de bateria, percussão e click para que o transpositor as ignore.

## Separar stems localmente

Instale Python 3.10 ou 3.11 de 64 bits. Em PowerShell, na raiz do repositório, rode o instalador para CPU:

```powershell
powershell -ExecutionPolicy Bypass -File Tools/setup-ai.ps1
.venv-ai/Scripts/python.exe Tools/separate_stems.py "C:/Musica/minha-faixa.wav" --mode backing --device auto
```

`--mode` aceita `backing`, `four` ou `six`. `--device auto` usa CUDA quando disponível; `--device cuda` exige uma instalação compatível do PyTorch. O setup CPU é o padrão. Para uma GPU NVIDIA com driver compatível com CUDA 11.8, use `Tools/setup-ai.ps1 -Cuda`. A primeira execução instala bibliotecas e baixa os pesos do modelo, então precisa de internet e espaço em disco. Depois disso, a separação pode rodar offline. O SIMPLESVS não envia o áudio para um serviço externo.

Para MP3, FLAC e OGG no Windows, instale FFmpeg e deixe `ffmpeg.exe` no `PATH`. WAV pode ser processado sem essa dependência. O setup fixa versões compatíveis de PyTorch, TorchAudio e Demucs.

Os resultados são salvos em `SIMPLESVS-Stems/htdemucs/<faixa>/` ou `SIMPLESVS-Stems/htdemucs_6s/<faixa>/`. Os arquivos WAV separados são preservados e um `instrumental.wav` é criado somando todos os stems não vocais.

## Formato LRC

```text
[00:00.00][C]Primeira frase
[00:04.20][G]Segunda frase
```

Sem timestamps, o texto é interpretado como TXT, uma frase por linha. Metadados LRC comuns (`[ti:]`, `[ar:]`, `[al:]`, `[by:]`, `[offset:]`) são ignorados.

## Estado do projeto

As configurações do plugin e o conteúdo importado são salvos no estado da instância VST3 do projeto REAPER. A compilação do Windows é executada pelo workflow `.github/workflows/build.yml`; o ZIP gerado é um artefato de CI e não um instalador assinado.

## Licenças

O SIMPLESVS é distribuído sob GPL-3.0-or-later. A JUCE é obtida pelo CMake e segue os termos da licença da própria JUCE.
