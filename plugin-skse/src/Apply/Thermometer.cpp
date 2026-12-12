#include "Apply/Thermometer.h"

#include "Engine/Thermal/StageTable.h"

#include <algorithm>
#include <cctype>
#include <cmath>
#include <format>

namespace Longwinter::Apply
{
    const char* ThermometerStageName(Engine::Thermal::Stage stage)
    {
        using Engine::Thermal::Stage;
        switch (stage) {
        case Stage::Morte:
            return "冻死";
        case Stage::Hipotermia:
            return "失温";
        case Stage::Congelando:
            return "冻僵";
        case Stage::ComFrio:
            return "寒冷";
        case Stage::Fresco:
            return "微凉";
        case Stage::Morno:
            return "舒适";
        case Stage::Quente:
            return "温暖";
        case Stage::Superaquecido:
            return "过热";
        case Stage::Exaustao:
            return "中暑衰竭";
        case Stage::Desmaio:
            return "昏厥";
        default:
            return "舒适";
        }
    }

    std::string ThermometerBar(float body_temp)
    {
        const float t = std::isfinite(body_temp) ? std::clamp(body_temp, -100.0f, 100.0f) : 0.0f;
        const int cells = static_cast<int>(std::lround(std::fabs(t) / 10.0f));
        std::string bar = "[";
        for (int i = kThermometerHalfCells; i >= 1; --i) {
            bar += (t < 0.0f && i <= cells) ? '=' : '-';
        }
        bar += '|';
        for (int i = 1; i <= kThermometerHalfCells; ++i) {
            bar += (t > 0.0f && i <= cells) ? '=' : '-';
        }
        bar += ']';
        return bar;
    }

    std::string FormatThermometer(float body_temp, Engine::Thermal::Stage stage, bool sheltered, int mode,
        bool show_sheltered)
    {
        const float t = std::isfinite(body_temp) ? body_temp : 0.0f;
        const std::string tag = (show_sheltered && sheltered) ? "［有遮蔽］" : "";
        const std::string number = std::format("{:.1f} {}{}", t, ThermometerStageName(stage), tag);
        switch (mode) {
        case 0:
            return "体温 " + ThermometerBar(t);
        case 1:
            return "体温 " + number;
        default:
            return "体温 " + ThermometerBar(t) + " " + number;
        }
    }

    bool ThermometerClock::Step(const ThermometerParams& params, float delta_seconds, const std::string& text)
    {
        if (!ThermometerTicks(params)) {
            return false;
        }
        const float dt = std::isfinite(delta_seconds) && delta_seconds > 0.0f ? delta_seconds : 0.0f;
        since_sent += dt;
        since_repeat += dt;
        const float interval = std::isfinite(params.intervalo) && params.intervalo > 0.0f ? params.intervalo : 5.0f;
        if (since_sent < interval) {
            return false;
        }
        if (text == last_text && since_repeat < kThermometerRepeatSeconds) {
            return false;
        }
        since_sent = 0.0f;
        since_repeat = 0.0f;
        last_text = text;
        return true;
    }

    const char* PlaceBandName(Engine::Thermal::Stage band)
    {
        using Engine::Thermal::Stage;
        switch (band) {
        case Stage::Morte: return "严寒致死";
        case Stage::Hipotermia: return "刺骨严寒";
        case Stage::Congelando: return "冻僵";
        case Stage::ComFrio: return "寒冷";
        case Stage::Fresco: return "微凉";
        case Stage::Morno: return "温和";
        case Stage::Quente: return "温暖";
        case Stage::Superaquecido: return "炎热";
        case Stage::Exaustao: return "灼热";
        case Stage::Desmaio: return "致命高温";
        }
        return "温和";
    }

    ThermometerWidgetReading BodyWidget(float body_temp, Engine::Thermal::Stage stage)
    {
        using Engine::Thermal::Stage;
        const float t = std::isfinite(body_temp) ? std::clamp(body_temp, -999.0f, 999.0f) : 0.0f;
        ThermometerWidgetReading out;
        out.band = stage;
        std::string word = ThermometerStageName(stage);
        for (char& c : word) {
            c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
        }
        out.text = std::format("{} {}", std::lround(t), word);
        const int index = static_cast<int>(stage);
        out.side = index <= static_cast<int>(Stage::Fresco) ? -1 : (index >= static_cast<int>(Stage::Quente) ? 1 : 0);
        return out;
    }

    WidgetOrigin BodyWidgetOrigin(int place, float x0, float y0, float width, float height, float gap)
    {
        if (place == 1) {
            return { x0 + width + gap, y0 };
        }
        return { x0, y0 + height + gap };
    }

