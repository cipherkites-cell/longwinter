#include "Runtime/SettingsPage.h"
#include "Runtime/Shortcut.h"

#include "Apply/Thermometer.h"
#include "Mapper/IniWriter.h"
#include "Mapper/KeyNames.h"
#include "Mapper/SettingsCatalog.h"
#include "Runtime/Contract.h"
#include "Runtime/ClothingPage.h"
#include "Runtime/Intro.h"
#include "Runtime/Settings.h"
#include "Runtime/SliderArrows.h"
#include "Runtime/Thermometer.h"
#include "Version.h"

// After the CommonLib headers (the precompiled header): SKSEMenuFramework.h
// names RE::InputEvent and std::filesystem without including them.
#include <filesystem>
#include "SKSEMenuFramework.h"

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <string>
#include <utility>
#include <vector>

namespace Longwinter::Runtime::SettingsPage
{
    namespace
    {
        using Mapper::SettingKind;

        // One AddSectionItem per catalog page; the SMF calls a plain function,
        // so each page gets its own instantiation.
        constexpr std::size_t kMaxPages = 24;

        // Registration state for the legacy Papyrus settings bridge.
        std::atomic<bool> g_active{ false };

        // Summary page for the player's current conditions.
        constexpr std::string_view kStatusPage = "生存状态";

        // What the widget holds while the player drags or types: the file is
        // written once, when the widget is released (Honest Work D194 does
        // the same with IsAnyItemActive).
        struct Pending
        {
            bool editing = false;
            float number = 0.0f;
            std::string text;
        };

        std::vector<Pending>& PendingValues()
        {
            static std::vector<Pending> values(Mapper::SettingsCatalog().size());
            return values;
        }

        // An ini edited with the game running reaches the page within a
        // second: the file time is checked at most once a second.
        void RefreshFromDisk()
        {
            using clock = std::chrono::steady_clock;
            static std::atomic<long long> last{ 0 };
            const long long now = std::chrono::duration_cast<std::chrono::milliseconds>(
                clock::now().time_since_epoch()).count();
            if (now - last.load() < 1000) {
                return;
            }
            last = now;
            Settings::ReloadIfFileChanged();
        }

        float Number(std::string_view text)
        {
            try {
                return std::stof(std::string(text));
            } catch (...) {
                return 0.0f;
            }
        }

        void RememberDrag(Pending& pending, const Mapper::SliderEdit& edit, float value)
        {
            pending.editing = edit.KeepDrag(pending.editing);
            if (pending.editing) {
                pending.number = value;
            }
        }

        void Save(const Mapper::SettingEntry& entry, const std::string& value)
        {
            Settings::Write(entry.section, entry.key, value);
        }

        constexpr int kCaptureWaiting = -2;
        constexpr int kCaptureCancel = -1;
        std::atomic<int> g_captured_key = kCaptureWaiting;
        std::optional<std::size_t> g_capture_entry;
        std::chrono::steady_clock::time_point g_capture_started;

        void DrawReset()
        {
            static const char* result = nullptr;
            constexpr const char* title = "恢复长冬默认设置？";
            if (ImGuiMCP::Button("恢复默认")) {
                // Opening the confirmation moves focus away from the old controls.
                for (auto& pending : PendingValues()) {
                    pending = {};
                }
                g_capture_entry.reset();
                Shortcut::capture_until.store(0);
                result = nullptr;
                ImGuiMCP::OpenPopup(title);
            }
            if (ImGuiMCP::BeginPopupModal(title, nullptr, ImGuiMCP::ImGuiWindowFlags_AlwaysAutoResize)) {
                ImGuiMCP::TextUnformatted("是否恢复菜单设置，包括快捷键与 HUD 位置？");
                ImGuiMCP::TextUnformatted("你对每件衣物的单独调整会保留。");
                if (ImGuiMCP::Button("恢复默认")) {
                    switch (Settings::ResetToDefaults()) {
                    case Settings::ResetResult::Applied:
                        result = "已恢复默认设置。";
                        break;
                    case Settings::ResetResult::AlreadyDefault:
                        result = "设置已处于默认值。";
                        break;
                    case Settings::ResetResult::Failed:
                        result = "无法恢复默认值。请确认 Longwinter.user.ini 可写后重试。";
                        break;
                    }
                    ImGuiMCP::CloseCurrentPopup();
                }
                ImGuiMCP::SameLine();
                if (ImGuiMCP::Button("取消")) {
                    ImGuiMCP::CloseCurrentPopup();
                }
                ImGuiMCP::EndPopup();
            }
            if (result) {
                ImGuiMCP::TextWrapped("%s", result);
            }
        }

