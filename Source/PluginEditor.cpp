#include "PluginEditor.h"
#include <algorithm>

namespace
{
juce::String stamp(double seconds)
{
    const auto cs = (int)std::round(std::max(0.0, seconds) * 100.0);
    return "[" + juce::String(cs / 6000).paddedLeft('0', 2) + ":" +
           juce::String((cs / 100) % 60).paddedLeft('0', 2) + "." +
           juce::String(cs % 100).paddedLeft('0', 2) + "]";
}
juce::String formatLrc(const std::vector<LyricLine>& lines)
{
    juce::String result;
    for (const auto& line : lines) result += stamp(line.timeSeconds) + line.text + "\n";
    return result;
}
}

bool SyncEditor::keyPressed(const juce::KeyPress& key)
{
    if (key == juce::KeyPress::spaceKey && onSpace) { onSpace(); return true; }
    if (key.getKeyCode()==juce::KeyPress::F11Key && onNudge) { onNudge(-0.2); return true; }
    if (key.getKeyCode()==juce::KeyPress::F12Key && onNudge) { onNudge(0.2); return true; }
    return TextEditor::keyPressed(key);
}

SimplesvsAudioProcessorEditor::SimplesvsAudioProcessorEditor(SimplesvsAudioProcessor& p)
    : AudioProcessorEditor(&p), processor(p)
{
    setSize(1180, 780);
    setResizable(true, true);
    setWantsKeyboardFocus(true);
    auto setup = [this](juce::TextButton& b) { addAndMakeVisible(b); b.setColour(juce::TextButton::buttonColourId, juce::Colour(0xff293239)); };
    for (auto& b : tabs) setup(b);
    tabs[0].setButtonText("1. Editar texto"); tabs[1].setButtonText("2. Sincronizar");
    tabs[2].setButtonText("3. Aparência / palco"); tabs[3].setButtonText("Pistas");
    tabs[4].setButtonText("Show / Setlist"); tabs[5].setButtonText("Exportar");
    tabs[6].setButtonText("Criar áudio IA"); tabs[7].setButtonText("Abrir palco");
    for (int i=0;i<8;++i) tabs[i].onClick=[this,i]{ page=i; if(i==7) processor.showStageWindow(); repaint(); };
    setup(playButton); setup(importButton); setup(saveButton); setup(resumeButton); setup(lyricsTrackButton);
    setup(transcribeButton); setup(adjustButton); setup(stageButton); setup(exportButton); setup(setlistButton);
    setup(stemsButton); setup(openButton); setup(earlierButton); setup(laterButton); setup(downButton); setup(upButton);
    playButton.setButtonText("▶  Play"); importButton.setButtonText("Importar LRC / TXT"); saveButton.setButtonText("Salvar projeto");
    resumeButton.setButtonText("Retomar selecionado"); lyricsTrackButton.setButtonText("Mostrar pista lyrics");
    transcribeButton.setButtonText("Transcrever com IA"); adjustButton.setButtonText("Ajustar tons");
    stageButton.setButtonText("Abrir palco"); exportButton.setButtonText("Exportar LRC/TXT");
    setlistButton.setButtonText("Abrir Show / Setlist"); stemsButton.setButtonText("Separar áudio (stems)"); openButton.setButtonText("Abrir projeto");
    for(auto* c : std::vector<juce::Component*>{&editor,&status,&hint,&keyLabel,&fontSlider,&capoSlider,&offsetSlider,&alignmentBox,&themeBox,&blocksBefore,&adjustButton,&exportButton,&setlistButton,&stemsButton,&earlierButton,&laterButton}) addAndMakeVisible(c);
    editor.setMultiLine(true); editor.setReturnKeyStartsNewLine(true); editor.setFont(juce::Font(15));
    editor.setTextToShowWhenEmpty("Cole a cifra e a letra. Depois clique em 2. Sincronizar.", juce::Colour(0xff8a9bb0));
    editor.onTextChange=[this]{ if(page==0) saveSettings(); };
    editor.onSpace=[this]{ if(page==1) markCurrentLine(); };
    editor.onNudge=[this](double d){adjustTime(d);};
    status.setColour(juce::Label::textColourId, juce::Colour(0xffaabbd0));
    hint.setColour(juce::Label::textColourId, juce::Colour(0xff49e4ce));
    hint.setText("Edite o texto, entre em Sincronizar, dê Play e marque cada bloco com Espaço.",juce::dontSendNotification);
    blocksBefore.addItem("0 blocos antes",1); blocksBefore.addItem("1 bloco antes",2); blocksBefore.addItem("2 blocos antes",3); blocksBefore.addItem("3 blocos antes",4); blocksBefore.setSelectedId(3);
    alignmentBox.addItem("Centralizado",1); alignmentBox.addItem("Esquerda",2); alignmentBox.addItem("Direita",3); alignmentBox.setSelectedId(1);
    themeBox.addItem("Escuro",1); themeBox.addItem("Claro",2); themeBox.addItem("Verde",3); themeBox.setSelectedId(1);
    fontSlider.setRange(24,100,1); fontSlider.setValue(52); capoSlider.setRange(0,12,1); offsetSlider.setRange(-5,5,0.05);
    fontSlider.onValueChange=[this]{saveSettings();}; capoSlider.onValueChange=[this]{saveSettings();}; offsetSlider.onValueChange=[this]{saveSettings();};
    alignmentBox.onChange=[this]{saveSettings();}; themeBox.onChange=[this]{saveSettings();};
    playButton.onClick=[this]{processor.requestTransportToggle();}; stageButton.onClick=[this]{processor.showStageWindow();};
    lyricsTrackButton.onClick=[this]{processor.requestShowLyricsTrack(formatLrc(lines));};
    transcribeButton.onClick=[this]{processor.requestTranscription(); hint.setText("Transcrição enviada ao REAPER. Configure a ferramenta de IA em Tools/setup-ai.ps1.",juce::dontSendNotification);};
    stemsButton.onClick=[this]{processor.requestStemSeparation("all");}; setlistButton.onClick=[this]{processor.requestSetlistWindow();};
    downButton.onClick=[this]{transposeSemitones--; saveSettings(); processor.requestTrackTranspose(-1);};
    upButton.onClick=[this]{transposeSemitones++; saveSettings(); processor.requestTrackTranspose(1);};
    earlierButton.onClick=[this]{adjustTime(-0.2);}; laterButton.onClick=[this]{adjustTime(0.2);};
    importButton.onClick=[this]{auto fc=std::make_shared<juce::FileChooser>("Importar letra",juce::File{},"*.lrc;*.txt");fc->launchAsync(juce::FileBrowserComponent::openMode|juce::FileBrowserComponent::canSelectFiles,[this,fc](const juce::FileChooser& chooser){const auto file=chooser.getResult();if(file.existsAsFile()){sourceLyrics=file.loadFileAsString();editor.setText(sourceLyrics,false);loadLyrics();saveSettings();}});};
    saveButton.onClick=[this]{saveProject();}; openButton.onClick=[this]{openProject();}; exportButton.onClick=[this]{exportLyrics();}; resumeButton.onClick=[this]{resumeSelected();};
    sourceLyrics=processor.getSavedValue("lyrics").toString();
    editor.setText(sourceLyrics,false);
    transposeSemitones=(int)processor.getSavedValue("transpose",0);
    fontSlider.setValue((double)processor.getSavedValue("fontSize",52.0),juce::dontSendNotification);
    capoSlider.setValue((double)processor.getSavedValue("capo",0),juce::dontSendNotification);
    offsetSlider.setValue((double)processor.getSavedValue("offset",0.0),juce::dontSendNotification);
    alignmentBox.setSelectedId((int)processor.getSavedValue("alignment",0)+1,juce::dontSendNotification);
    themeBox.setSelectedId((int)processor.getSavedValue("theme",0)+1,juce::dontSendNotification);
    loadLyrics(); startTimerHz(10);
}
SimplesvsAudioProcessorEditor::~SimplesvsAudioProcessorEditor()=default;

void SimplesvsAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(juce::Colour(0xff0d1114));
    g.setColour(juce::Colour(0xff263139)); g.fillRect(0,0,getWidth(),68);
    g.setColour(juce::Colour(0xff36d4df)); g.setFont(juce::Font(25,juce::Font::bold)); g.drawText("SIMPLESVS  |  MultiTrack Lyrics",24,10,390,48,juce::Justification::centredLeft);
    if(page==2){g.setColour(juce::Colour(0xffd5e1eb));g.setFont(18);g.drawText("Aparência / palco",24,188,300,30,juce::Justification::centredLeft);}
    else if(page==3){g.setColour(juce::Colour(0xffd5e1eb));g.setFont(18);g.drawText("Pistas e transposição MIDI",24,188,420,30,juce::Justification::centredLeft);}
    else if(page==4){g.setColour(juce::Colour(0xffd5e1eb));g.setFont(18);g.drawText("Show / Setlist",24,188,300,30,juce::Justification::centredLeft);}
    else if(page==5){g.setColour(juce::Colour(0xffd5e1eb));g.setFont(18);g.drawText("Exportar letra sincronizada",24,188,400,30,juce::Justification::centredLeft);}
    else if(page==6){g.setColour(juce::Colour(0xffd5e1eb));g.setFont(18);g.drawText("Ferramentas de áudio IA",24,188,400,30,juce::Justification::centredLeft);}
}
bool SimplesvsAudioProcessorEditor::keyPressed(const juce::KeyPress& key)
{
    if (key.getKeyCode()==juce::KeyPress::F11Key){adjustTime(-0.2);return true;}
    if (key.getKeyCode()==juce::KeyPress::F12Key){adjustTime(0.2);return true;}
    return false;
}
void SimplesvsAudioProcessorEditor::resized()
{
    auto area=getLocalBounds().reduced(16); area.removeFromTop(72);
    auto row=area.removeFromTop(42); for(int i=0;i<8;++i) tabs[i].setBounds(row.removeFromLeft((getWidth()-32)/8).reduced(3));
    row=area.removeFromTop(48); playButton.setBounds(row.removeFromLeft(136).reduced(3)); resumeButton.setBounds(row.removeFromLeft(150).reduced(3)); blocksBefore.setBounds(row.removeFromLeft(145).reduced(3)); lyricsTrackButton.setBounds(row.removeFromLeft(150).reduced(3)); transcribeButton.setBounds(row.removeFromLeft(160).reduced(3)); downButton.setBounds(row.removeFromLeft(40).reduced(3)); upButton.setBounds(row.removeFromLeft(40).reduced(3)); keyLabel.setBounds(row.reduced(3));
    status.setBounds(area.removeFromTop(25)); hint.setBounds(area.removeFromTop(28));
    auto pageRow=area.removeFromTop(44);
    adjustButton.setBounds(pageRow.removeFromLeft(145).reduced(3)); exportButton.setBounds(pageRow.removeFromLeft(155).reduced(3));
    setlistButton.setBounds(pageRow.removeFromLeft(180).reduced(3)); stemsButton.setBounds(pageRow.removeFromLeft(165).reduced(3));
    earlierButton.setBounds(pageRow.removeFromLeft(110).reduced(3)); laterButton.setBounds(pageRow.removeFromLeft(110).reduced(3));
    auto controls=area.removeFromTop(42); importButton.setBounds(controls.removeFromRight(190).reduced(3)); saveButton.setBounds(controls.removeFromRight(125).reduced(3)); openButton.setBounds(controls.removeFromRight(125).reduced(3));
    editor.setVisible(page<2); editor.setBounds(area.reduced(2));
    const bool appearance=page==2; fontSlider.setVisible(appearance);capoSlider.setVisible(appearance);offsetSlider.setVisible(appearance);alignmentBox.setVisible(appearance);themeBox.setVisible(appearance);stageButton.setVisible(appearance);
    if(appearance){auto r=area.removeFromTop(48);fontSlider.setBounds(r.removeFromLeft(210));capoSlider.setBounds(r.removeFromLeft(180));offsetSlider.setBounds(r.removeFromLeft(200));alignmentBox.setBounds(r.removeFromLeft(145));themeBox.setBounds(r.removeFromLeft(130));stageButton.setBounds(r.removeFromLeft(130));}
    const bool tracks=page==3, show=page==4, exp=page==5, ai=page==6;
    lyricsTrackButton.setVisible(!tracks && !show && !exp && !ai || tracks); transcribeButton.setVisible(ai || page==1);
    adjustButton.setVisible(tracks);stageButton.setVisible(appearance);exportButton.setVisible(exp);setlistButton.setVisible(show);stemsButton.setVisible(ai);
    earlierButton.setVisible(page==1);laterButton.setVisible(page==1);
}
void SimplesvsAudioProcessorEditor::timerCallback()
{
    const auto idx=Lyrics::currentLine(lines,processor.getHostTimeSeconds()+timeOffset);
    const auto total=(int)lines.size();
    status.setText(juce::String(processor.isHostPlaying()?"DAW tocando":"DAW parada")+" | "+juce::String(processor.getHostTimeSeconds(),2)+" s | "+juce::String(juce::jmax(0,idx+1))+"/"+juce::String(total)+" blocos | F11/F12 ajusta 0,2 s",juce::dontSendNotification);
    keyLabel.setText(juce::String("Tom aplicado: ")+(transposeSemitones>0?"+":"")+juce::String(transposeSemitones),juce::dontSendNotification);
    const auto saved=processor.getSavedState();const auto external=saved.getProperty("lyrics",juce::var()).toString();
    if(external.isNotEmpty()&&external!=sourceLyrics){sourceLyrics=external;editor.setText(sourceLyrics,false);loadLyrics();}
}
void SimplesvsAudioProcessorEditor::loadLyrics(){lines=Lyrics::parse(sourceLyrics);}
void SimplesvsAudioProcessorEditor::saveSettings(){sourceLyrics=editor.getText();loadLyrics();processor.setSavedValue("lyrics",sourceLyrics);processor.setSavedValue("fontSize",fontSlider.getValue());processor.setSavedValue("capo",(int)capoSlider.getValue());processor.setSavedValue("offset",offsetSlider.getValue());processor.setSavedValue("alignment",alignmentBox.getSelectedId()-1);processor.setSavedValue("theme",themeBox.getSelectedId()-1);processor.setSavedValue("transpose",transposeSemitones);}
void SimplesvsAudioProcessorEditor::markCurrentLine(){auto idx=juce::jlimit(0,(int)lines.size(),Lyrics::currentLine(lines,processor.getHostTimeSeconds())+1);if(idx<(int)lines.size())lines[(size_t)idx].timeSeconds=processor.getHostTimeSeconds();sourceLyrics=formatLrc(lines);editor.setText(sourceLyrics,false);editor.moveCaretToEnd();saveSettings();}
void SimplesvsAudioProcessorEditor::adjustTime(double delta){const int i=Lyrics::currentLine(lines,processor.getHostTimeSeconds());if(i>=0){lines[(size_t)i].timeSeconds=std::max(0.0,lines[(size_t)i].timeSeconds+delta);sourceLyrics=formatLrc(lines);editor.setText(sourceLyrics,false);saveSettings();}}
void SimplesvsAudioProcessorEditor::resumeSelected(){auto pos=editor.getCaretPosition();auto text=editor.getText().substring(0,pos);int row=juce::StringArray::fromLines(text).size()-1;row=juce::jlimit(0,(int)lines.size()-1,row-juce::jmax(0,blocksBefore.getSelectedId()-1));if(row>=0)processor.requestSeekAndPlay(lines[(size_t)row].timeSeconds);}
void SimplesvsAudioProcessorEditor::saveProject(){saveSettings();auto fc=std::make_shared<juce::FileChooser>("Salvar projeto SIMPLESVS",juce::File{},"*.simplesvs");fc->launchAsync(juce::FileBrowserComponent::saveMode|juce::FileBrowserComponent::canSelectFiles,[this,fc](const juce::FileChooser& chooser){auto file=chooser.getResult();if(file.getFileExtension().isEmpty())file=file.withFileExtension(".simplesvs");auto xml=processor.getSavedState().createXml();if(xml)xml->writeTo(file);});}
void SimplesvsAudioProcessorEditor::openProject(){auto fc=std::make_shared<juce::FileChooser>("Abrir projeto SIMPLESVS",juce::File{},"*.simplesvs");fc->launchAsync(juce::FileBrowserComponent::openMode|juce::FileBrowserComponent::canSelectFiles,[this,fc](const juce::FileChooser& chooser){if(auto xml=juce::XmlDocument::parse(chooser.getResult())){processor.replaceSavedState(juce::ValueTree::fromXml(*xml));sourceLyrics=processor.getSavedValue("lyrics").toString();editor.setText(sourceLyrics,false);loadLyrics();}});}
void SimplesvsAudioProcessorEditor::exportLyrics(){auto fc=std::make_shared<juce::FileChooser>("Exportar letra",juce::File{},"*.lrc");fc->launchAsync(juce::FileBrowserComponent::saveMode|juce::FileBrowserComponent::canSelectFiles,[this,fc](const juce::FileChooser& chooser){auto file=chooser.getResult();if(file.getFileExtension().isEmpty())file=file.withFileExtension(".lrc");file.replaceWithText(formatLrc(lines));});}
