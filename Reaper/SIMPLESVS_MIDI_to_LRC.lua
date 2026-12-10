-- @description SIMPLESVS: exportar tempos editados da faixa MIDI para LRC
-- @version 1.0
-- @author SIMPLESVS
-- @about Exporte depois de mover eventos de letra no editor MIDI e reimporte o LRC no plugin.

local editor = reaper.MIDIEditor_GetActive()
local take = editor and reaper.MIDIEditor_GetTake(editor)
if not take then reaper.ShowMessageBox('Abra o editor MIDI da faixa de letras e tente novamente.', 'SIMPLESVS', 0); return end
local path = reaper.GetUserFileNameForWrite('', 'Salvar letras sincronizadas como LRC', 'lrc')
if not path then return end
if not path:lower():match('%.lrc$') then path = path .. '.lrc' end
local _, _, _, textCount = reaper.MIDI_CountEvts(take)
local lines = {}
for i=0,textCount-1 do
  local okEvent, _, _, ppq, eventType, message = reaper.MIDI_GetTextSysexEvt(take, i)
  if okEvent and eventType == 5 and message and message ~= '' then
    local seconds = math.max(0, reaper.MIDI_GetProjTimeFromPPQPos(take, ppq))
    local minutes = math.floor(seconds / 60)
    local remain = seconds - minutes * 60
    lines[#lines+1] = { time=seconds, text=('[%02d:%05.2f]%s'):format(minutes, remain, message) }
  end
end
table.sort(lines, function(a,b) return a.time < b.time end)
if #lines == 0 then reaper.ShowMessageBox('Não encontrei eventos MIDI de letra (tipo 5).', 'SIMPLESVS', 0); return end
local f = io.open(path, 'w')
if not f then reaper.ShowMessageBox('Não foi possível salvar o arquivo.', 'SIMPLESVS', 0); return end
for _, line in ipairs(lines) do f:write(line.text, '\n') end
f:close()
reaper.ShowMessageBox(('LRC salvo com %d frases. Reimporte o arquivo no plugin SIMPLESVS.'):format(#lines), 'SIMPLESVS', 0)