        bool __stdcall CaptureKey(RE::InputEvent* event)
        {
            if (!Shortcut::Capturing()) {
                return false;
            }
            for (auto* e = event; e; e = e->next) {
                auto* button = e->AsButtonEvent();
                if (!button || button->device != RE::INPUT_DEVICE::kKeyboard || !button->IsDown()) {
                    continue;
                }
                const int code = static_cast<int>(button->GetIDCode());
                switch (code) {
                case 0x1D: case 0x9D: // Control
                case 0x38: case 0xB8: // Alt
                case 0x2A: case 0x36: // Shift
                    continue;
                default:
                    break;
                }
                if (code > 0 && code <= Mapper::kShortcutKeyMask) {
                    int waiting = kCaptureWaiting;
                    g_captured_key.compare_exchange_strong(waiting, code == 1 ? kCaptureCancel : code | Shortcut::Modifiers());
                    return true;
                }
            }
            return false;
        }

        void DrawEntry(std::size_t index, const Mapper::SettingEntry& entry)
        {
            auto& pending = PendingValues()[index];
            const std::string label(entry.label);
            const std::string section(entry.section);
            const std::string key(entry.key);
            bool slider_hovered = false;
            ImGuiMCP::PushID(static_cast<int>(index));

            switch (entry.kind) {
            case SettingKind::Bool:
                {
                    bool value = Settings::BoolOr(section, key, Number(entry.def) != 0.0f);
                    if (ImGuiMCP::Checkbox(label.c_str(), &value)) {
                        Save(entry, Mapper::FormatIniBool(value));
                    }
                    break;
                }
            case SettingKind::Choice:
                {
                    // D171: the value is the index of the name.
                    const auto names = Mapper::SettingChoices(entry);
                    std::vector<std::string> owned(names.begin(), names.end());
                    std::vector<const char*> items;
                    for (const auto& name : owned) {
                        items.push_back(name.c_str());
                    }
                    int value = Settings::IntOr(section, key, static_cast<int>(Number(entry.def)));
                    if (value < 0 || value >= static_cast<int>(items.size())) {
                        value = static_cast<int>(Number(entry.def));
                    }
                    if (!items.empty() && ImGuiMCP::Combo(label.c_str(), &value, items.data(), static_cast<int>(items.size()))) {
                        Save(entry, Mapper::FormatIniInt(value));
                    }
                    break;
                }
            case SettingKind::Key:
                {
                    const int code = Settings::IntOr(section, key, static_cast<int>(Number(entry.def)));
                    const auto now = std::chrono::steady_clock::now();
                    if (g_capture_entry == index) {
                        const int result = g_captured_key.load();
                        if (result != kCaptureWaiting || now - g_capture_started >= std::chrono::seconds(15)) {
                            g_capture_entry.reset();
                            Shortcut::capture_until.store(0);
                            if (result > 0) {
                                Save(entry, Mapper::FormatIniInt(result));
                            }
                        } else {
                            Shortcut::capture_until.store((now + std::chrono::milliseconds(500)).time_since_epoch().count());
                        }
                    }
                    const std::string button = label + ": " + (g_capture_entry == index ?
                        "按下按键，Esc 取消" : Mapper::ShortcutName(code));
                    if (ImGuiMCP::Button(button.c_str())) {
                        if (g_capture_entry == index) {
                            g_capture_entry.reset();
                            Shortcut::capture_until.store(0);
                        } else {
                            g_captured_key.store(kCaptureWaiting);
                            g_capture_started = now;
                            g_capture_entry = index;
                            Shortcut::capture_until.store((now + std::chrono::milliseconds(500)).time_since_epoch().count());
                        }
                    }
                    if (entry.def == "0" && code != 0) {
                        ImGuiMCP::SameLine();
                        if (ImGuiMCP::Button("清除")) {
                            g_capture_entry.reset();
                            Shortcut::capture_until.store(0);
                            Save(entry, "0");
                        }
                    }
                    break;
                }
            case SettingKind::Int:
                {
                    const int saved = Settings::IntOr(section, key, static_cast<int>(Number(entry.def)));
                    int value = pending.editing ? static_cast<int>(pending.number) : saved;
                    const auto edit = SliderArrows::Int(label.c_str(), value, static_cast<int>(entry.min), static_cast<int>(entry.max));
                    if (edit.Commit(pending.editing) && value != saved) {
                        Save(entry, Mapper::FormatIniInt(value));
                    }
                    RememberDrag(pending, edit, static_cast<float>(value));
                    slider_hovered = edit.hovered;
                    break;
                }
            case SettingKind::Float:
                {
                    const float saved = Settings::FloatOr(section, key, Number(entry.def));
                    float value = pending.editing ? pending.number : saved;
                    const auto edit = SliderArrows::Float(label.c_str(), value, entry.min, entry.max, entry.decimals);
                    if (edit.Commit(pending.editing)) {
                        const float final = edit.stepped ? value : Mapper::RoundSlider(value, entry.decimals);
                        if (final != saved) {
                            Save(entry, Mapper::FormatIniFloat(final));
                        }
                    }
                    RememberDrag(pending, edit, value);
                    slider_hovered = edit.hovered;
                    break;
                }
            case SettingKind::Text:
                {
                    if (!pending.editing) {
                        pending.text = Settings::Text(section, key).value_or(std::string(entry.def));
                    }
                    std::array<char, 256> buffer{};
                    pending.text.copy(buffer.data(), buffer.size() - 1);
                    if (ImGuiMCP::InputText(label.c_str(), buffer.data(), buffer.size())) {
                        pending.text = buffer.data();
                    }
                    if (ImGuiMCP::IsItemActive()) {
                        pending.editing = true;
                    }
                    if (pending.editing && ImGuiMCP::IsItemDeactivatedAfterEdit()) {
                        // Refused (empty, ; or #): the next frame shows the file again.
                        Save(entry, pending.text);
                    }
                    if (!ImGuiMCP::IsItemActive()) {
                        pending.editing = false;
                    }
                    break;
                }
            }
            if (slider_hovered || ImGuiMCP::IsItemHovered()) {
                // D171: a player entry says what it changes in the game; an
                // advanced one keeps the ini line.
                if (!entry.help.empty()) {
                    ImGuiMCP::SetTooltip("%s", std::string(entry.help).c_str());
                } else {
                    ImGuiMCP::SetTooltip("[%s] %s，默认 %s", section.c_str(), key.c_str(), std::string(entry.def).c_str());
                }
            }
            ImGuiMCP::PopID();
        }

