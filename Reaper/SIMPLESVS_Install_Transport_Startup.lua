-- Run once from REAPER Actions. Installs the transport bridge into __startup.lua.
local _, script_path = reaper.get_action_context()
local appdata = os.getenv("APPDATA") or ""
local source = script_path:gsub("SIMPLESVS_Install_Transport_Startup%.lua$", "SIMPLESVS_Transport_Bridge.lua")
local scripts = reaper.GetResourcePath() .. "/Scripts"
local bridge = scripts .. "/SIMPLESVS_Transport_Bridge.lua"
local startup = scripts .. "/__startup.lua"
local function read(path) local f=io.open(path,"rb");if not f then return nil end;local s=f:read("*a");f:close();return s end
local function write(path,data) local f=io.open(path,"wb");if not f then return false end;f:write(data);f:close();return true end
local body=read(source)
if not body then reaper.ShowMessageBox("Não encontrei SIMPLESVS_Transport_Bridge.lua ao lado do instalador.","SIMPLESVS",0);return end
if not write(bridge,body) then reaper.ShowMessageBox("Não consegui instalar o bridge na pasta Scripts do REAPER.","SIMPLESVS",0);return end
local repoRoot=script_path:gsub("Reaper[/\\]SIMPLESVS_Install_Transport_Startup%.lua$","")
local appTools=appdata .. "\\SIMPLESVS\\Tools"
os.execute('mkdir "' .. appTools .. '" 2>nul')
for _,name in ipairs({"transcribe_local.py","separate_stems.py"}) do
  local tool=read(repoRoot .. "/Tools/" .. name)
  if tool then write(appTools .. "\\" .. name,tool) end
end
local setlist=read(repoRoot .. "/Reaper/SIMPLESVS_Setlist_Regions.lua")
if setlist then write(scripts .. "/SIMPLESVS_Setlist_Regions.lua",setlist) end
local existing=read(startup) or ""
local marker="-- SIMPLESVS transport bridge"
if not existing:find(marker,1,true) then
  if existing~="" then write(startup .. ".SIMPLESVS.bak",existing) end
  local path=bridge:gsub("\\","/"):gsub("'","\\'")
  existing=existing .. "\n" .. marker .. "\ndofile('" .. path .. "')\n"
  if not write(startup,existing) then reaper.ShowMessageBox("Não consegui atualizar Scripts/__startup.lua.","SIMPLESVS",0);return end
end
reaper.ShowMessageBox("Bridge instalado. Reinicie o REAPER; ao dar Play, o palco SIMPLESVS abrirá automaticamente.","SIMPLESVS",0)
