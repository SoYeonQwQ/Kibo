#include "kibo/frame_budget.hpp"
#include "kibo/features/esp_geometry.hpp"
#include <chrono>
#include <cmath>
#include <iostream>
#include <map>
#include <stdexcept>

void Check(bool value) {if (!value) throw std::runtime_error("frame work regression");}
int main() {
    using namespace std::chrono;
    kibo::FrameWorkRequest request;
    Check(!request.Finish(false));
    Check(request.Start());
    Check(!request.Start());
    Check(!request.Finish(true));
    Check(request.Pending());
    Check(request.Finish(false));
    Check(!request.Finish(false));
    Check(request.Start());
    request.Cancel();
    Check(!request.Pending());
    Check(!request.Finish(false));
    Check(request.Start());
    Check(request.Finish(false));
    kibo::FrameWorkCursor<int> cursor;
    std::map<int, int> entries{{1, 1}, {2, 2}, {3, 3}};
    Check(cursor.Next(entries)->first == 1);
    Check(cursor.Next(entries)->first == 2);
    Check(cursor.Next(entries)->first == 3);
    Check(cursor.Next(entries)->first == 1);
    entries.erase(1);
    Check(cursor.Next(entries)->first == 2);
    entries.clear();
    Check(cursor.Next(entries) == entries.end());
    kibo::FrameBudget zero(0);Check(!zero.Take());
    kibo::FrameBudget expired(24,microseconds{0});Check(expired.Take());Check(!expired.Take());
    int visited=0,slices=0;
    while (visited<10000) {
        kibo::FrameBudget budget(24,seconds{1});int steps=0;
        while (visited<10000 && budget.Take()) {++visited;++steps;}
        Check(steps<=24);++slices;
    }
    Check(visited==10000 && slices==417);
    kibo::esp::Matrix4 view{},projection{};
    view.v[0]=view.v[5]=view.v[15]=1;view.v[10]=-1;
    projection.v[0]=projection.v[5]=1;projection.v[11]=-1;
    auto p=kibo::esp::ProjectPoint({0,0,10},view,projection,1920,1080);
    Check(p.x==960 && p.y==540 && p.z==10);
    p=kibo::esp::ProjectPoint({5,5,10},view,projection,1920,1080);
    Check(p.x==1440 && p.y==810);
    view.v[12]=-5;
    p=kibo::esp::ProjectPoint({5,0,10},view,projection,1920,1080);
    Check(p.x==960 && p.y==540);
    p=kibo::esp::ProjectPoint({5,0,-10},view,projection,1920,1080);Check(p.z<0);
    p=kibo::esp::ProjectPoint({5,0,0},view,projection,1920,1080);Check(p.z<0);
    std::cout<<"frame budget and ESP projection regressions passed\n";
}