        void DrawPage(std::size_t page_index)
        {
            const auto pages = Mapper::SettingsPages();
            if (page_index >= pages.size()) {
                return;
            }
            RefreshFromDisk();
            // D181: each page says what it is; the save line is the same on all.
            const std::string intro(Mapper::PageIntro(pages[page_index]));
            if (!intro.empty()) {
                ImGuiMCP::TextWrapped("%s", intro.c_str());
            }
            ImGuiMCP::TextWrapped("%s", "改动会写入 Longwinter.user.ini，并在下次更新时生效。");
            if (page_index == 0) {
                DrawReset();
            }
            ImGuiMCP::Separator();
            const auto catalog = Mapper::SettingsCatalog();
            for (std::size_t i = 0; i < catalog.size(); ++i) {
                if (catalog[i].page == pages[page_index]) {
                    DrawEntry(i, catalog[i]);
                }
            }
        }

        // D180: the level in play by the menu's name for it; a test run's
        // [Debug] iNivel wins over the menu, and the line says so (as the
        // MCM Status did).
        std::string DifficultyText()
        {
            const auto* entry = Mapper::FindSetting("Geral", "iDificuldade");
            const auto names = entry ? Mapper::SettingChoices(*entry) : std::vector<std::string_view>{};
            const auto name = [&](int a_value) {
                return a_value >= 0 && a_value < static_cast<int>(names.size()) ? std::string(names[static_cast<std::size_t>(a_value)])
                                                                                : std::to_string(a_value);
            };
            const int forced = Settings::IntOr("Debug", "iNivel", -1);
            if (forced >= 0 && forced <= 2) {
                return name(forced) + "（测试设置）";
            }
            return name(Settings::IntOr("Geral", "iDificuldade", 1));
        }