    BarPlacement PlaceBars(const ThermometerParams& params, float screen_w, float screen_h)
    {
        const float w = std::isfinite(screen_w) && screen_w > 0.0f ? screen_w : 1920.0f;
        const float h = std::isfinite(screen_h) && screen_h > 0.0f ? screen_h : 1080.0f;
        const auto finite = [](float v, float fallback) { return std::isfinite(v) ? v : fallback; };
        const float sc = HudScaleOf(params);
        const float barW = kBarWidth * sc;
        const float barH = kBarHeight * sc;
        const float wetH = kWetBarHeight * sc;
        const float gap = kBarGap * sc;
        const auto left = [&](float centre) {
            return std::clamp(std::clamp(finite(centre, 0.5f), 0.0f, 1.0f) * w - barW * 0.5f, 0.0f, (std::max)(0.0f, w - barW));
        };
        const auto top = [&](float y, float height) { return std::clamp(finite(y, 0.0f), 0.0f, (std::max)(0.0f, h - height)); };
        BarPlacement out;
        out.bar_x = left(params.barra_x);
        out.bar_y = top(params.barra_y, barH);
        if (params.umidade_lugar) {
            out.wet_x = left(params.umidade_x);
            out.wet_y = top(params.umidade_y, wetH);
        } else {
            out.wet_x = out.bar_x;
            out.wet_y = out.bar_y + barH + gap;
        }
        return out;
    }

    bool MenuHidesHud(std::string_view name, std::uint32_t flags)
    {
        static constexpr std::string_view kByName[] = { "Loading Menu", "Fader Menu", "Mist Menu", "Main Menu", "InventoryMenu",
            "MagicMenu", "MapMenu", "StatsMenu", "Journal Menu", "TweenMenu", "ContainerMenu", "BarterMenu", "GiftMenu",
            "Crafting Menu", "Lockpicking Menu", "Book Menu", "Sleep/Wait Menu", "RaceSex Menu", "Training Menu",
            "Dialogue Menu", "Credits Menu", "Console", "MessageBoxMenu", "Console Native UI Menu", "Creation Club Menu",
            "Mod Manager Menu", "Kinect Menu", "SafeZoneMenu", "Tutorial Menu", "Favorites Menu", "Quantity Menu" };
        if (name == "HUD Menu" || name == "Cursor Menu") {
            return false; // the HUD itself, and the cursor that comes with a menu already counted
        }
        for (const auto n : kByName) {
            if (n == name) {
                return true;
            }
        }
        if ((flags & kMenuAlwaysOpen) != 0) {
            return false;
        }
        return (flags & (kMenuPausesGame | kMenuUsesCursor | kMenuModal)) != 0;
    }

    WidgetPlacement PlaceWidgets(const ThermometerParams& params, bool thermometer_on, float screen_w, float screen_h,
        WidgetSize thermometer, WidgetSize body, float gap)
    {
        const auto finite = [](float v, float fallback) { return std::isfinite(v) ? v : fallback; };
        const auto clampx = [&](float x, float w) { return std::clamp(finite(x, 0.0f), 0.0f, (std::max)(0.0f, screen_w - w)); };
        const auto clampy = [&](float y, float h) { return std::clamp(finite(y, 0.0f), 0.0f, (std::max)(0.0f, screen_h - h)); };
        WidgetPlacement out;
        out.thermometer = { clampx(screen_w * finite(params.widget_x, 0.0f), thermometer.w),
            clampy(params.widget_y, thermometer.h) };
        WidgetOrigin at;
        if (params.corpo_widget_lugar == kBodyWidgetOwnPlace) {
            at = { screen_w * finite(params.corpo_widget_x, 0.0f), finite(params.corpo_widget_y, 0.0f) };
        } else if (thermometer_on) {
            at = BodyWidgetOrigin(params.corpo_widget_lugar, out.thermometer.x, out.thermometer.y, thermometer.w,
                thermometer.h, gap);
        } else {
            at = { screen_w * finite(params.widget_x, 0.0f), finite(params.widget_y, 0.0f) };
        }
        out.body = { clampx(at.x, body.w), clampy(at.y, body.h) };
        return out;
    }

    ThermometerWidgetReading ThermometerWidget(float place_ambient)
    {
        using Engine::Thermal::Stage;
        const float t = std::isfinite(place_ambient) ? std::clamp(place_ambient, -999.0f, 999.0f) : 0.0f;
        ThermometerWidgetReading out;
        out.band = Engine::Thermal::ClassifyStage(t);
        const long rounded = std::lround(t);
        std::string word = PlaceBandName(out.band);
        for (char& c : word) {
            c = static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
        }
        out.text = std::format("{} {}", rounded, word);
        const int index = static_cast<int>(out.band);
        out.side = index <= static_cast<int>(Stage::Fresco) ? -1 : (index >= static_cast<int>(Stage::Quente) ? 1 : 0);
        return out;
    }
}
