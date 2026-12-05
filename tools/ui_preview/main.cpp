#include "kibo/menu_collection.hpp"
#include "kibo/menu.hpp"

#include <windows.h>
#include <d3d11.h>
#include <wrl/client.h>
#include <imgui_impl_dx11.h>
#include <imgui_impl_win32.h>

#include <filesystem>
#include <fstream>
#include <iterator>
#include <vector>

extern IMGUI_IMPL_API LRESULT ImGui_ImplWin32_WndProcHandler(HWND, UINT, WPARAM, LPARAM);

namespace {

using Microsoft::WRL::ComPtr;
using Json = nlohmann::json;
namespace menu = kibo::menu;

Json PreviewMapOverview(int scene) {
    Json metrics = Json::object();
    if (scene == 100 || scene == 101) {
        constexpr std::array<const char*, 8> keys{
            "puzzles", "umi", "star_oculi", "starlinks", "waypoints", "facilities", "strong_enemies", "photo_spots"
        };
        // Totals derived from the CN configuration for all exploration subregions.
        constexpr std::array valley{90, 23, 59, 102, 12, 19, 15, 10};
        constexpr std::array city{75, 33, 46, 58, 12, 17, 12, 8};
        const auto& totals = scene == 100 ? valley : city;
        for (std::size_t i = 0; i < keys.size(); ++i) metrics[keys[i]] = {{"total", totals[i]}};
        if (scene == 100) {
            metrics["gatherables"] = {{"count", 18}, {"total", 142}};
            metrics["kibo_eggs"] = {{"count", 4}, {"total", 16}};
        }
    }
    return {{"scene_id", scene}, {"metrics", std::move(metrics)}};
}

Json PreviewDetails(int metric) {
    // Representative configuration IDs. Completion, distances and rare variants are preview fixtures.
    const auto row = [](int id,int area,const char* name,const char* tag,Json done,
        Json dist=nullptr,Json tp=nullptr,bool candidate=false) {
        return Json{{"id",id},{"area_id",area},{"name",name},{"tag",tag},{"completed",std::move(done)},
            {"distance",std::move(dist)},{"teleport_id",std::move(tp)},{"candidate",candidate}};
    };
    switch (metric) {
    case 1: return {{"metric","puzzles"},{"items",{
        row(400292,100001,"奇波解谜","碎裂雕像",true,210,400292),
        row(1300837,100001,"奇波解谜","菜鸡喷泉",false,85,1300837),
        row(2610139,100002,"奇波解谜","类型未知",nullptr,640,2610139),
        row(2610140,100001,"奇波解谜","空洞石碑",false,145,2610140),
        row(2610141,100003,"奇波解谜","木桩息灵",false,1240,2610141),
        row(2610142,100004,"奇波解谜","碎裂雕像",true,1580,2610142),
    }}};
    case 2: return {{"metric","challenges"},{"items",{
        row(300307,100001,"探索挑战","类型 3",nullptr,320,300307,true),
        row(1200228,100001,"探索挑战","类型 12",nullptr,190,1200228,true),
    }}};
    case 3: return {{"metric","umi"},{"items",{
        row(300069,100001,"乌咪","",false,115,300069), row(300073,100001,"乌咪","",true,410,300073),
    }}};
    case 4: return {{"metric","star_oculi"},{"items",{row(400311,100001,"星律","",nullptr,260,400311)}}};
    case 5: return {{"metric","starlinks"},
        {"items",{
            row(100001901,100001,"菜鸡","",true,140,10112),
            row(100001902,100001,"绒绒羊","",false,310,10120),
        }},
        {"detect_items",{
            Json{{"id",10097},{"area_id",100005},{"name","绒绒羊"},{"tag","闪光 · 星彩"},{"rare",true},{"completed",nullptr},{"active",true},{"distance",820},{"teleport_id",10097}},
            Json{{"id",10112},{"area_id",100001},{"name","菜鸡"},{"tag","闪光 · 异色"},{"rare",true},{"completed",nullptr},{"active",true},{"distance",140},{"teleport_id",10112}},
            Json{{"id",10145},{"area_id",100002},{"name","晶晶萤"},{"tag","异色"},{"rare",true},{"completed",nullptr},{"source","radar"},{"distance",460},{"teleport_id",10145}},
            Json{{"id",10120},{"area_id",100001},{"name","绒绒羊"},{"tag","普通"},{"rare",false},{"completed",nullptr},{"active",true},{"distance",310},{"teleport_id",10120}},
        }}};
    case 6: return {{"metric","waypoints"},{"items",{
        row(200129,100001,"倚风林地·星脉节点","星脉节点",true,520,200129),
        row(201075,100001,"沐风小径·简易节点","简易节点",false,165,201075),
    }}};
    case 7: return {{"metric","facilities"},{"items",{
        row(7,100001,"倚风林地采矿场","采矿场",false,340,900391),
        row(6,100001,"倚风林地采石场","采石场",true,580,900389),
    }}};
    case 8: return {{"metric","strong_enemies"},{"items",{
        row(100001301,100001,"角斗蜥","头目",true,430,200585),row(100001801,100001,"音霸蛙","精英",false,215,201081),
    }}};
    case 9: return {{"metric","photo_spots"},{"items",{
        row(100001401,100001,"景观点 #1","",true,290,400310),row(100001402,100001,"景观点 #2","",false,130,400343),
    }}};
    case 10: return {{"metric","gatherables"},{"items",{
        row(310011,100001,"星露草","采集物",false,75,310011),
        row(310024,100001,"赤铜矿簇","矿石/采集",false,160,310024),
        row(310035,100002,"旧木箱","可破坏物",true,240,310035),
        row(310042,100003,"晨光浆果","采集物",true,410,310042),
    }}};
    case 11: return {{"metric","kibo_eggs"},{"items",{
        row(410008,100001,"火系奇波蛋","火系奇波蛋",false,120,410008),
        row(410015,100002,"水系奇波蛋","水系奇波蛋",false,285,410015),
        row(410022,100003,"木系奇波蛋","木系奇波蛋",true,390,410022),
        row(410031,100004,"奇波蛋","奇波蛋",false,615,410031),
    }}};
    default: return Json::object();
    }
}

struct Preview {
    Json populated = {
        {"world_id", 100}, {"ready", true},
        {"official", {
            {"world_id", 100},
            {"region", {{"scene_id", 100}, {"map_id", 100}, {"map_name", "新芽山谷"},
                {"area_id", 100001}, {"area_name", "倚风林地"}, {"level", 3}, {"experience", 32},
                {"next_level_experience", 100}}},
            {"current_overview_scene", 100},
            {"area_overview", PreviewMapOverview(100)},
            {"details", PreviewDetails(5)},
            {"overview_catalog", {
                {{"scene_id", 200}, {"name", "夏露露村"}, {"area_count", 0}},
                {{"scene_id", 100}, {"name", "新芽山谷"}, {"area_count", 5}},
                {{"scene_id", 101}, {"name", "弗利斯城邦"}, {"area_count", 4}},
            }},
            {"areas", {{{"id", 100001}, {"name", "倚风林地"}}, {{"id", 100002}, {"name", "雾叶密林"}},
                {{"id", 100003}, {"name", "缘岩山地"}}, {{"id", 100004}, {"name", "狼嚎平原"}},
                {{"id", 100005}, {"name", "迹影崖谷"}}}},
        }},
    };
    const Json waiting = {{"official", {
        {"region", {{"map_name", "新芽山谷"}, {"area_id", 100001}, {"area_name", "倚风林地"}}}
    }}};
    const Json error = {{"official", {{"error", "preview"}}}};
    int scenario = 0;
    int selected_scene = 0;
    menu::CollectionDetailSelection detail;
    std::string feedback;

