#include "kibo/menu_collection.hpp"
#include "kibo/menu.hpp"

#include <cmath>
#include <limits>
#include <vector>

namespace kibo::menu {
namespace {

using Json = nlohmann::json;

std::string AreaText(const Json& area, const char* key) {
    const auto it = area.find(key);
    return it != area.end() && it->is_string() ? it->get<std::string>() : std::string{};
}

std::string MetricNumber(const Json& metric, const char* key) {
    const auto it = metric.find(key);
    return it != metric.end() && it->is_number_integer() && *it >= 0 ? it->dump() : "—";
}

using MetricLabel = std::pair<const char*, const char*>;
constexpr std::array<MetricLabel, 4> quick{{
    {"puzzles", "奇波解谜"}, {"challenges", "探索挑战"}, {"umi", "乌咪"}, {"star_oculi", "星律"}
}};
constexpr std::array<MetricLabel, 5> extended{{
    {"starlinks", "星结奇波"}, {"waypoints", "星脉激活"}, {"facilities", "建造增效设施"},
    {"strong_enemies", "强敌挑战"}, {"photo_spots", "拍照点"}
}};
constexpr std::array<MetricLabel, 2> resources{{
    {"gatherables", "采集物"}, {"kibo_eggs", "奇波蛋"}
}};
MetricLabel MetricMeta(int metric) {
    if (metric >= 1 && metric <= 4) return quick[metric - 1];
    if (metric >= 5 && metric <= 9) return extended[metric - 5];
    if (metric >= 10 && metric <= 11) return resources[metric - 10];
    return extended[0];
}
ImU32 ResourceTagColor(int metric, std::string_view tag) {
    if (metric == 10) {
        if (tag.find("矿石") != std::string_view::npos) return Mix(text, amber, 0.62f);
        if (tag.find("可破坏") != std::string_view::npos) return Mix(text, blue, 0.62f);
        return Mix(text, green, 0.62f);
    }
    if (tag.find("火") != std::string_view::npos) return Mix(text, IM_COL32(255, 118, 92, 255), 0.62f);
    if (tag.find("水") != std::string_view::npos) return Mix(text, blue, 0.62f);
    if (tag.find("木") != std::string_view::npos) return Mix(text, green, 0.62f);
    if (tag.find("风") != std::string_view::npos) return Mix(text, cyan, 0.62f);
    if (tag.find("地") != std::string_view::npos) return Mix(text, amber, 0.62f);
    if (tag.find("雷") != std::string_view::npos) return Mix(text, purple, 0.65f);
    if (tag.find("光") != std::string_view::npos || tag.find("稀有") != std::string_view::npos)
        return Mix(text, IM_COL32(255, 216, 102, 255), 0.68f);
    if (tag.find("暗") != std::string_view::npos) return Mix(text, IM_COL32(196, 134, 255, 255), 0.65f);
    return Mix(text, purple, 0.45f);
}
std::string StripAreaPrefix(std::string name, const std::string& area_name) {
    if (area_name.empty() || !name.starts_with(area_name)) return name;
    std::string trimmed = name.substr(area_name.size());
    bool stripped = true;
    while (stripped) {
        stripped = false;
        for (std::string_view sep : {"·", "・", "：", "-", ":", "_", " "}) {
            if (trimmed.starts_with(sep)) {
                trimmed.erase(0, sep.size());
                stripped = true;
                break;
            }
        }
    }
    return trimmed.empty() ? name : trimmed;
}

template <std::size_t N>
void DrawMetricRow(const std::array<MetricLabel, N>& labels, const Json& metrics, float width, bool featured,
    int first, bool can_select, CollectionDetailSelection& detail, const CollectionControls& controls) {
    const float scale = Scale();
    const float gap = 8 * scale;
    const float height = (featured ? 59.0f : 51.0f) * scale;
    const int columns = std::clamp(static_cast<int>((width + gap) / (86 * scale + gap)), 1, static_cast<int>(N));
    const float column_width = (width - (columns - 1) * gap) / columns;
    const auto origin = ImGui::GetCursorScreenPos();
    auto* draw = ImGui::GetWindowDrawList();
    for (std::size_t i = 0; i < N; ++i) {
        const auto index = static_cast<int>(i);
        const auto start = Add(origin, {(index % columns) * (column_width + gap), (index / columns) * (height + gap)});
        const auto& [key, label] = labels[i];
        const auto item = metrics.find(key);
        const auto count = item == metrics.end() ? std::string("—") : MetricNumber(*item, "count");
        const auto total = item == metrics.end() ? std::string("—") : MetricNumber(*item, "total");
        const std::string value = count == "—" && total == "—" ? "—" : count + " / " + total;
        const auto font = featured ? Font::Large : Font::Heading;
        const int metric = first + index;
        bool hovered = false;
        if (can_select) {
            ImGui::SetCursorScreenPos(start);
            ImGui::PushID(metric);
            if (ImGui::InvisibleButton("##metric", {column_width, height}, ImGuiButtonFlags_EnableNav)) {
                if (detail.metric != metric) {
                    detail.metric = metric;
                    detail.area = 0;
                    controls.command({{"type", "collection"}, {"action", "selectOverviewMetric"}, {"metric", detail.metric}});
                }
            }
            hovered = ImGui::IsItemHovered() || ImGui::IsItemFocused();
            if (ImGui::IsItemHovered()) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
            ImGui::PopID();
        }
        const bool selected = can_select && detail.metric == metric;
        const auto end = Add(start, {column_width, height});
        if (can_select) {
            const ImU32 bg = selected ? purple_wash : hovered ? hover : featured ? Mix(field, card, .45f) : field;
            const ImU32 stroke = selected ? purple : hovered ? Alpha(purple, 190) : Mix(border, IM_COL32_WHITE, .08f);
            draw->AddRectFilled(start, end, Faded(bg), 7 * scale);
            draw->AddRect(start, end, Faded(stroke), 7 * scale, 0, (selected ? 1.5f : 1.0f) * scale);
            if (selected) {
                const float bar_w = std::min(column_width * .36f, 28 * scale);
                draw->AddRectFilled(
                    Add(start, {(column_width - bar_w) * .5f, height - 3 * scale}),
                    Add(start, {(column_width + bar_w) * .5f, height}),
                    Faded(purple), 1.5f * scale);
            }
            const ImVec2 chevron = Add(start, {column_width - 11 * scale, 12 * scale});
            const ImU32 chevron_color = Faded(selected ? purple : hovered ? text : muted);
            if (selected) {
                const ImVec2 pts[3]{{chevron.x - 3 * scale, chevron.y - 1.5f * scale},
                    {chevron.x, chevron.y + 2 * scale}, {chevron.x + 3 * scale, chevron.y - 1.5f * scale}};
                draw->AddPolyline(pts, 3, chevron_color, ImDrawFlags_None, 1.4f * scale);
            } else {
                const ImVec2 pts[3]{{chevron.x - 1.5f * scale, chevron.y - 3 * scale},
                    {chevron.x + 2 * scale, chevron.y}, {chevron.x - 1.5f * scale, chevron.y + 3 * scale}};
                draw->AddPolyline(pts, 3, chevron_color, ImDrawFlags_None, 1.3f * scale);
            }
        } else if (featured) {
            draw->AddRectFilled(start, end, Faded(field), 7 * scale);
        }
        TextAt(Add(start, {(column_width - TextSize(label, Font::Small).x) * .5f, 7 * scale}), label,
            selected || hovered ? text : secondary, Font::Small);
        TextAt(Add(start, {(column_width - TextSize(value, font).x) * .5f, 24 * scale}), value,
            value == "—" ? muted : text, font);
    }
    const int rows = (static_cast<int>(N) + columns - 1) / columns;
    ImGui::SetCursorScreenPos(origin);
    ImGui::Dummy({width, rows * height + (rows - 1) * gap});
}

void DrawResourceRow(const Json& metrics, float width, bool can_select,
    CollectionDetailSelection& detail, const CollectionControls& controls) {
    const float scale = Scale();
    const float gap = 8 * scale;
    const float height = 34.0f * scale;
    const float column_width = (width - gap) * 0.5f;
    const auto origin = ImGui::GetCursorScreenPos();
    auto* draw = ImGui::GetWindowDrawList();
    constexpr std::array<ImU32, 2> dots{green, purple};
    for (std::size_t i = 0; i < resources.size(); ++i) {
        const int metric = 10 + static_cast<int>(i);
        const auto start = Add(origin, {static_cast<float>(i) * (column_width + gap), 0});
        const auto end = Add(start, {column_width, height});
        const auto& [key, label] = resources[i];
        const auto item = metrics.find(key);
        const auto count = item == metrics.end() ? std::string("—") : MetricNumber(*item, "count");
        const auto total = item == metrics.end() ? std::string("—") : MetricNumber(*item, "total");
        const std::string value = count == "—" && total == "—" ? "—" : count + " / " + total;
        bool hovered = false;
        if (can_select) {
            ImGui::SetCursorScreenPos(start);
            ImGui::PushID(metric);
            if (ImGui::InvisibleButton("##res_metric", {column_width, height}, ImGuiButtonFlags_EnableNav)) {
                if (detail.metric != metric) {
                    detail.metric = metric;
                    detail.area = 0;
                    controls.command({{"type", "collection"}, {"action", "selectOverviewMetric"}, {"metric", detail.metric}});
                }
            }
            hovered = ImGui::IsItemHovered() || ImGui::IsItemFocused();
            if (ImGui::IsItemHovered()) ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
            ImGui::PopID();
        }
        const bool selected = can_select && detail.metric == metric;
        if (can_select) {
            const ImU32 bg = selected ? purple_wash : hovered ? hover : field;
            const ImU32 stroke = selected ? purple : hovered ? Alpha(purple, 190) : Mix(border, IM_COL32_WHITE, .08f);
            draw->AddRectFilled(start, end, Faded(bg), 7 * scale);
            draw->AddRect(start, end, Faded(stroke), 7 * scale, 0, (selected ? 1.5f : 1.0f) * scale);
            if (selected) {
                const float bar_w = std::min(column_width * .28f, 28 * scale);
                draw->AddRectFilled(
                    Add(start, {(column_width - bar_w) * .5f, height - 3 * scale}),
                    Add(start, {(column_width + bar_w) * .5f, height}),
                    Faded(purple), 1.5f * scale);
            }
            const ImVec2 chevron = Add(start, {column_width - 12 * scale, height * .5f});
            const ImU32 chevron_color = Faded(selected ? purple : hovered ? text : muted);
            if (selected) {
                const ImVec2 pts[3]{{chevron.x - 3 * scale, chevron.y - 1.5f * scale},
                    {chevron.x, chevron.y + 2 * scale}, {chevron.x + 3 * scale, chevron.y - 1.5f * scale}};
                draw->AddPolyline(pts, 3, chevron_color, ImDrawFlags_None, 1.4f * scale);
            } else {
                const ImVec2 pts[3]{{chevron.x - 1.5f * scale, chevron.y - 3 * scale},
                    {chevron.x + 2 * scale, chevron.y}, {chevron.x - 1.5f * scale, chevron.y + 3 * scale}};
                draw->AddPolyline(pts, 3, chevron_color, ImDrawFlags_None, 1.3f * scale);
            }
        } else {
            draw->AddRectFilled(start, end, Faded(field), 7 * scale);
        }
        const ImU32 dot_color = Mix(text, dots[i], can_select ? 0.65f : 0.25f);
        draw->AddCircleFilled(Add(start, {14 * scale, height * .5f}), 3.2f * scale, Faded(dot_color));
        const auto label_size = TextSize(label, Font::Small);
        TextAt(Add(start, {24 * scale, (height - label_size.y) * .5f}), label,
            selected || hovered ? text : secondary, Font::Small);
        const auto value_size = TextSize(value, Font::Body);
        const float value_right = can_select ? column_width - 24 * scale : column_width - 12 * scale;
        TextAt(Add(start, {value_right - value_size.x, (height - value_size.y) * .5f}), value,
            value == "—" ? muted : text, Font::Body);
    }
    ImGui::SetCursorScreenPos(origin);
    ImGui::Dummy({width, height});
}

bool DrawAreaOverview(const Json& region, const Json& overview, const Json& catalog,
    int current_scene, int& selected_scene, bool connected, CollectionDetailSelection& detail,
    const CollectionControls& controls) {
    const float scale = Scale();
    Card card("tp_col_region");
    const float width = card.Width();
    const auto origin = ImGui::GetCursorScreenPos();
    const float left_width = std::min(width * .42f, std::clamp(width * .28f, 148 * scale, 224 * scale));
    const float separator_x = left_width + 12 * scale;
    const float metrics_offset = left_width + 24 * scale;
    const float metrics_width = std::max(1.0f, width - metrics_offset);
    auto* draw = ImGui::GetWindowDrawList();

    draw->AddRectFilled(origin, Add(origin, {left_width, 62 * scale}), Faded(field), 8 * scale);
    if (catalog.is_array() && catalog.size() > 1) {
        const int size = static_cast<int>(catalog.size());
        const int original_scene = selected_scene == 0 ? current_scene : selected_scene;
        const auto current = std::find_if(catalog.begin(), catalog.end(), [&](const Json& map) {
            return map.at("scene_id") == original_scene;
        });
        const int index = current == catalog.end() ? -1 : static_cast<int>(std::distance(catalog.begin(), current));
        const auto select = [&](int direction) {
            const int next = index < 0 ? (direction < 0 ? size - 1 : 0) : (index + direction + size) % size;
            selected_scene = catalog[next].at("scene_id").get<int>();
            detail.area = 0;
            controls.command({{"type", "collection"}, {"action", "selectOverviewMap"}, {"sceneId", selected_scene}});
        };
        const ImVec2 arrow_size{24 * scale, 28 * scale};
        ImGui::PushStyleColor(ImGuiCol_Button, Faded(field));
        ImGui::PushStyleColor(ImGuiCol_ButtonHovered, Faded(hover));
        ImGui::SetCursorScreenPos(Add(origin, {4 * scale, 17 * scale}));
        if (ImGui::ArrowButtonEx("##previous_region", ImGuiDir_Left, arrow_size)) select(-1);
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("上一大区域");
        ImGui::SetCursorScreenPos(Add(origin, {left_width - 28 * scale, 17 * scale}));
        if (ImGui::ArrowButtonEx("##next_region", ImGuiDir_Right, arrow_size)) select(1);
        if (ImGui::IsItemHovered()) ImGui::SetTooltip("下一大区域");
        ImGui::PopStyleColor(2);
    }

    const int shown_scene = selected_scene == 0 ? current_scene : selected_scene;
    const Json no_metrics = Json::object();
    const bool same_map = shown_scene > 0 && overview.value("scene_id", 0) == shown_scene;
    const auto metrics = overview.find("metrics");
    const auto& values = same_map && metrics != overview.end() && metrics->is_object() ? *metrics : no_metrics;
    auto title = AreaText(region, "map_name");
    std::string subtitle;
    bool has_areas = false;
    if (catalog.is_array()) {
        const auto map = std::find_if(catalog.begin(), catalog.end(), [&](const Json& value) {
            return value.at("scene_id") == shown_scene;
        });
        if (map != catalog.end()) {
            title = AreaText(*map, "name");
            has_areas = map->at("area_count") != 0;
            if (!has_areas) subtitle = "暂无分区统计";
        }
    }
    if (title.empty()) title = "等待地图同步";
    const auto center = [&](std::string_view value, float y, ImU32 color, Font font) {
        TextAt(Add(origin, {(left_width - TextSize(value, font).x) * .5f, y * scale}), value, color, font);
    };
    center(title, subtitle.empty() ? 21 : 11, text, Font::Heading);
    if (!subtitle.empty()) center(subtitle, 36, secondary, Font::Small);

    const auto percent = overview.find("exploration_percent");
    const bool has_progress = same_map && percent != overview.end() && percent->is_number()
        && *percent >= 0 && *percent <= 100;
    const std::string progress = has_progress ? std::to_string(static_cast<int>(std::lround(percent->get<double>()))) + "%" : "—";
    TextAt(Add(origin, {10 * scale, 79 * scale}), "总探索度", secondary, Font::Small);
    TextAt(Add(origin, {left_width - TextSize(progress, Font::Large).x - 10 * scale, 74 * scale}), progress,
        has_progress ? purple : muted, Font::Large);
    const auto bar = Add(origin, {10 * scale, 105 * scale});
    const float bar_width = std::max(1.0f, left_width - 20 * scale);
    draw->AddRectFilled(bar, Add(bar, {bar_width, 5 * scale}), Faded(field), 3 * scale);
    if (has_progress && *percent > 0) {
        draw->AddRectFilled(bar, Add(bar, {bar_width * percent->get<float>() / 100, 5 * scale}), Faded(purple), 3 * scale);
    }

    ImGui::SetCursorScreenPos(Add(origin, {metrics_offset, 0}));
    const bool can_select = connected && shown_scene == current_scene && has_areas;
    DrawMetricRow(quick, values, metrics_width, true, 1, can_select, detail, controls);
    ImGui::SetCursorScreenPos({origin.x + metrics_offset, ImGui::GetCursorScreenPos().y});
    DrawMetricRow(extended, values, metrics_width, false, 5, can_select, detail, controls);
    ImGui::SetCursorScreenPos({origin.x + metrics_offset, ImGui::GetCursorScreenPos().y});
    DrawResourceRow(values, metrics_width, can_select, detail, controls);
    const float height = std::max(112 * scale, ImGui::GetCursorScreenPos().y - origin.y);
    const auto divider = Add(origin, {separator_x, 0});
    draw->AddLine(divider, Add(divider, {0, height}), Faded(border));
    ImGui::SetCursorScreenPos(origin);
    ImGui::Dummy({width, height});
    return can_select;
}

void DrawExplorationDetails(const Json& official, int world_id, bool connected, bool scanning,
    CollectionDetailSelection& detail, const CollectionControls& controls) {
    const auto label = MetricMeta(detail.metric);
    Card card("tp_col_exploration_details", label.second);
    const float scale = Scale();
    const Json none = Json::array();
    const auto areas = official.find("areas");
    const auto& choices = areas != official.end() && areas->is_array() ? *areas : none;
    if (detail.area != 0 && std::none_of(choices.begin(), choices.end(), [&](const Json& area) {
        return area.value("id", 0) == detail.area;
    })) detail.area = 0;

    const bool detect_mode = detail.metric == 5;
    const auto origin = ImGui::GetCursorScreenPos();
    const float row_h = 28 * scale;
    const float switch_w = 40 * scale;
    const float switch_h = 22 * scale;
    const float label_gap = 8 * scale;
    const float toggle_gap = 12 * scale;
    const float scan_w = 78 * scale;
    const float scan_h = 24 * scale;
    const auto uncollected_text = TextSize("仅未收集", Font::Small);
    const float uncollected_w = uncollected_text.x + label_gap + switch_w;
    const auto rare_text = TextSize("仅稀有", Font::Small);
    const float rare_w = rare_text.x + label_gap + switch_w;
    const float right_w = detect_mode ? (rare_w + toggle_gap + scan_w) : uncollected_w;
    const float area_w = std::max(80 * scale, card.Width() - right_w - 12 * scale);

    ImGui::BeginChild("##area_filter", {area_w, 42 * scale}, ImGuiChildFlags_None, ImGuiWindowFlags_HorizontalScrollbar);
    const auto area_button = [&](int id, const std::string& name) {
        ImGui::PushID(id);
        if (ChoiceButton(name.c_str(), {TextSize(name).x + 18 * scale, row_h}, detail.area == id)) detail.area = id;
        ImGui::PopID();
    };
    area_button(0, "全部");
    for (const auto& area : choices) {
        ImGui::SameLine(0, 6 * scale);
        const int id = area.value("id", 0);
        auto name = AreaText(area, "name");
        area_button(id, name.empty() ? "区域 " + std::to_string(id) : name);
    }
    ImGui::EndChild();

    const auto draw_toggle = [&](float x, const char* id, const char* text_label, ImVec2 text_size, bool& value) {
        TextAt({x, origin.y + (row_h - text_size.y) * .5f}, text_label,
            value ? text : secondary, Font::Small);
        ImGui::SetCursorScreenPos({x + text_size.x + label_gap, origin.y + (row_h - switch_h) * .5f});
        return Switch(id, value);
    };
    if (detect_mode) {
        const float scan_x = origin.x + card.Width() - scan_w;
        const float rare_x = scan_x - toggle_gap - rare_w;
        if (draw_toggle(rare_x, "##only_rare", "仅稀有", rare_text, detail.rare) && controls.changed) {
            controls.changed();
        }
        ImGui::SetCursorScreenPos({scan_x, origin.y + (row_h - scan_h) * .5f});
        ImGui::BeginDisabled(!connected || scanning);
        if (Button(scanning ? "扫描中..." : "扫描全图", {scan_w, scan_h}, false)) {
            controls.command({{"type", "collection"}, {"action", "refresh"}});
        }
        ImGui::EndDisabled();
    } else {
        draw_toggle(origin.x + card.Width() - uncollected_w, "##only_uncollected", "仅未收集", uncollected_text, detail.only_uncollected);
    }
    ImGui::SetCursorScreenPos({origin.x, origin.y + 44 * scale});

    const float content_top = ImGui::GetCursorScreenPos().y;
    const float remaining = std::max(140.0f * scale, ImGui::GetContentRegionAvail().y - 16.0f * scale);
    const auto fill_remaining = [&]() {
        const float used = ImGui::GetCursorScreenPos().y - content_top;
        if (remaining > used) ImGui::Dummy({card.Width(), remaining - used});
    };

    const auto data = official.find("details");
    if (data == official.end() || data->value("metric", std::string{}) != label.first) {
        SmallText("等待探索明细同步", secondary);
        fill_remaining();
        return;
    }
    const auto items = data->find(detect_mode ? "detect_items" : "items");
    std::vector<const Json*> rows;
    if (items != data->end() && items->is_array()) {
        for (const auto& item : *items) {
            const auto area = item.find("area_id");
            if (detail.area && (area == item.end() || *area != detail.area)) continue;
            if (detect_mode) {
                if (detail.rare && !item.value("rare", false)) continue;
            } else {
                const auto done = item.find("completed");
                if (detail.only_uncollected && (done == item.end() || !done->is_boolean() || *done == true)) continue;
            }
            rows.push_back(&item);
        }
    }
    if (rows.empty()) {
        SmallText(detect_mode ? (detail.rare ? "当前没有探测到稀有奇波（可点击「扫描全图」检索）" : "当前没有探测到奇波点位") :
            detail.only_uncollected ? "没有符合筛选条件的已确认未收集条目" : "当前筛选下没有条目", secondary);
        fill_remaining();
        return;
    }
    std::stable_sort(rows.begin(), rows.end(), [](const Json* a, const Json* b) {
        auto dist = [](const Json& item) {
            const auto it = item.find("distance");
            return it != item.end() && it->is_number() ? it->get<double>() : std::numeric_limits<double>::infinity();
        };
        return dist(*a) < dist(*b);
    });
    const auto status = [&](const Json& item) -> const char* {
        if (item.value("candidate", false)) return "候选";
        const auto done = item.find("completed");
        if (done == item.end() || !done->is_boolean()) return "未知";
        if (detail.metric == 6) return done->get<bool>() ? "已解锁" : "未解锁";
        if (detail.metric == 7) return done->get<bool>() ? "已建造" : "未建造";
        if (detail.metric == 8) return done->get<bool>() ? "已首通" : "未解锁";
        if (detail.metric == 9) return done->get<bool>() ? "已探索" : "未探索";
        if (detail.metric == 5) return done->get<bool>() ? "已星结" : "未星结";
        if (detail.metric == 3) return done->get<bool>() ? "已发现" : "未发现";
        if (detail.metric == 10 || detail.metric == 11) return done->get<bool>() ? "已收集" : "未收集";
        return done->get<bool>() ? "已完成" : "未完成";
    };
    const bool show_tag = detail.metric != 3 && detail.metric != 4;
    const bool show_status = !detect_mode;
    const int column_count = 3 + (show_tag ? 1 : 0) + (show_status ? 1 : 0) + 1;
    const auto flags = ImGuiTableFlags_RowBg | ImGuiTableFlags_ScrollY | ImGuiTableFlags_SizingStretchProp;
    const char* table_id = detect_mode ? "##detail_detect" : !show_tag ? "##detail_notag" : "##detail_6";
    if (ImGui::BeginTable(table_id, column_count, flags, {card.Width(), remaining})) {
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableSetupColumn("##name", ImGuiTableColumnFlags_WidthStretch, 2.2f);
        if (show_tag) ImGui::TableSetupColumn(detect_mode ? "变体" : "类型", ImGuiTableColumnFlags_WidthStretch, 1.1f);
        ImGui::TableSetupColumn("小区域", ImGuiTableColumnFlags_WidthStretch, 1.0f);
        ImGui::TableSetupColumn("距离", ImGuiTableColumnFlags_WidthFixed, 68 * scale);
        if (show_status) ImGui::TableSetupColumn("状态", ImGuiTableColumnFlags_WidthFixed, 56 * scale);
        ImGui::TableSetupColumn("##tp", ImGuiTableColumnFlags_WidthFixed, 30 * scale);
        ImGui::TableHeadersRow();
        auto* draw = ImGui::GetWindowDrawList();
        for (const auto* row : rows) {
            const auto areaId = row->find("area_id");
            const auto area = std::find_if(choices.begin(), choices.end(), [&](const Json& option) {
                return areaId != row->end() && option.value("id", 0) == *areaId;
            });
            const auto area_name = area == choices.end() ? std::string{} : AreaText(*area, "name");
            const auto tag = AreaText(*row, "tag");
            const bool is_resource_mode = detail.metric == 10 || detail.metric == 11;
            const auto done_it = row->find("completed");
            const bool is_done = done_it != row->end() && done_it->is_boolean() && done_it->get<bool>();
            const bool is_rare_row = detect_mode && row->value("rare", false);
            ImU32 rare_color = text;
            if (is_rare_row) {
                if (tag.find("闪光") != std::string::npos) rare_color = IM_COL32(255, 215, 64, 255);
                else if (tag.find("星彩") != std::string::npos) rare_color = IM_COL32(255, 130, 220, 255);
                else if (tag.find("异色") != std::string::npos) rare_color = IM_COL32(196, 146, 255, 255);
                else rare_color = amber;
            }
            ImGui::TableNextRow();
            int col = 0;
            ImGui::TableSetColumnIndex(col++);
            const auto name = StripAreaPrefix(AreaText(*row, "name"), area_name) + " · " + row->at("id").dump();
            if (is_rare_row) ImGui::PushStyleColor(ImGuiCol_Text, rare_color);
            else if (is_resource_mode && is_done) ImGui::PushStyleColor(ImGuiCol_Text, secondary);
            ImGui::TextUnformatted(name.c_str());
            if (is_rare_row || (is_resource_mode && is_done)) ImGui::PopStyleColor();
            if (show_tag) {
                ImGui::TableSetColumnIndex(col++);
                if (is_rare_row) {
                    ImGui::PushStyleColor(ImGuiCol_Text, rare_color);
                    ImGui::TextUnformatted(tag.empty() ? "—" : tag.c_str());
                    ImGui::PopStyleColor();
                } else if (is_resource_mode && !tag.empty()) {
                    const ImU32 base_tint = ResourceTagColor(detail.metric, tag);
                    const ImU32 tint = is_done ? Mix(base_tint, muted, 0.55f) : base_tint;
                    const auto cell_pos = ImGui::GetCursorScreenPos();
                    const float line_h = ImGui::GetTextLineHeight();
                    draw->AddCircleFilled(Add(cell_pos, {3.5f * scale, line_h * 0.5f}), 3.0f * scale, Faded(tint));
                    ImGui::SetCursorScreenPos(Add(cell_pos, {11.0f * scale, 0}));
                    ImGui::PushStyleColor(ImGuiCol_Text, tint);
                    ImGui::TextUnformatted(tag.c_str());
                    ImGui::PopStyleColor();
                } else {
                    ImGui::TextUnformatted(tag.empty() ? "—" : tag.c_str());
                }
            }
            ImGui::TableSetColumnIndex(col++);
            ImGui::TextUnformatted(area_name.empty() ? "—" : area_name.c_str());
            ImGui::TableSetColumnIndex(col++);
            const auto distance = row->find("distance");
            if (distance != row->end() && distance->is_number()) {
                char buf[32]{};
                const double value = distance->get<double>();
                std::snprintf(buf, sizeof(buf), value >= 1000 ? "%.2f km" : "%.0f m", value >= 1000 ? value / 1000 : value);
                ImGui::TextUnformatted(buf);
            } else {
                ImGui::TextUnformatted("—");
            }
            if (show_status) {
                ImGui::TableSetColumnIndex(col++);
                if (is_resource_mode) {
                    ImGui::PushStyleColor(ImGuiCol_Text, is_done ? muted : Mix(text, green, 0.45f));
                    ImGui::TextUnformatted(status(*row));
                    ImGui::PopStyleColor();
                } else {
                    ImGui::TextUnformatted(status(*row));
                }
            }
            ImGui::TableSetColumnIndex(col++);
            const auto tp = row->find("teleport_id");
            const bool can_tp = tp != row->end() && tp->is_number_integer() && tp->get<int>() != 0 && world_id > 0;
            if (can_tp) {
                const int tp_id = tp->get<int>();
                const bool visited = row->value("visited", false);
                ImGui::BeginDisabled(!connected);
                ImGui::PushID(tp_id);
                const ImVec2 btn_size{24 * scale, 20 * scale};
                const auto pos = ImGui::GetCursorScreenPos();
                if (ImGui::InvisibleButton("##tp", btn_size)) {
                    controls.command({{"type", "collection"}, {"action", "teleport"}, {"id", tp_id}, {"worldId", world_id}});
                }
                const bool hovered = ImGui::IsItemHovered();
                if (hovered) {
                    ImGui::SetMouseCursor(ImGuiMouseCursor_Hand);
                    ImGui::SetTooltip("传送");
                    draw->AddRectFilled(pos, Add(pos, btn_size), Faded(purple_wash), 5 * scale);
                }
                const ImVec2 center = Add(pos, {btn_size.x * .5f, btn_size.y * .5f});
                Icon(4, center, Faded(!connected ? muted : hovered ? purple : visited ? amber : secondary));
                ImGui::PopID();
                ImGui::EndDisabled();
            }
        }
        ImGui::EndTable();
    }
}

} // namespace

void DrawCollection(const nlohmann::json& collection, int& overview_scene,
    CollectionDetailSelection& detail, bool connected, const CollectionControls& controls) {
    using Json = nlohmann::json;
    const float scale = Scale();
    auto integer_value = [](const Json& data, const char* key, std::int64_t fallback = 0) {
        const auto it = data.find(key);
        return it != data.end() && it->is_number_integer() ? it->get<std::int64_t>() : fallback;
    };
    const Json empty = Json::object();
    const auto official_value = collection.find("official");
    const auto& official = official_value != collection.end() ? *official_value : empty;
    const auto region = official.find("region");
    if (region != official.end() && region->is_object()) {
        if (detail.metric < 1 || detail.metric > 11) detail.metric = 5;
        const auto overview = official.find("area_overview");
        const auto catalog = official.find("overview_catalog");
        const bool can_inspect = DrawAreaOverview(*region, overview != official.end() && overview->is_object() ? *overview : empty,
            catalog != official.end() ? *catalog : empty,
            static_cast<int>(integer_value(official, "current_overview_scene", integer_value(*region, "scene_id"))),
            overview_scene, connected, detail, controls);
        if (can_inspect) {
            const int world_id = static_cast<int>(integer_value(official, "world_id",
                integer_value(collection, "world_id", integer_value(*region, "scene_id"))));
            const bool scanning = collection.value("scanning", false);
            DrawExplorationDetails(official, world_id, connected, scanning, detail, controls);
            return;
        }
        Card card("tp_col_exploration_notice", "探索明细");
        const float top = ImGui::GetCursorScreenPos().y;
        const float remaining = std::max(140.0f * scale, ImGui::GetContentRegionAvail().y - 16.0f * scale);
        SmallText(connected ? "仅当前所在大区域支持查看探索明细" : "进入大世界后可查看当前区域探索明细", muted);
        const float used = ImGui::GetCursorScreenPos().y - top;
        if (remaining > used) ImGui::Dummy({card.Width(), remaining - used});
        return;
    }
    Card card("tp_col_status", "探索明细");
    const float top = ImGui::GetCursorScreenPos().y;
    const float remaining = std::max(140.0f * scale, ImGui::GetContentRegionAvail().y - 16.0f * scale);
    const std::string official_error = AreaText(official, "error");
    const std::string collection_error = AreaText(collection, "error");
    const std::string& diagnostic = !official_error.empty() ? official_error : collection_error;
    const char* message = !diagnostic.empty() ? "读取官方探索数据失败" : "等待游戏同步官方探索数据";
    SmallText(message, muted);
    if (!diagnostic.empty()) SmallText(diagnostic.c_str(), red);
    const float used = ImGui::GetCursorScreenPos().y - top;
    if (remaining > used) ImGui::Dummy({card.Width(), remaining - used});
}

}
