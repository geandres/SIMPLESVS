-- @description SIMPLESVS: transpor áudio das faixas selecionadas
-- @version 1.0
-- @author SIMPLESVS
-- @about Ignora nomes com [drums], [percussion], [click] ou [no-transpose].

local ok, input = reaper.GetUserInputs('SIMPLESVS - transposição', 1, 'Semitons (-24 a +24)', '0')
if not ok then return end
local shift = tonumber(input)
if not shift or shift < -24 or shift > 24 or shift ~= math.floor(shift) then
  reaper.ShowMessageBox('Informe um número inteiro entre -24 e +24.', 'SIMPLESVS', 0); return
end
local excluded = {'drum', 'percussion', 'perc', 'click', 'no-transpose', 'nao transpor'}
local function shouldSkip(track)
  local _, name = reaper.GetSetMediaTrackInfo_String(track, 'P_NAME', '', false)
  name = name:lower()
  for _, token in ipairs(excluded) do if name:find(token, 1, true) then return true end end
  return false
end
local count, skipped = 0, 0
reaper.Undo_BeginBlock2(0)
for i=0,reaper.CountSelectedTracks(0)-1 do
  local track = reaper.GetSelectedTrack(0, i)
  if shouldSkip(track) then skipped = skipped + 1 else
    for j=0,reaper.CountTrackMediaItems(track)-1 do
      local item = reaper.GetTrackMediaItem(track, j)
      for k=0,reaper.CountTakes(item)-1 do
        local take = reaper.GetTake(item, k)
        if reaper.TakeIsMIDI(take) == false then
          local pitch = reaper.GetMediaItemTakeInfo_Value(take, 'D_PITCH')
          reaper.SetMediaItemTakeInfo_Value(take, 'D_PITCH', pitch + shift)
          count = count + 1
        end
      end
    end
  end
end
reaper.UpdateArrange()
reaper.Undo_EndBlock2(0, 'SIMPLESVS: transpor takes selecionados', -1)
reaper.ShowConsoleMsg(('SIMPLESVS: %d takes transpostos; %d faixas ignoradas.\n'):format(count, skipped))
