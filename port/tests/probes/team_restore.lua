-- Private offline skirmish observation. No input or persistent data.
local function observe()
    local emit=SC2_TEST_LOG or LOG
    local first=GetGameTick()
    local last=-1
    -- The late match has about 700 living units. Send several complete
    -- observations per PC log call and never carry a batch across ticks.
    local pack = not SC2_TEST_LOG and first==18010
    local batch,bytes={},0
    local function flush()
        if bytes==0 then return end
        emit('SC2TEAMBATCH '..table.getn(batch)..' '..table.concat(batch,'|'))
        batch,bytes={},0
    end
    local function unitRecord(line)
        if not pack then
            emit(line)
            return
        end
        local size=string.len(line)+1
        if bytes+size>850 then flush() end
        table.insert(batch,line)
        bytes=bytes+size
    end
    -- Record the simulation tick of each dialogue request and completed reply.
    -- A post-load factory may already have completed earlier dialogue.
    if ScenarioInfo and ScenarioInfo.type=="campaign" then
        local old=ResetSyncTable
        local completed={}
        for name,done in pairs(ScenarioInfo.DialogueFinished or {}) do
            if done then completed[name]=true end
        end
        emit("SC2FILM BEGIN "..tostring(first))
        function ResetSyncTable()
            local t=GetGameTick()
            if t>first and t<=first+160 then
                local clip=Sync and Sync.PlayMFDMovie
                if clip then
                    emit("SC2FILM PLAY "..t.." "..clip.ID.." "..string.format("%.5f",clip.duration).." "..clip.movie)
                end
                for name,done in pairs(ScenarioInfo.DialogueFinished or {}) do
                    if done and not completed[name] then
                        completed[name]=true
                        emit("SC2FILM FINISH "..t.." "..name)
                    end
                end
                if t==first+160 then emit("SC2FILM END "..t) end
            end
            old()
        end
    end
    local function state()
        local tick=GetGameTick()
        if tick==last then return end
        last=tick
        local count=0
        for army,brain in ipairs(ArmyBrains) do
            local units=brain:GetListOfUnits(categories.ALLUNITS,false) or {}
            for _,u in pairs(units) do
                if not u:IsDead() then
                    local p=u:GetPosition()
                    local x,y,z=u:GetVelocity()
                    local q=u:GetDetailedCommandQueue()
                    local a={string.format("SC2TEAMS U %d %d %d %s %.9g %.9g %.9g %.9g %.9g %.9g %.9g %d",
                        tick,army,u:GetEntityId(),u:GetUnitId(),p[1],p[2],p[3],x,y,z,u:GetHealth(),table.getn(q))}
                    for _,o in ipairs(q) do
                        local pos=o.position or {0,0,0}
                        table.insert(a,string.format(" %s %.9g %.9g %.9g",o.type or "-",pos[1],pos[2],pos[3]))
                    end
                    unitRecord(table.concat(a,""))
                    count=count+1
                end
            end
        end
        flush()
        emit(string.format("SC2TEAMS T %d %d %d",tick,table.getn(ArmyBrains),count))
    end
    state()
    ForkThread(function()
        while GetGameTick()<=first+160 do
            state()
            WaitTicks(2)
        end
        emit("SC2TEAMS END "..tostring(GetGameTick()))
    end)
end
if SC2_TEST_LOG then
    observe()
else
    local previous=OnPostLoad
    function OnPostLoad()
        previous()
        LOG("SC2LAB LOAD "..tostring(GetGameTick()))
        observe()
    end
end
