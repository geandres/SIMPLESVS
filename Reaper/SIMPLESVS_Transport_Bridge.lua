-- SIMPLESVS bridge: handles transport and editor commands sent by the VST3.
local appdata = os.getenv("APPDATA") or ""
local folder = appdata .. "\\SIMPLESVS"
local command_file = folder .. "\\transport.txt"
local log_file = folder .. "\\bridge.log"
local scripts = reaper.GetResourcePath() .. "/Scripts"
local function log(message)
  local f=io.open(log_file,"a")
  if f then f:write(os.date("%Y-%m-%d %H:%M:%S ") .. tostring(message) .. "\n");f:close() end
end
local function read_file(path)
  local f = io.open(path, "rb"); if not f then return nil end
  local s = f:read("*a"); f:close(); return s
end
local function file_exists(path)
  local f=io.open(path,"rb");if not f then return false end;f:close();return true
end
local function lyrics_track()
  local _, count = reaper.CountTracks(0)
  for i=0,count-1 do
    local tr = reaper.GetTrack(0,i)
    local _, name = reaper.GetSetMediaTrackInfo_String(tr,"P_NAME","",false)
    if name == "SIMPLESVS Lyrics" then return tr end
  end
  local index = reaper.CountTracks(0); reaper.InsertTrackAtIndex(index,true)
  local tr = reaper.GetTrack(0,index)
  reaper.GetSetMediaTrackInfo_String(tr,"P_NAME","SIMPLESVS Lyrics",true)
  return tr
