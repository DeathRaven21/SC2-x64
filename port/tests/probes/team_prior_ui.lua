-- Local harness. Use only with the private laboratory profile.
-- Supply the path of a disposable test copy. Keep the original outside the test profile.
local WARMFILE="PATH_TO_PRIVATE_COPY"
local WARMTICK=5900
local prev=OnSync
local emitted=false
local late=false
local loaded=false
local issued=false
local done=false
function OnSync()
    prev()
    local t=GameTick()
    if t<1 then return end
    if not emitted then
        emitted=true
        late=t>=5900
        LOG("SC2WARM ENTER "..tostring(t).." action "..type(LoadSavedGame))
        SetGameSpeed(10)
    end
    if late then
        if not loaded then
            loaded=true
            LOG("SC2LAB UI "..tostring(t))
            SetGameSpeed(10)
        end
        if t>=6071 and not done then
            done=true
            LOG("SC2LAB FINISH "..tostring(t))
            ExitApplication()
        end
    elseif t>=WARMTICK and not issued then
        issued=true
        LOG("SC2WARM ASK "..tostring(t))
        if type(LoadSavedGame)=="function" then
            local ok,val=pcall(LoadSavedGame,WARMFILE)
            LOG("SC2WARM RESULT "..tostring(ok).." "..tostring(val))
        else
            ExitApplication()
        end
    elseif t>WARMTICK+70 and not done then
        done=true
        LOG("SC2WARM MISSING "..tostring(t))
        ExitApplication()
    end
end