    void MarkVisited(int id) {
        if (populated["official"].contains("details") && populated["official"]["details"].is_object()) {
            auto& details = populated["official"]["details"];
            for (const char* key : {"items", "detect_items"}) {
                if (details.contains(key) && details[key].is_array()) {
                    for (auto& item : details[key]) {
                        if (item.value("teleport_id", 0) == id || item["id"] == id) item["visited"] = true;
                    }
                }
            }
        }
        feedback = "模拟传送到点位 " + std::to_string(id);
    }

    void Draw() {
        const float scale = menu::Scale();
        ImGui::SetNextWindowPos({0, 0});
        ImGui::SetNextWindowSize(ImGui::GetIO().DisplaySize);
        ImGui::Begin("##preview", nullptr, ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoSavedSettings);
        ImGui::SetCursorPos({20 * scale, 16 * scale});
        menu::SmallText("传送 / 大世界收集", menu::text);
        ImGui::SameLine(0, 24 * scale);
        ImGui::SetNextItemWidth(160 * scale);
        const char* scenarios[]{"地图配置汇总", "等待同步", "读取失败"};
        if (ImGui::Combo("##scenario", &scenario, scenarios, IM_ARRAYSIZE(scenarios))) feedback.clear();
        if (!feedback.empty()) {
            ImGui::SameLine(0, 20 * scale);
            menu::SmallText(feedback.c_str(), menu::cyan);
        }

        ImGui::SetCursorPos({20 * scale, 58 * scale});
        const auto display = ImGui::GetIO().DisplaySize;
        ImGui::BeginChild("##collection", {display.x - 40 * scale, display.y - 74 * scale}, ImGuiChildFlags_None);
        const Json* fixtures[]{&populated, &waiting, &error};
        menu::DrawCollection(*fixtures[scenario], selected_scene, detail, true, {
            [&](Json command) {
                if (command["action"] == "selectOverviewMap") {
                    const int id = command["sceneId"].get<int>();
                    populated["official"]["area_overview"] = PreviewMapOverview(id == 0 ? 100 : id);
                } else if (command["action"] == "selectOverviewMetric") {
                    populated["official"]["details"] = PreviewDetails(command["metric"].get<int>());
                    feedback = "明细预览 · 状态为示例";
                } else if (command["action"] == "teleport") {
                    MarkVisited(command["id"].get<int>());
                } else if (command["action"] == "refresh") {
                    feedback = "已触发稀有奇波全图雷达扫描";
                }
            },
        });
        ImGui::EndChild();
        ImGui::End();
    }
};

LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
    if (ImGui_ImplWin32_WndProcHandler(window, message, wparam, lparam)) return 1;
    if (message == WM_DESTROY) {
        PostQuitMessage(0);
        return 0;
    }
    if (message == WM_GETMINMAXINFO) {
        auto* limits = reinterpret_cast<MINMAXINFO*>(lparam);
        const int dpi = static_cast<int>(GetDpiForWindow(window));
        limits->ptMinTrackSize = {MulDiv(580, dpi, 96), MulDiv(460, dpi, 96)};
        return 0;
    }
    if (message == WM_DPICHANGED) {
        const auto& suggested = *reinterpret_cast<const RECT*>(lparam);
        SetWindowPos(window, nullptr, suggested.left, suggested.top,
            suggested.right - suggested.left, suggested.bottom - suggested.top,
            SWP_NOACTIVATE | SWP_NOZORDER);
        return 0;
    }
    return DefWindowProcW(window, message, wparam, lparam);
}

