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
S.mode = 'map'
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
assert(#balls == 2 and balls[1].id == 1000001 and balls[1].count == 3
  and balls[2].id == 1000091 and balls[2].count == 0,
  'the fallback should show the flash card even when its count is zero')
inventoryCounts[1000001] = 0
inventoryTime = 131
balls = ballInventory()
assert(#balls == 0, 'fallback inventory must refresh depleted card counts')
inventoryCounts[1000002] = 2
S.setInputs(nil, nil, '1000002')
inventoryTime = 132
balls = ballInventory()
assert(#balls == 2 and balls[1].id == 1000002 and balls[1].count == 2
  and balls[2].id == 1000091 and balls[2].count == 0,
  'fallback inventory must discover a newly selected card ID')
inventoryCounts[1000002] = 0
inventoryCounts[1000003] = 1
S.setContext(0, 1000003, 0, '1000002', false)
inventoryTime = 133
balls = ballInventory()
assert(#balls == 2 and balls[1].id == 1000003 and balls[1].count == 1
  and balls[2].id == 1000091 and balls[2].count == 0,
  'fallback inventory must discover a newly selected manual card ID')
print('capture performance regressions passed')

-- PR20 shares the old call prefix: retain rules and separate each mode's settings.
local function tickNew(mode, data)
  return S.tick(mode,35,5,12,true,15,true,false,'pet_target',data,0,0,1,0,0,false,'',true,true,
    false,false,false,true,true,false,true,true,8,2,18,
    600,true,30,0.5,10,true,true,false,false,550,200,false,80,10,true,7,true)
end
S.stop()
S.pointMode, S.spotInput = nil, nil
tickNew(6,'P|10|20|30\nP|40|50|60')
assert(S.mode=='kill' and #S.spotPoints==2 and S.spotPoints[1].y==20,
  'kill mode must receive recorded points as well as spot mode')
assert(S.skipSpecial and S.specialMask==8 and S.killRadius==80 and S.killHits==7,
  'PR19 rules and separate PR20 kill parameters must retain their call positions')
local spots=S.spotPoints
tickNew(6,nil)
assert(S.spotPoints==spots,'unchanged spot input must not allocate a new point list each tick')
tickNew(1,'pet_target|10|0|0|1|map')
assert(S.killRadius==18 and S.killHits==2,'map kill settings must be independent from spot kill settings')
tickNew(4,'pet_target|10|0|0|1|map\nW|4|5|6')
assert(S.waitPoint and S.waitPoint.y==5 and S.ignoreDex,'list mode must parse its waiting point')
local waitPoint=S.waitPoint
tickNew(4,nil)
assert(S.waitPoint==waitPoint,'nil updates must preserve the configured waiting point')
S.stop()
S.setInputs(nil, 'pet_target|10|0|0|1|map\nW|7|8|9', nil)
tickNew(4,nil)
assert(S.waitPoint and S.waitPoint.y==8,
  'snapshot input updates must refresh a waiting point before resuming the same mode')
tickNew(6,'P|10|20|30')
S.stop()
S.setInputs(nil,'P|40|50|60',nil)
tickNew(6,nil)
assert(#S.spotPoints==1 and S.spotPoints[1].y==50,
  'snapshot input updates must refresh recorded points before resuming the same mode')
S.setInputs(nil,'',nil)
tickNew(6,nil)
assert(#S.spotPoints==0,'deleting all points must discard the previous route')
print('capture PR20 mode contracts passed')

local spotTick = upvalue(S.tick, 'spotTick')
local realSpotScan = upvalue(spotTick, 'scanNear')
S.spotPoints, S.killMode = {{x=0,y=0,z=0}}, false
S.spotRound = {stops=S.spotPoints,index=1,phase='settle',settleUntil=0,
  caught={},givenUp={},attempts={},jobs={}}
upvalue(spotTick,'scanNear',function() S.scanJob={}; return {} end)
local origin={x=0,y=0,z=0}
spotTick(origin,{'pet_target'})
assert(S.spotRound and S.spotRound.index==1 and S.spotRound.phase=='settle',
  'spot mode must finish incremental scanning before skipping a stop')
S.spotRound.phase='capture'
spotTick(origin,{'pet_target'})
assert(S.spotRound and S.spotRound.index==1,
  'post-capture scan must finish before leaving a stop')
S.scanJob=nil
S.killMode, S.groupKill=true,true
S.spotRound.phase='settle'
upvalue(spotTick,'nameAllowed',function() return true end)
upvalue(spotTick,'scanNear',function() return {{uuid='11',entity_id=11,name='pet_target',name_known=true,distance=0}} end)
spotTick(origin,{'pet_target'})
assert(S.killing and S.killing.tries==0,'group kill jobs need an initialized hit counter')
S.killing, S.killQueue=nil,nil
upvalue(spotTick,'scanNear',realSpotScan)
print('capture PR20 asynchronous spot contracts passed')

-- Stopping must invalidate the objects retained by delayed network callbacks.
local pendingJob={stage='card'}
S.resumeTimer=true
S.enabled=true
S.spotRound={index=2,phase='capture',jobs={pendingJob}}
S.stop()
assert(pendingJob.stage=='cancelled' and #S.spotRound.jobs==0 and not S.enabled,
  'stop must invalidate in-flight spot jobs while preserving route progress')
local resetJob={stage='pet'}
S.spotRound.jobs={resetJob}
S.reset()
assert(resetJob.stage=='cancelled' and not S.spotRound,
  'reset must invalidate callbacks and start a fresh spot round')
print('capture PR20 cancellation contracts passed')

local submitSpot = upvalue(spotTick, 'spotSubmitJob')
local pickBall = upvalue(submitSpot, 'pickBall')
upvalue(submitSpot, 'protoIds', function()
  return {CSProtoCatchPetCard=11223, CSProtoCatchPet=10714, CSProtoCatchPetPlayOver=11224}
end)
upvalue(submitSpot, 'world', function()
  return {BagMgr={getItemNumByItemId=function() return 1 end}}
end)
upvalue(submitSpot, 'GG', function() return nil end)
upvalue(submitSpot, 'itemName', function() return 'flash card' end)
upvalue(pickBall, 'catchManager', function() return nil end)
upvalue(pickBall, 'ballInventory', function() return {{id=1000091,count=1}} end)
local submitted
upvalue(submitSpot, 'send', function(_, _, payload) submitted=payload end)
S.allowAllBalls, S.allowBalls = false, {[1000091]=true}
S.ballOverride, S.ballFallback = 1000091, 0
local shinyJob={uuid='11',special='闪光'}
submitSpot(shinyJob)
assert(shinyJob.stage=='card' and submitted and submitted.item_id==1000091,
  'spot capture must pass target traits when selecting a flash-only card')
submitted=nil
local normalJob={uuid='12'}
submitSpot(normalJob)
assert(normalJob.stage=='failed' and submitted==nil,
  'flash-only cards must remain unavailable for ordinary spot targets')
print('capture PR20 spot card contracts passed')

local rescanRadius
S.killMode, S.killRadius, S.spotRadius = true, 25, 30
S.recordSpecialOnly, S.skipSpecial, S.scanJob = false, false, nil
S.spotRound={stops={{x=0,y=0,z=0}},index=1,phase='capture',settleUntil=100,
  caught={},givenUp={},attempts={},jobs={}}
upvalue(spotTick, 'scanNear', function(radius)
  rescanRadius=radius
  return {
    {uuid='21',entity_id=21,name='pet_target',name_known=true,distance=10},
    {uuid='22',entity_id=22,name='pet_target',name_known=true,special='闪光',boss=true,distance=10},
    {uuid='23',entity_id=23,name='pet_target',name_known=true,special='闪光',distance=28},
  }
end)
spotTick(origin, {'pet_target'})
assert(rescanRadius==25 and #S.spotRound.jobs==0,
  'kill-mode rescans must retain the kill radius and capture only non-boss special targets')
assert(S.spotRound.phase=='settle',
  'kill mode must resume killing ordinary targets after special capture finishes')
print('capture PR20 kill rescan contracts passed')
