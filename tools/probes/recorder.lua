-- Game recorder: runs inside the real game (python tools\cb.py sim -f tools\probes\recorder.lua) or our engine
-- (SC2_SIM_EVAL=<this file> sim_test ...). Every REC_EVERY ticks it LOGs one line per army and per unit:
--   REC E <tick> <army> <mass> <energy> <research> <massIncome> <energyIncome>     (economy)
--   REC U <tick> <army> <id> <bp> <x> <z> <hp> <maxhp> <frac> <state>               (units; frac = built fraction)
--   REC N <tick> <army> <id> <bp>                                                    (a unit seen for the first time)
--   REC D <tick> <id>                                                                (a unit gone since the last sample)
-- tools\rec.py turns the log into build orders / counts / economy curves and compares two recordings.
-- Settings (globals, set before running): REC_EVERY (ticks, default 10), REC_UNITS (false = only N/D/E lines).
-- Stop with: REC_STOP = true
REC_EVERY = REC_EVERY or 10
if REC_UNITS == nil then REC_UNITS = true end
REC_STOP = false
local function num(v) return v and string.format('%.1f', v) or '-' end
local function econ(b, kind, what)
  local ok, v = pcall(function() return b[what](b, kind) end)
  if ok then return v end
end
local function states(u)
  local s = ''
  for _, st in {'Moving', 'Building', 'Attacking', 'Upgrading', 'Reclaiming', 'Guarding', 'Patrolling', 'Busy', 'Idle'} do
    local ok, r = pcall(function() return u:IsUnitState(st) end)
    if ok and r then s = s .. string.sub(st, 1, 2) end
  end
  if s == '' then s = '.' end
  return s
end
REC_SEEN = {}
ForkThread(function()
  LOG('REC START every ' .. REC_EVERY .. ' ticks, tick ' .. GetGameTick())
  while not REC_STOP do
    local t = GetGameTick()
    local now = {}
    for i, b in ArmyBrains do
      LOG(string.format('REC E %d %d %s %s %s %s %s', t, i, num(econ(b, 'MASS', 'GetEconomyStored')), num(econ(b, 'ENERGY', 'GetEconomyStored')),
        num(econ(b, 'RESEARCH', 'GetEconomyStored')), num(econ(b, 'MASS', 'GetEconomyIncome')), num(econ(b, 'ENERGY', 'GetEconomyIncome'))))
      local units = b:GetListOfUnits(categories.ALLUNITS, false) or {}
      for _, u in units do
        if not u:IsDead() then
          local id = u:GetEntityId()
          local bp = u:GetBlueprint().BlueprintId
          now[id] = true
          if not REC_SEEN[id] then REC_SEEN[id] = true; LOG(string.format('REC N %d %d %s %s', t, i, id, bp)) end
          if REC_UNITS then
            local p = u:GetPosition()
            LOG(string.format('REC U %d %d %s %s %.1f %.1f %.0f %.0f %.2f %s', t, i, id, bp, p[1], p[3], u:GetHealth(), u:GetMaxHealth(), u:GetFractionComplete(), states(u)))
          end
        end
      end
    end
    for id, _ in REC_SEEN do
      if not now[id] then LOG(string.format('REC D %d %s', t, id)); REC_SEEN[id] = nil end
    end
    WaitTicks(REC_EVERY)
  end
  LOG('REC STOP tick ' .. GetGameTick())
end)