int ShowError(const wchar_t* message) {
    MessageBoxW(nullptr, message, L"Kibo UI Preview", MB_OK | MB_ICONERROR);
    return 1;
}

} // namespace

int WINAPI wWinMain(HINSTANCE instance, HINSTANCE, PWSTR, int show) {
    wchar_t module[MAX_PATH]{};
    GetModuleFileNameW(nullptr, module, ARRAYSIZE(module));
    std::ifstream font_file(std::filesystem::path(module).parent_path() / L"NotoSansCJKsc-Regular.ttf", std::ios::binary);
    std::vector<char> font{std::istreambuf_iterator<char>(font_file), std::istreambuf_iterator<char>()};
    if (font.empty()) return ShowError(L"Could not load NotoSansCJKsc-Regular.ttf next to the preview executable.");

    ImGui_ImplWin32_EnableDpiAwareness();
    WNDCLASSW window_class{};
    window_class.hInstance = instance;
    window_class.lpfnWndProc = WindowProc;
    window_class.lpszClassName = L"KiboUiPreviewWindow";
    window_class.hCursor = LoadCursor(nullptr, IDC_ARROW);
    if (!RegisterClassW(&window_class)) return ShowError(L"Could not register the preview window.");
    const int system_dpi = static_cast<int>(GetDpiForSystem());
    RECT work_area{};
    SystemParametersInfoW(SPI_GETWORKAREA, 0, &work_area, 0);
    const int initial_width = std::min(MulDiv(920, system_dpi, 96), static_cast<int>(work_area.right - work_area.left));
    const int initial_height = std::min(MulDiv(780, system_dpi, 96), static_cast<int>(work_area.bottom - work_area.top));
    const HWND window = CreateWindowW(window_class.lpszClassName, L"Kibo UI Preview", WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, initial_width, initial_height, nullptr, nullptr, instance, nullptr);
    if (!window) return ShowError(L"Could not create the preview window.");

    DXGI_SWAP_CHAIN_DESC swap_desc{};
    swap_desc.BufferCount = 2;
    swap_desc.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    swap_desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    swap_desc.OutputWindow = window;
    swap_desc.SampleDesc.Count = 1;
    swap_desc.Windowed = TRUE;

    ComPtr<ID3D11Device> device;
    ComPtr<ID3D11DeviceContext> context;
    ComPtr<IDXGISwapChain> swap_chain;
    auto create_device = [&](D3D_DRIVER_TYPE driver) {
        return D3D11CreateDeviceAndSwapChain(nullptr, driver, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION,
            &swap_desc, swap_chain.ReleaseAndGetAddressOf(), device.ReleaseAndGetAddressOf(),
            nullptr, context.ReleaseAndGetAddressOf());
    };
    if (FAILED(create_device(D3D_DRIVER_TYPE_HARDWARE)) && FAILED(create_device(D3D_DRIVER_TYPE_WARP))) {
        DestroyWindow(window);
        return ShowError(L"Could not initialize Direct3D 11.");
    }

    ImGui::CreateContext();
    ImGui::GetIO().IniFilename = nullptr;
    ImGui::GetIO().ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    menu::ApplyStyle();
    const ImGuiStyle base_style = ImGui::GetStyle();
    ImGui_ImplWin32_Init(window);
    ImGui_ImplDX11_Init(device.Get(), context.Get());
    ShowWindow(window, show);

    Preview preview;
    ComPtr<ID3D11RenderTargetView> render_target;
    LONG width = 0, height = 0;
    UINT applied_dpi = 0;
    HRESULT result = S_OK;
    bool running = true;
    while (running) {
        MSG message{};
        while (PeekMessageW(&message, nullptr, 0, 0, PM_REMOVE)) {
            if (message.message == WM_QUIT) { running = false; break; }
            TranslateMessage(&message);
            DispatchMessageW(&message);
        }
        if (!running) break;
        if (IsIconic(window)) {
            WaitMessage();
            continue;
        }
        RECT rect{};
        GetClientRect(window, &rect);
        if (rect.right <= 0 || rect.bottom <= 0) {
            WaitMessage();
            continue;
        }
        if (rect.right != width || rect.bottom != height) {
            width = rect.right;
            height = rect.bottom;
            context->OMSetRenderTargets(0, nullptr, nullptr);
            render_target.Reset();
            result = swap_chain->ResizeBuffers(0, width, height, DXGI_FORMAT_UNKNOWN, 0);
            if (FAILED(result)) break;
            ComPtr<ID3D11Texture2D> back_buffer;
            result = swap_chain->GetBuffer(0, IID_PPV_ARGS(back_buffer.GetAddressOf()));
            if (FAILED(result)) break;
            result = device->CreateRenderTargetView(back_buffer.Get(), nullptr, render_target.GetAddressOf());
            if (FAILED(result)) break;
        }

        const UINT dpi = GetDpiForWindow(window);
        if (dpi != applied_dpi) {
            applied_dpi = dpi;
            const float scale = static_cast<float>(dpi) / 96.0f;
            ImGui_ImplDX11_InvalidateDeviceObjects();
            auto& io = ImGui::GetIO();
            io.FontDefault = nullptr;
            io.Fonts->Clear();
            io.FontGlobalScale = scale;
            ImGui::GetStyle() = base_style;
            ImGui::GetStyle().ScaleAllSizes(scale);
            menu::InstallFonts(font.data(), static_cast<int>(font.size()), scale);
            const auto title = L"Kibo UI Preview (" + std::to_wstring(MulDiv(static_cast<int>(dpi), 100, 96)) + L"%)";
            SetWindowTextW(window, title.c_str());
        }
        ImGui_ImplDX11_NewFrame();
        ImGui_ImplWin32_NewFrame();
        ImGui::NewFrame();
        preview.Draw();
        ImGui::Render();

        const float clear[]{0.036f, 0.043f, 0.059f, 1.0f};
        context->OMSetRenderTargets(1, render_target.GetAddressOf(), nullptr);
        context->ClearRenderTargetView(render_target.Get(), clear);
        ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
        result = swap_chain->Present(1, 0);
        if (FAILED(result)) break;
        if (result == DXGI_STATUS_OCCLUDED) Sleep(30);
    }

    ImGui_ImplDX11_Shutdown();
    ImGui_ImplWin32_Shutdown();
    ImGui::DestroyContext();
    if (IsWindow(window)) DestroyWindow(window);
    return FAILED(result) ? ShowError(L"The preview could not render the window.") : 0;
}
