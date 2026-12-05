// Exercise the real state transitions without loading a game or Lua runtime.
#include "../src/features/catch.cpp"
#include <iostream>

namespace {
int mine_cancellations{}, transfer_cancellations{};
std::vector<std::string> lua_calls;
void Check(bool ok, const char* message) {
    if (!ok) throw std::runtime_error(message);
}
}

namespace kibo {
bool Il2cpp::IsGameThread() const noexcept { return true; }
void CloseMenuForAutomation() noexcept { std::abort(); }
bool LuaBridge::Evaluate(std::string_view source, std::string& result, std::string&) const {
    lua_calls.emplace_back(source); result="ok"; return true;
}
}
namespace kibo::movement {
void CancelMineCollection() { ++mine_cancellations; }
bool Teleport(double,double,double,std::string&) { throw std::logic_error("unexpected teleport"); }
bool GetPosition(double&,double&,double&,std::string&) { throw std::logic_error("unexpected position read"); }
bool CollectionTargetCleared() { throw std::logic_error("unexpected collection read"); }
bool CollectNextMine(std::string&) { throw std::logic_error("unexpected mining"); }
int MineCollectionStatus(std::string&) { throw std::logic_error("unexpected mining status"); }
}
namespace kibo::world_map {
bool Available(std::string_view) { return true; }
std::string Reason(std::string_view) { return {}; }
bool CancelTransfer(std::string&) { ++transfer_cancellations; return true; }
bool GroundTeleport(double,double,double,bool,double,std::string&) { throw std::logic_error("unexpected ground teleport"); }
bool Pending() { return false; }
}
namespace kibo::game_snapshot {
nlohmann::json CaptureCollection(Il2cpp&,const LuaBridge&) { throw std::logic_error("unexpected collection scan"); }
bool RefreshCollection(Il2cpp&,const LuaBridge&,std::string&) { throw std::logic_error("unexpected collection refresh"); }
bool CurrentWorldId(Il2cpp&,int&,std::string&) { throw std::logic_error("unexpected world read"); }
}

int main() {
    using namespace kibo::capture;
    try {
        auto& state=S();
        kibo::LuaBridge lua;
        state.initialized=state.bound=true; state.lua=&lua;
        std::string error;
        auto set=[&](std::string_view key, double value) { Check(Set(key,value,error),error.c_str()); };
        for (const auto [key,mode] : std::initializer_list<std::pair<std::string_view,int>>{
            {"nearMode",0},{"mapMode",1},{"dexMode",2},{"listMode",4},{"spotMode",5},{"killMode",6}}) {
            state.mode=state.selected_mode=(mode==0?6:0);
            state.wait_until=999; state.wait_reported=42; state.wait_note="previous route";
            state.next_tick=state.next_retry=999; state.goto_pending=true; state.goto_deadline=999;
            state.mining_scanning=state.mining_active=state.mining_waiting=true;
            state.mine_exhausted=true; state.task_retry=true; state.releasing=true;
            const auto mines=mine_cancellations, transfers=transfer_cancellations;
            const auto calls=lua_calls.size();
            set(key,1);
            Check(state.mode==mode && state.selected_mode==mode,"mode selection failed");
            Check(!state.wait_until && state.wait_reported==~0ull && state.wait_note.empty(),"old mode countdown survived");
            Check(!state.next_tick && !state.next_retry && !state.goto_pending && !state.goto_deadline,"old mode retry or transfer survived");
            Check(!state.task_retry && !state.releasing,"old mode helper survived");
            Check(!state.mining_scanning && !state.mining_active && !state.mining_waiting && !state.mine_exhausted,"old mode mining survived");
            Check(mine_cancellations>mines && transfer_cancellations>transfers,"mode change did not cancel game work");
            Check(std::find(lua_calls.begin()+calls,lua_calls.end(),"return __kibo_capture.stop()")!=lua_calls.end(),"old Lua work survived mode change");
            state.wait_until=999;
            set(key,1); Check(state.wait_until==999,"same mode reset countdown");
            set(key,0); Check(state.wait_until==999,"disabled mode toggle reset countdown");
        }
        for (const bool resume : {false,true}) {
            set("resumeTimer",resume?1:0);
            state.mode=state.selected_mode=5; state.wait_until=999;
            set("enabled",0); set("enabled",1);
            Check(state.wait_until==(resume?999ull:0ull),"pause/resume ignored countdown preference");
        }
        std::cout<<"capture mode transitions and pause/resume passed\n";
        return 0;
    } catch (const std::exception& error) {
        std::cerr<<error.what()<<'\n'; return 1;
    }
}