        void __stdcall RenderStatus()
        {
            RefreshFromDisk();
            const auto reading = Contract::Read(0x14);
            const int stage = std::clamp(reading.stage, 0, 9);
            ImGuiMCP::Text("模组版本：%s", Version::kString);
            ImGuiMCP::Text("体温：%.1f", reading.temperature);
            ImGuiMCP::Text("当前阶段：%s", Apply::ThermometerStageName(static_cast<Engine::Thermal::Stage>(stage)));
            const auto snapshot = Thermometer::Snapshot();
            ImGuiMCP::Text("遮蔽：%s", Apply::ShelterStatus(snapshot.input.shelter, reading.sheltered));
            ImGuiMCP::Text("难度：%s", DifficultyText().c_str());
            ImGuiMCP::TextWrapped("%s", "打开「衣物」页可查看并调整你身上的物品。");
            // D255: the reading the power shows, and what each worn piece does.
            if (snapshot.valid) {
                ImGuiMCP::Separator();
                for (const auto& line : Apply::ReadingLines(snapshot.input, snapshot.params, snapshot.thermometer)) {
                    ImGuiMCP::TextWrapped("%s", line.c_str());
                }
                ImGuiMCP::Separator();
                if (snapshot.pieces.empty()) {
                    ImGuiMCP::Text("%s", "穿着：没有任何遮挡身体的物品。");
                } else {
                    ImGuiMCP::Text("%s", "穿着（保暖、挡风）：");
                    for (const auto& piece : snapshot.pieces) {
                        const std::string line = Apply::PieceLine(
                            piece.name, piece.insulation, piece.sealing, snapshot.params, piece.outer_cloak);
                        ImGuiMCP::BulletText("%s", line.c_str());
                    }
                }
            }
            // Fase 18 (D323): another copy of the guide book.
            ImGuiMCP::Separator();
            if (ImGuiMCP::Button("取一份《长冬手记》")) {
                Intro::GiveGuide("smf");
            }
            // Conserto rodada 10 C (D343): the first run, off for good or back in this game.
            bool refused = Intro::Refused();
            if (ImGuiMCP::Checkbox("永不再显示首次运行消息（所有游戏）", &refused)) {
                Intro::SetRefused(refused, "smf");
            }
            if (ImGuiMCP::Button("在本局游戏中重新显示首次运行消息")) {
                Intro::ResetSeen("smf");
            }
            ImGuiMCP::Separator();
            ImGuiMCP::TextWrapped("%s", "设置会立即保存，并在下次更新时生效。进阶页面排在最后。");
        }

        template <std::size_t N>
        void __stdcall RenderPage()
        {
            DrawPage(N);
        }

        template <std::size_t... N>
        constexpr std::array<SKSEMenuFramework::Model::RenderFunction, sizeof...(N)> MakeRenderers(
            std::index_sequence<N...>)
        {
            return { &RenderPage<N>... };
        }

        constexpr auto kRenderers = MakeRenderers(std::make_index_sequence<kMaxPages>{});
    }

    void Register()
    {
        if (!SKSEMenuFramework::IsInstalled()) {
            spdlog::info("SettingsPage: SKSE Menu Framework not installed. Settings are available in Longwinter.user.ini.");
            return;
        }
        const auto pages = Mapper::SettingsPages();
        SKSEMenuFramework::SetSection("长冬");
        SKSEMenuFramework::AddSectionItem(std::string(kStatusPage), RenderStatus);
        SKSEMenuFramework::AddSectionItem("衣物", ClothingPage::Render);
        std::size_t added = 0;
        for (std::size_t i = 0; i < pages.size() && i < kRenderers.size(); ++i) {
            SKSEMenuFramework::AddSectionItem(std::string(pages[i]), kRenderers[i]);
            ++added;
        }
        if (added < pages.size()) {
            spdlog::warn("SettingsPage: {} of {} pages registered (raise kMaxPages).", added, pages.size());
        }
        SKSEMenuFramework::AddInputEvent(&CaptureKey);
        g_active = added > 0;
        spdlog::info("SettingsPage: Status, Clothing and {} settings pages registered in SKSE Menu Framework {}.",
            added, SKSEMenuFramework::GetMenuFrameworkVersion());
    }

    bool Active()
    {
        return g_active.load();
    }
}
