-- @description SIMPLESVS: setlist por regiões com transição automática
-- @version 1.0
-- @author SIMPLESVS
-- @about Selecione uma região na lista; ao terminar, a próxima inicia após a pausa definida.

local gap = tonumber(reaper.GetExtState('SIMPLESVS', 'setlist_gap')) or 2
local regions = {}
local function refresh()
  regions = {}
  local _, markers, regs = reaper.CountProjectMarkers(0)
  for i=0,markers+regs-1 do
    local retval, isrgn, pos, rgnend, name, idx = reaper.EnumProjectMarkers(i)
    if retval and isrgn then regions[#regions+1] = {start=pos, finish=rgnend, name=name, id=idx} end
  end
  table.sort(regions, function(a,b) return a.start < b.start end)
end
refresh()
if #regions == 0 then reaper.ShowMessageBox('Adicione regiões ao projeto do REAPER para montar o setlist.', 'SIMPLESVS', 0); return end

local selected, playingSet, transitionToken, closed = 1, false, 0, false
local function startRegion(index)
  if not regions[index] then return end
  if (reaper.GetPlayState() & 1) == 1 then reaper.Main_OnCommand(1016, 0) end
  transitionToken = transitionToken + 1
  selected = index
  reaper.GetSet_LoopTimeRange(true, false, regions[index].start, regions[index].finish, false)
  reaper.SetEditCurPos(regions[index].start, true, false)
  reaper.Main_OnCommand(1007, 0)
  playingSet = true
end
local scroll, previousMouse, previousWheel = 0, 0, 0
local function draw()
  gfx.set(0.08,0.09,0.12,1); gfx.rect(0,0,gfx.w,gfx.h,1)
  gfx.set(1,1,1,1); gfx.x=18; gfx.y=12; gfx.drawstr('SIMPLESVS  |  SETLIST POR REGIÕES')
  gfx.x=18; gfx.y=40; gfx.drawstr(('Pausa entre faixas: %.1f s  (- / +)'):format(gap))
  local visibleRows = math.max(1, math.floor((gfx.h-140)/30))
  for row=1,visibleRows do
    local i = row + scroll
    local r = regions[i]
    if not r then break end
    local y=76+(row-1)*30
    if i==selected then gfx.set(0.18,0.45,0.75,1) else gfx.set(0.14,0.16,0.21,1) end
    gfx.rect(12,y,gfx.w-24,26,1); gfx.set(1,1,1,1); gfx.x=20; gfx.y=y+5
    gfx.drawstr(('%02d  %s'):format(i, r.name ~= '' and r.name or ('Região '..i)))
  end
  gfx.set(0.12,0.50,0.38,1); gfx.rect(12,gfx.h-48,120,34,1)
  gfx.set(1,1,1,1); gfx.x=42; gfx.y=gfx.h-39; gfx.drawstr('TOCAR')
  gfx.set(0.45,0.18,0.18,1); gfx.rect(142,gfx.h-48,120,34,1)
  gfx.x=177; gfx.y=gfx.h-39; gfx.drawstr('PARAR')
end
local function loop()
  local ch=gfx.getchar()
  if ch < 0 or ch == 27 then closed=true; transitionToken=transitionToken+1; gfx.quit(); return end
  if ch == 43 or ch == 61 then gap=math.min(30,gap+0.5); reaper.SetExtState('SIMPLESVS','setlist_gap',tostring(gap),true) end
  if ch == 45 then gap=math.max(0,gap-0.5); reaper.SetExtState('SIMPLESVS','setlist_gap',tostring(gap),true) end
  if gfx.mouse_wheel ~= previousWheel then
    scroll = math.max(0, math.min(math.max(0,#regions-math.floor((gfx.h-140)/30)), scroll + (gfx.mouse_wheel > previousWheel and -2 or 2)))
    previousWheel = gfx.mouse_wheel
  end
  if (gfx.mouse_cap & 1) == 1 and previousMouse == 0 then
    local row=math.floor((gfx.mouse_y-76)/30)+1+scroll
    if row>=1 and row<=#regions then selected=row end
    if gfx.mouse_y>gfx.h-50 and gfx.mouse_x<135 then startRegion(selected) end
    if gfx.mouse_y>gfx.h-50 and gfx.mouse_x>=142 and gfx.mouse_x<265 then
      reaper.Main_OnCommand(1016,0); playingSet=false; transitionToken=transitionToken+1
    end
  end
  previousMouse = gfx.mouse_cap & 1
  local state=reaper.GetPlayState()
  if playingSet and (state & 1) == 1 and reaper.GetPlayPosition() >= regions[selected].finish then
    reaper.Main_OnCommand(1016, 0)
    playingSet=false
    local nextIndex=selected+1
    if nextIndex<=#regions then
      transitionToken=transitionToken+1
      local token=transitionToken
      local untilTime=reaper.time_precise()+gap
      local function waitGap()
        if closed or token~=transitionToken then return end
        if reaper.time_precise()>=untilTime then startRegion(nextIndex) else reaper.defer(waitGap) end
      end
      waitGap()
    end
  end
  draw(); gfx.update(); reaper.defer(loop)
end
gfx.init('SIMPLESVS Setlist', 420, math.min(620,120+#regions*30), 0)
loop()