end
local function lrc_to_midi()
  local text=read_file(folder .. "\\lyrics.lrc"); if not text then return end
  local tr=lyrics_track(); local item,take
  for i=0,reaper.CountTrackMediaItems(tr)-1 do
    local candidate=reaper.GetTrackMediaItem(tr,i)
    local candidateTake=reaper.GetActiveTake(candidate)
    if candidateTake and reaper.TakeIsMIDI(candidateTake) then item,take=candidate,candidateTake;break end
  end
  if not take then
    local endTime=reaper.GetProjectLength(0)
    if endTime<=0 then endTime=600 end
    item=reaper.CreateNewMIDIItemInProj(tr,0,endTime,true)
    take=item and reaper.GetActiveTake(item)
  end
  if not take or not reaper.TakeIsMIDI(take) then log("LYRICS: não foi possível criar/obter item MIDI");return end
  -- Delete only text metadata; preserve MIDI notes and avoid replacing the raw event stream.
  reaper.Undo_BeginBlock2(0)
  local _, _, _, textCount = reaper.MIDI_CountEvts(take)
  for i=textCount-1,0,-1 do reaper.MIDI_DeleteTextSysexEvt(take,i) end
  local evts={}; local pos=0
  for mm,ss,ff,lyric in text:gmatch("%[(%d+):(%d%d)[%.:](%d+)%]([^\r\n]*)") do
    local frac=tonumber(ff)/(10^#ff)
    local sec=tonumber(mm)*60+tonumber(ss)+frac
    local ppq=reaper.MIDI_GetPPQPosFromProjTime(take,sec)
    evts[#evts+1]={ppq,lyric}
  end
  table.sort(evts,function(a,b)return a[1]<b[1]end)
  for _,e in ipairs(evts) do reaper.MIDI_InsertTextSysexEvt(take,false,false,e[1],5,e[2]) end
  reaper.MIDI_Sort(take)
  reaper.UpdateArrange()
  reaper.Undo_EndBlock2(0,"SIMPLESVS: atualizar faixa de letras",-1)
  log("LYRICS: inseridos " .. #evts .. " eventos de letra")
end
local function handle(line)
  local cmd,when,arg=line:match("([^|]+)|(%d+)|?(.*)")
  if not cmd or math.abs(os.time()*1000-tonumber(when))>15000 then return end
  if cmd=="PLAY" then reaper.OnPlayButton()
  elseif cmd=="STOP" then reaper.OnStopButton()
  elseif cmd=="SEEK" then local t=tonumber(arg); if t then reaper.SetEditCurPos(t,true,true); reaper.OnPlayButton() end
  elseif cmd=="LYRICS" then lrc_to_midi()
  elseif cmd=="TRANSPOSE" then
    local n=tonumber(arg) or 0; local excluded={"drum","percussion","perc","click","no-transpose","nao transpor"}
    reaper.Undo_BeginBlock2(0)
    for ti=0,reaper.CountSelectedTracks(0)-1 do
      local tr=reaper.GetSelectedTrack(0,ti);local _,name=reaper.GetSetMediaTrackInfo_String(tr,"P_NAME","",false);name=name:lower()
      local skip=false;for _,word in ipairs(excluded) do if name:find(word,1,true) then skip=true end end
      if not skip then for j=0,reaper.CountTrackMediaItems(tr)-1 do
        local item=reaper.GetTrackMediaItem(tr,j)
        for k=0,reaper.CountTakes(item)-1 do local take=reaper.GetTake(item,k)
          if take and not reaper.TakeIsMIDI(take) then reaper.SetMediaItemTakeInfo_Value(take,"D_PITCH",reaper.GetMediaItemTakeInfo_Value(take,"D_PITCH")+n) end
        end
      end end
    end
    reaper.UpdateArrange()
    reaper.Undo_EndBlock2(0,"SIMPLESVS: transpor takes selecionados",-1)
  elseif cmd=="SETLIST" then dofile(scripts .. "/SIMPLESVS_Setlist_Regions.lua")
  elseif cmd=="TRANSCRIBE" or cmd=="STEMS" then
    local item=reaper.GetSelectedMediaItem(0,0)
    local take=item and reaper.GetActiveTake(item)
    local src=take and reaper.GetMediaItemTake_Source(take)
    local filename=src and reaper.GetMediaSourceFileName(src,"")
    local root=appdata .. "\\SIMPLESVS"
    if not filename or filename=="" then reaper.ShowMessageBox("Selecione um item de áudio no REAPER.","SIMPLESVS",0);return end
    local py=root .. "\\venv\\Scripts\\python.exe"
    local script=root .. "\\Tools\\" .. (cmd=="TRANSCRIBE" and "transcribe_local.py" or "separate_stems.py")
    local output=root .. (cmd=="TRANSCRIBE" and "\\transcript.lrc" or "\\Stems")
    local mode=cmd=="STEMS" and (arg=="all" and "six" or arg) or nil
    if not file_exists(py) then reaper.ShowMessageBox("Não encontrei o Python do SIMPLESVS. Rode Tools/setup-ai.ps1 novamente.","SIMPLESVS",0);log("IA: Python não existe: "..py);return end
    if not file_exists(script) then reaper.ShowMessageBox("Não encontrei o script de IA. Rode o instalador ReaScript do SIMPLESVS novamente.","SIMPLESVS",0);log("IA: script não existe: "..script);return end
    local logPath=root .. (cmd=="TRANSCRIBE" and "\\transcribe.log" or "\\stems.log")
    local command='start "" /B "'..py..'" "'..script..'" "'..filename..'" --output "'..output..'" --device cpu > "'..logPath..'" 2>&1'
    if mode then command=command..' --mode "'..mode..'"' end
    local ok=os.execute(command)
    log(cmd .. ": solicitado para " .. filename .. "; os detalhes ficam em " .. logPath)
    if ok==nil or ok==false then reaper.ShowMessageBox("Falha ao iniciar a ferramenta. Consulte %APPDATA%\\SIMPLESVS\\bridge.log.","SIMPLESVS",0);log("IA: os.execute falhou: "..tostring(ok)) end
  end
end
local function loop()
  local line=read_file(command_file)
  if line then
    os.remove(command_file)
    local ok,err=pcall(handle,line)
    if not ok then log("ERRO no comando " .. line .. ": " .. tostring(err)) end
  end
  reaper.defer(loop)
end
loop()
