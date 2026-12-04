#pragma once
#include <Windows.h>
#include <array>
#include <cstdint>
#include <string>

namespace kibo::hotkeys {
inline constexpr std::uint32_t default_menu_key = VK_PRIOR;

// Original format: hotkey.<name>=<vk>,<mod>,<hold> (RVA 0xA70D0).
// Modifiers are an exact mask: Ctrl=1, Shift=2, Alt=4 (RVA 0xA15A0).
struct Binding {
    std::uint32_t vk{};
    std::uint32_t modifiers{};
    bool hold{};
    bool operator==(const Binding&) const = default;
};
struct State {
    Binding binding{};
    bool down{};
    bool lost_focus{};
};
struct Frame {
    std::array<bool, 256> down{};
    std::array<bool, 256> pressed{};
    std::uint32_t modifiers{};
    bool active{};
};
struct Event {
    bool active{};
    bool pressed{};
    bool down{};
    bool changed{};
};
struct KeyEvent {
    std::uint32_t vk{};
    bool down{}, repeat{};
};
// Serialized by RenderBridge's shortcut lock. Worker and Present consume the
// same physical high-bit edge; window messages never change this phase.
struct ShortcutState {
    Binding binding{};
    bool down{}, initialized{};
};

bool Valid(const Binding& binding) noexcept;
// Window owner thread only. Records actual window input, without generating input.
void OnWindowMessage(HWND window, UINT message, WPARAM key, LPARAM flags) noexcept;
KeyEvent DecodeKeyEvent(UINT message, WPARAM key, LPARAM flags) noexcept;
KeyEvent OnRawKeyboard(HWND window, const RAWKEYBOARD& keyboard) noexcept;
// Samples the native high bit even outside focus or while recording a binding.
// Safe on Worker or Present; never consumes feature/native message latches.
Frame ReadShortcutFrame(HWND window, const Binding& binding) noexcept;
// The initial sample and a changed binding establish a baseline without toggling.
// Every sample updates down, including suppressed/background samples.
bool ShortcutPressed(const Binding& binding, ShortcutState& state, const Frame& frame,
                     bool suppressed = false) noexcept;
// Game/owner thread once per frame. Do not call from Render.
Frame ReadFrame() noexcept;
// Window owner thread only, for the configurable menu shortcut before Game setup.
// Uses the same physical key normalization and exact modifiers as feature bindings.
bool MatchesPress(const Binding& binding, UINT message, WPARAM key, LPARAM flags) noexcept;
// Consumes a prepared frame. Actions and toggle mode use pressed. Hold mode assigns
// the feature Boolean to down while active; release means false (RVA 0xA20F0).
Event Poll(const Binding& binding, State& state, const Frame& frame, bool enabled = true) noexcept;
// Render only; edits the binding and returns whether persistent values changed.
bool DrawBinding(const char* id, Binding& binding, bool allow_hold, float width = 86, float height = 26);
std::string KeyName(std::uint32_t vk);
bool Capturing() noexcept;
void CancelCapture() noexcept;
}


