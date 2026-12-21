#pragma once

namespace animtest {
// Build the flat C++ input from literal state tables. Give a name its zero-based
// ID when first encountered, including forward references in transitions. Use
// the VM's iteration order and validate every target before the native load.
constexpr auto FlattenTree=R"lua(
local ids,states,nextId={},{},0
local function intern(name)
    if ids[name]==nil then
        ids[name]=nextId
        nextId=nextId+1
    end
    return ids[name]
end
local function visit(nodes,parent)
    for name,node in pairs(nodes) do
        local id=intern(name)
        local list={}
        for event,destination in pairs(node.transitions or {}) do
            list[#list+1]={EventName=event,TargetStateID=intern(destination.TargetStateID)}
        end
        assert(node.type)
        states[id+1]={StateName=name,StateID=id,ParentID=parent,Transitions=list,
                      NodeType=node.type,NodeData=node.data}
        if node.children then visit(node.children,id) end
    end
end
visit(input.AnimTreeStates,-1)
for name,id in pairs(ids) do assert(states[id+1] and states[id+1].StateName==name) end
input.StartStateID=assert(ids[input.StartStateID])
input.AnimTreeStates=states
)lua";
} // namespace animtest
