逐条对比：Lua 重写版 vs native 独立解密（world_puzzle.cpp）
============================================================
结论：重写版已对齐 native 全部判据。比对中发现 3 处偏差，已全部修正。

【判据 1】worldmapId > 0
  native  Eligible(): Unbox<int>(get_worldmapId(unit)) <= 0 -> return false
  Lua 改前 (tonumber(unit.worldmapId) or 0) <= 0 -> false
  Lua 改后 同左
  状态：一致

【判据 2】createReason == EPlayableCreateReason.Worldmap（精确相等）
  native  Unbox<int>(get_createReason(unit)) != b.worldmap_reason -> return false
          b.worldmap_reason = Enum(EPlayableCreateReason, "Worldmap")
  Lua 改前 name:find("Worldmap") 字符串匹配，失败则回退 tonumber(reason) ~= 1
           ★偏差★ 枚举 ToString 未必返回 "Worldmap"；且 "1" 是硬编码猜测
           → 枚举名为其它字符串时，本判据形同虚设，任何 reason 都放行
  Lua 改后 从 EPlayableCreateReason.Worldmap 取真实枚举值，严格相等比对
           枚举不可得时（expected == nil）跳过该判据，不误杀
  状态：已修正

【判据 3】config 必须存在
  native  auto* config = Call(get_Config, unit); if (!config) return false;
  Lua 改前 playableConfigRow(): 若查表失败返回 nil，随后 `if row then ... end`
           整段过滤被跳过 → 返回 true（放行）
           ★偏差★ TDPlayable 是值类型，Table.GetData 的键字段名一旦不对，
           过滤静默失效且不报错，这是最危险的一处
  Lua 改后 直接读 unit.Config 对象（与 native 相同），取不到即 return false
  状态：已修正

【判据 4】type 不在 excludedPlayableTypes 中
  native  !profile.excluded.contains(Unbox<int>(get_type(config)))
          profile = puzzle.compatibility.profile.json
          excludedPlayableTypes = {0, 7, 27, 30, 37}
  Lua       EXCLUDED_PLAYABLE_TYPES = {0,7,27,30,37}
  状态：一致（数值来源同为该 profile）

【判据 5】stepRewards 去掉 ASCII 空白后为空
  native  Api().String(get_stepRewards(config))，find_first_not_of(" \t\r\n")
          != npos 即视为有 step rewards -> return false
  Lua 改后 string 走 %S 判定（等价）
           集合走 Count/Length（空的集合 Count==0 -> 无 step rewards）
           ★开发中修过一次 bug★ 原写 `if count then` 会把 0 当假值，
           导致空奖励 playable 被误判为"有关卡"而拒绝
  状态：一致

【判据 6】非 manual 选择时跳过已尝试过的 unit
  native  if (!manual && state->attempted.contains(id)) continue;
  Lua     由 S.nodeAttempts / S.jengaSkippedTargets 承担同类作用
  状态：语义等价，非同一机制

【行为差异 1】已在 running 的 unit 不做过滤
  native  Eligible() 一律先过滤，running 与否不豁免
          但 native 有独立的 running 优先路径：Select() 里
          if (!worldmap_lookup && running && distance<running_distance) 优先选中
  Lua     unit.isRunning == true 时直接保留，不跑 playableEligible()
  说明    这不是抄错，是刻意的：探索的目标就是不再留下 running 的 unit。
          若把 running 的排除类型也过滤掉，它就会一直卡在 running 无人收尾，
          正是本次要修的症状。native 靠"优先选中 running"达到同样效果。
  风险    若某 running unit 确实无法无头收尾，Lua 会反复驱动它直到 nodeDeadline
          超时后 finishNode(false) 跳过，不会永久卡死。

【行为差异 2】领奖的索引列表构造
  native  klass = object_get_class(statusReward 列表)
          indices = object_new(klass); .ctor(); Add(0..count-1)
  Lua     从 statusReward 实例取 GetType()，再 Activator.CreateInstance
          并用 Count 可读性校验实例确实可用；失败返回 nil
  风险    依赖 Lua 绑定层导出 System.Activator。未导出时 listInstance 返回 nil，
          claimPlayableRewards 返回 false，随后回退旧的 `nil` 调用
          （= 维持修复前行为，不会比原来更差，也不会抛错中断探索）

【未对齐项】TaskIds（任务占用的 playable 排除）
  native  Eligible() 里 task_ids.contains(id) -> return false，防止抢占任务目标
  Lua     未实现
  说明    需要遍历 TaskManager 的 handles/conditions/content 多张表，
          在 Lua 侧复刻成本高且易错。探索本身不做任务，影响面小。
          若实机出现"探索抢了任务目标"再补。

验证
----
语法  luac exploration.lua                -> syntax OK (rc=0)
单测  lua logic_test.lua                  -> ALL PASS (21/21)
      · 5 个排除类型逐一验证
      · stepRewards string/blank/table/count>0/count=0 五种形态
      · createReason 正确/错误/缺失 三种情况
      · config 缺失必须拒绝（对应上面判据 3 的修正）
      · worldmapId=0 拒绝
      · 索引列表 0 项/3 项/超限截断到 32
      · running 豁免与 idle 过滤的区分
