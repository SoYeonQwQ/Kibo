-- Run with a stock Lua runtime. Game access is replaced only at the scan boundary.
assert(loadfile('src/lua/capture.lua'))()
local S = __kibo_capture
assert(type(S.setInputs) == 'function', 'capture inputs need a separate change-only update')
local points = {}
for i = 1, 600 do points[i] = string.format('pet%d|%d|0|0|%d|map', i, i, i) end
points = table.concat(points, '\n')
S.setInputs('pet1\npet2', points, '100,200')
assert(#S.points == 600 and #S.wanted == 2 and S.allowBalls[100])
local parsed, wanted, balls = S.points, S.wanted, S.allowBalls
for i = 1, 100 do S.setInputs(nil, nil, nil) end
assert(S.points == parsed and S.wanted == wanted and S.allowBalls == balls)
S.setInputs('pet1\npet2', points, '100,200')
assert(S.points == parsed and S.wanted == wanted and S.allowBalls == balls)
S.toastFiltered = true
local function tick(targets, data)
  return S.tick(0,35,5,12,true,15,true,false,targets,data,0,0,0,1.5,3,false,'100,200',true,true)
end
assert(type(tick(nil,nil)) == 'string')
assert(S.points == parsed and S.wanted == wanted and S.allowBalls == balls)
S.killing, S.retry = {entity_id=12, tries=1}, {entity_id=13, tries=1, at=10}
S.stop()
assert(S.killing == nil and S.retry == nil, 'stop must discard pending kill and retry work')
S.setInputs(nil, nil, nil)
assert(#S.wanted == 2, 're-enabling must preserve configured targets')
S.setInputs('', '', '')
assert(#S.points == 0 and #S.wanted == 0 and S.allowAllBalls)

local function upvalue(fn, name, value)
  for i = 1, 100 do
    local key, old = debug.getupvalue(fn, i)
    if not key then break end
    if key == name then
      if value ~= nil then debug.setupvalue(fn, i, value) end
      return old
    end
  end
  error('missing upvalue ' .. name)
end
S.killing, S.retry = {entity_id=12}, {entity_id=13}
S.reset()
assert(S.killing == nil and S.retry == nil, 'reset must discard pending kill and retry work')
local scan = upvalue(S.snapshot, 'scanNear')
local rowFromHandle = upvalue(scan, 'rowFromHandle')
local specialKind = upvalue(rowFromHandle, 'specialKind')
assert(specialKind({IsFlash=true}) == '闪光')
assert(specialKind({ColorfulId=1}) == '异色')
assert(specialKind({SpecialValue=1}) == '星彩')
local expectedSpecial = {'异色', '闪光', '闪光异色', '星彩', '闪光星彩'}
for kind, expected in ipairs(expectedSpecial) do
  assert(specialKind({SpecialTypeParam=kind}) == expected,
    'SpecialTypeParam ' .. kind .. ' should map to ' .. expected)
end
assert(specialKind({}) == nil)
local clock, city, built = 0, 1, 0
local list = { Count = 125 }
for i = 0, 124 do list[i] = i end
upvalue(scan, 'now', function() return clock end)
upvalue(scan, 'worldId', function() return city end)
upvalue(scan, 'playerPosition', function() return {x=0,y=0,z=0} end)
upvalue(scan, 'entityManager', function() return {GetAllMonsters=function() return list end} end)
upvalue(scan, 'entityOf', function(id) return {}, {GetPosition=function() return {x=id,y=0,z=0} end} end)
upvalue(scan, 'rowFromHandle', function(id)
  built = built + 1
  return {name='pet'..id, entity_id=id+1, pet_id=0, x=id,y=0,z=0,distance=id}
end)
S.scanCache, S.scanJob = {}, nil
local rows
for i = 1, 100 do
  local before = built
  rows = scan(200)
  assert(built-before <= 4, 'one scan slice built too many expensive rows')
  clock = clock + 0.01
  if not S.scanJob then break end
end
assert(not S.scanJob, 'incremental scan did not finish')
local found = false
for _, row in ipairs(rows) do if row.entity_id == 125 then found = true end end
assert(found, 'objects after the former first-60 limit must be discoverable')
clock = clock + 3
scan(200)
assert(S.scanJob, 'refresh should run incrementally')
city = 2
list = {Count=1, [0]=42}
rows = scan(200)
assert(#rows == 1 and rows[1].entity_id == 43, 'previous-world rows leaked')
-- A late live target must be found before selecting a distant static point.
list = {Count=40}
for i = 0, 39 do list[i] = i end
local em = {GetAllMonsters=function() return list end, ControllingHeroEntity=-1}
local function position(i) return {x=i==20 and 10 or 1000, y=0, z=0} end
upvalue(scan, 'now', function() return 10 end)
upvalue(scan, 'worldId', function() return 1 end)
upvalue(scan, 'entityManager', function() return em end)
upvalue(scan, 'entityOf', function(i) return {}, {GetPosition=function() return position(i) end} end)
upvalue(scan, 'rowFromHandle', function(i)
  return {name='pet_target', entity_id=i+1, pet_id=0, uuid='u'..i,
    x=position(i).x, y=0, z=0, distance=position(i).x, dex=0, catchable=true}
end)
upvalue(S.tick, 'advanceCapture', function() return nil end)
S.world = 1
S.scanCache, S.scanJob, S.snapCache = {}, nil, {}
S.visited, S.cooldown = {}, {}
S.target, S.phase = nil, 'idle'
S.setInputs('pet_target', 'other_spawn|500|0|0|1|map', '')
local function tickMap()
  return S.tick(1,35,5,12,true,15,true,false,nil,nil,0,0,1,0,0,false,'',true,true)
end
local result = tickMap()
assert(S.scanJob and S.scanJob.index == 16)
assert(not result:match('^goto|'), 'unfinished local scan must wait before static-point fallback')
while S.scanJob do scan(120) end
result = tickMap()
assert(result == 'goto|10.00|0.00|0.00', result)

S.scanCache, S.scanJob = {}, nil
S.target, S.phase = nil, 'idle'
result = tick(nil, nil)
assert(S.scanJob and not result:match('^goto|'), 'nearby mode must finish scanning before teleporting')
while S.scanJob do scan(150) end
result = tick(nil, nil)
assert(result == 'goto|10.00|0.00|0.00', result)

S.scanCache, S.scanJob = {}, nil
S.visited = {}
local point = {name='pet_target', object_id=1, x=0, y=0, z=0}
S.target, S.phase, S.arrived_at = point, 'acquire', 0
result = tickMap()
assert(S.scanJob and S.target == point, 'acquisition must wait for a complete scan')
assert(next(S.visited) == nil, 'an unfinished scan must not mark the point visited')

local ballInventory = upvalue(S.snapshot, 'ballInventory')
local inventoryTime = 100
local inventoryCounts = {[1000001] = 3}
local bag = {getItemNumByItemId=function(_, id) return inventoryCounts[id] or 0 end}
upvalue(ballInventory, 'now', function() return inventoryTime end)
upvalue(ballInventory, 'world', function() return {BagMgr=bag} end)
S.setInputs(nil, nil, '')
S.ballOverride = 0
S.ballCache, S.cardProbe = {}, nil
local balls = ballInventory()
assert(#balls == 1 and balls[1].id == 1000001 and balls[1].count == 3)
inventoryCounts[1000001] = 0
inventoryTime = 131
balls = ballInventory()
assert(#balls == 0, 'fallback inventory must refresh depleted card counts')
inventoryCounts[1000002] = 2
S.setInputs(nil, nil, '1000002')
inventoryTime = 132
balls = ballInventory()
assert(#balls == 1 and balls[1].id == 1000002 and balls[1].count == 2,
  'fallback inventory must discover a newly selected card ID')
inventoryCounts[1000002] = 0
inventoryCounts[1000003] = 1
S.setContext(0, 1000003, 0, '1000002', false)
inventoryTime = 133
balls = ballInventory()
assert(#balls == 1 and balls[1].id == 1000003 and balls[1].count == 1,
  'fallback inventory must discover a newly selected manual card ID')
print('capture performance regressions passed')
