-- @description SIMPLESVS: importar LRC/TXT para faixa de letras MIDI editável
-- @version 1.0
-- @author SIMPLESVS
-- @about Cria eventos MIDI de letra (meta event type 5) nos tempos do LRC.

local ok, path = reaper.GetUserFileNameForRead('', 'Abrir arquivo LRC ou TXT', 'lrc')
if not ok then return end
local f = io.open(path, 'r')
if not f then reaper.ShowMessageBox('Não foi possível abrir o arquivo.', 'SIMPLESVS', 0); return end
local data = f:read('*a'); f:close()
local lines, fallback = {}, 0
for raw in data:gmatch('[^\r\n]+') do
  local min, sec, frac, lyric = raw:match('^%s*%[(%d+):(%d%d)%.?(%d*)%]%s*(.*)$')
  if min and lyric and lyric ~= '' then
    local fraction = tonumber('0.' .. (frac or '')) or 0
    lines[#lines+1] = {time=tonumber(min)*60+tonumber(sec)+fraction, text=lyric}
  elseif not raw:match('^%s*%[') and raw:match('%S') then
    lines[#lines+1] = {time=fallback, text=raw}; fallback = fallback + 4
  end
end
if #lines == 0 then reaper.ShowMessageBox('O arquivo não contém linhas de letra.', 'SIMPLESVS', 0); return end
table.sort(lines, function(a,b) return a.time < b.time end)

local project = 0
local track
for i=0,reaper.CountTracks(project)-1 do
  local candidate = reaper.GetTrack(project, i)
  local _, name = reaper.GetSetMediaTrackInfo_String(candidate, 'P_NAME', '', false)
  if name == 'SIMPLESVS Lyrics' then track = candidate; break end
end
reaper.Undo_BeginBlock2(project)
if not track then
  reaper.InsertTrackAtIndex(reaper.CountTracks(project), true)
  track = reaper.GetTrack(project, reaper.CountTracks(project)-1)
  reaper.GetSetMediaTrackInfo_String(track, 'P_NAME', 'SIMPLESVS Lyrics', true)
end
reaper.SetMediaTrackInfo_Value(track, 'B_MAINSEND', 0)
local finish = lines[#lines].time + 10
local item = reaper.CreateNewMIDIItemInProj(track, 0, finish, false)
local take = reaper.GetActiveTake(item)
if take then
  for _, line in ipairs(lines) do
    local ppq = reaper.MIDI_GetPPQPosFromProjTime(take, line.time)
    reaper.MIDI_InsertTextSysexEvt(take, false, false, ppq, 5, line.text)
  end
  reaper.MIDI_Sort(take)
end
reaper.UpdateArrange()
reaper.Undo_EndBlock2(project, 'SIMPLESVS: importar letras para MIDI', -1)
reaper.Main_OnCommand(40153, 0) -- abrir o editor MIDI do item ativo
