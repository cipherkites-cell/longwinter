#include "Apply/Reading.h"

#include "Engine/Thermal/StageTable.h"
#include "Engine/Thermal/ThermalModel.h"

#include <algorithm>
#include <cmath>
#include <format>

namespace Longwinter::Apply
{
    namespace
    {
        using Engine::Thermal::Stage;

        float Finite(float value, float fallback)
        {
            return std::isfinite(value) ? value : fallback;
        }

        // Four bands from three lines: below the first is 0, at or past the
        // last is 3. A line that is not finite never counts as passed.
        int BandOf(float value, float first, float second, float third)
        {
            const float v = Finite(value, 0.0f);
            int band = 0;
            for (const float line : { first, second, third }) {
                if (std::isfinite(line) && v >= line) {
                    ++band;
                }
            }
            return band;
        }

        const char* TrendWords(PlaceTrend trend)
        {
            switch (trend) {
            case PlaceTrend::Cooling: return "正在变冷";
            case PlaceTrend::Warming: return "正在回暖";
            case PlaceTrend::Steady: break;
            }
            return "稳定";
        }

        // Where the body goes: the stage it settles in against the stage it
        // is in, and inside one stage the direction if it still moves.
        std::string BodyDirection(float body, Stage stage, float settled_body)
        {
            const float settled = Finite(settled_body, Finite(body, 0.0f));
            const Stage target = Engine::Thermal::ClassifyStage(settled);
            if (static_cast<int>(target) < static_cast<int>(stage)) {
                return std::format("正在降向 {}", ThermometerStageName(target));
            }
            if (static_cast<int>(target) > static_cast<int>(stage)) {
                return std::format("正在升向 {}", ThermometerStageName(target));
            }
            const float gap = settled - Finite(body, 0.0f);
            if (gap <= -1.0f) {
                return "缓慢降温";
            }
            if (gap >= 1.0f) {
                return "缓慢升温";
            }
            return "稳定";
        }
    }

    const char* ToString(PlaceTrend trend)
    {
        switch (trend) {
        case PlaceTrend::Cooling: return "降温中";
        case PlaceTrend::Warming: return "升温中";
        case PlaceTrend::Steady: break;
        }
        return "稳定";
    }

    int WarmthBand(float insulation, const ReadingParams& params)
    {
        return BandOf(insulation, params.aquece_leve, params.aquece_medio, params.aquece_muito);
    }

    int WindBand(float sealing, const ReadingParams& params)
    {
        return BandOf(sealing, params.veda_pouco, params.veda_metade, params.veda_muito);
    }

    const char* WarmthWords(int band)
    {
        switch (band) {
        case 1: return "略暖";
        case 2: return "暖和";
        case 3: return "很暖";
        default: break;
        }
        return "几乎不暖";
    }

    const char* WindWords(int band)
    {
        switch (band) {
        case 1: return "挡住少量风";
        case 2: return "挡住约一半风";
        case 3: return "挡住大部分风";
        default: break;
        }
        return "挡不住风";
    }

    int WetBand(float wetness, float line_damp, float line_wet, float line_soaked)
    {
        const float w = Finite(wetness, 0.0f);
        if (w <= 0.0f) {
            return 0;
        }
        // Any water at all is at least damp: the bar and the notices only say
        // "干燥" at zero (D160).
        return std::max(1, BandOf(w, line_damp, line_wet, line_soaked));
    }

    const char* WetWords(int band)
    {
        switch (band) {
        case 1: return "微湿";
        case 2: return "湿";
        case 3: return "湿透";
        default: break;
        }
        return "干燥";
    }

    void PlaceTrendMeter::Push(float value, float delta_seconds, float window_seconds)
    {
        if (!std::isfinite(value)) {
            return;
        }
        const float dt = std::isfinite(delta_seconds) && delta_seconds > 0.0f ? delta_seconds : 0.0f;
        const float window = std::isfinite(window_seconds) && window_seconds > 0.0f ? window_seconds : 0.0f;
        clock_ += dt;
        samples_.push_back({ clock_, value });
        // Keep the newest sample at or before the window's start as the
        // reference, and drop the ones older than it.
        const float start = clock_ - window;
        std::size_t drop = 0;
        while (drop + 1 < samples_.size() && samples_[drop + 1].at <= start) {
            ++drop;
        }
        if (window <= 0.0f) {
            drop = samples_.size() - 1;
        }
        samples_.erase(samples_.begin(), samples_.begin() + static_cast<std::ptrdiff_t>(drop));
    }

    PlaceTrend PlaceTrendMeter::Trend(float step) const
    {
        if (samples_.size() < 2 || !std::isfinite(step) || step <= 0.0f) {
            return PlaceTrend::Steady;
        }
        const float delta = samples_.back().value - samples_.front().value;
        if (delta >= step) {
            return PlaceTrend::Warming;
        }
        if (delta <= -step) {
            return PlaceTrend::Cooling;
        }
        return PlaceTrend::Steady;
    }

    bool WetFreezing(const Engine::Thermal::ThermalInput& input, const Engine::Thermal::ThermalParams& params)
    {
        const float wet = std::clamp(Finite(input.wetness, 0.0f), 0.0f, 1.0f)
                        * std::clamp(Finite(input.wet_weight, 1.0f), 0.0f, 1.0f);
        return wet > 0.0f && Finite(input.ambient_temp, 0.0f) < Finite(params.molhado_frio_limiar, 0.0f);
    }

    namespace
    {
        // Game hours left, as the Warm Inside effect says them.
        std::string HoursLeft(float hours)
        {
            if (hours >= 1.0f) {
                return std::format("{:.1f} 小时", hours);
            }
            return std::format("{} 分钟", (std::max)(1L, std::lround(hours * 60.0f)));
        }
    }

    const char* ShelterStatus(ShelterKind shelter, bool sheltered)
    {
        if (shelter == ShelterKind::ExternalColdTent) {
            return "是（仅防寒）";
        }
        return sheltered ? "是" : "否";
    }

    std::vector<std::string> ReadingLines(const ReadingInput& input, const ReadingParams& params,
        const ThermometerParams& thermometer)
    {
        std::vector<std::string> lines;
        lines.reserve(kReadingLines);

        // 1. The place: its band word (the widget's, D211) and the trend.
        const float place = Finite(input.place, 0.0f);
        const Stage band = Engine::Thermal::ClassifyStage(place);
        lines.push_back(std::format("此地：{}（{}），{}。", PlaceBandName(band), std::lround(place), TrendWords(input.trend)));

        // 2. The body, as the thermometer presents it, and where it goes.
        lines.push_back(std::format("{}，{}。",
            FormatThermometer(input.body, input.stage, false, thermometer.modo, false),
            BodyDirection(input.body, input.stage, input.settled_body)));

        // 3. The clothing on its two axes.
        lines.push_back(std::format("衣物：{}，{}。", WarmthWords(WarmthBand(input.insulation, params)),
            WindWords(WindBand(input.sealing, params))));

        // 4. The water in the clothing.
        const int wet = WetBand(input.wetness, input.line_damp, input.line_wet, input.line_soaked);
        if (wet == 0) {
            lines.push_back("你的衣物是干的。");
        } else {
            const float net = Finite(input.wet_net, 0.0f);
            const char* trend = net > 1.0e-5f ? "越来越湿" : (net < -1.0e-5f ? "正在变干" : "不会变干");
            lines.push_back(std::format("你的衣物{}，{}{}。", WetWords(wet), trend,
                input.wet_freezing ? "，且在寒冷中结冰" : ""));
        }

        // 5. The shelter, and why it shelters.
        switch (input.shelter) {
        case ShelterKind::Conjured:
            lines.push_back("有遮蔽：身处召唤场中，隔绝风与天气。");
            break;
        case ShelterKind::Indoors:
            lines.push_back("有遮蔽：身处室内，隔绝风与天气。");
            break;
        case ShelterKind::Tent:
            lines.push_back("有遮蔽：身处帐篷中，隔绝风与天气。");
            break;
        case ShelterKind::MakeshiftTent:
            lines.push_back("有遮蔽：身处简易帐篷中，挡住大部分风。");
            break;
        case ShelterKind::ExternalColdTent:
            lines.push_back("帐篷为你挡住了寒冷。雨雪仍会影响你。");
            break;
        case ShelterKind::Open:
            lines.push_back("无遮蔽：身处露天。");
            break;
        }

        // 6. The fire: near or not, and whether it is enough. Enough = with
        // everything as it is now, the body settles at Chilly or warmer.
        if (!(Finite(input.fire_heat, 0.0f) > 0.0f)) {
            lines.push_back("附近没有火。");
        } else {
            const Stage settled = Engine::Thermal::ClassifyStage(Finite(input.settled_body, 0.0f));
            lines.push_back(static_cast<int>(settled) >= static_cast<int>(Stage::Fresco)
                                ? "附近有火，能让你保持温暖。"
                                : "附近有火，但不足以维持你的体温。");
        }

        // 7. Fase 15 (D283): warm inside, only while hot food or drink runs.
        {
            const float food = (std::max)(0.0f, Finite(input.hot_food_hours, 0.0f));
            const float drink = (std::max)(0.0f, Finite(input.hot_drink_hours, 0.0f));
            if (food > 0.0f && drink > 0.0f) {
                lines.push_back(std::format("内在暖意：热食（{}）与热饮（{}）。", HoursLeft(food), HoursLeft(drink)));
            } else if (food > 0.0f) {
                lines.push_back(std::format("内在暖意：热食，还剩 {}。", HoursLeft(food)));
            } else if (drink > 0.0f) {
                lines.push_back(std::format("内在暖意：热饮，还剩 {}。", HoursLeft(drink)));
            }
            const float alcohol = (std::max)(0.0f, Finite(input.alcohol_hours, 0.0f));
            if (drink == 0.0f && alcohol > 0.0f) {
                lines.push_back(std::format("酒类暖意：还剩 {}。", HoursLeft(alcohol)));
            }
        }
        if (input.survival_perk_points && input.camping_perk_points) {
            lines.push_back(std::format("可用专长点——生存 {}、露营 {}。",
                *input.survival_perk_points, *input.camping_perk_points));
        }
        if (input.perk_level_cap) {
            lines.push_back(std::format("你的设置把两个技能树的专长等级需求上限设为 {}。",
                *input.perk_level_cap));
        }
        return lines;
    }

    std::string ReadingBoxText(const std::vector<std::string>& lines)
    {
        std::string text;
        for (const auto& line : lines) {
            if (!text.empty()) {
                text += '\n';
            }
            text += line;
        }
        return text;
    }

    std::string ReadingLogText(const std::vector<std::string>& lines)
    {
        std::string text;
        for (const auto& line : lines) {
            if (!text.empty()) {
                text += " | ";
            }
            text += line;
        }
        return text;
    }

    std::string PieceLine(const std::string& name, float insulation, float sealing, const ReadingParams& params,
        bool outer_cloak)
    {
        const float ins = std::max(0.0f, Finite(insulation, 0.0f));
        const float seal = std::clamp(Finite(sealing, 0.0f), 0.0f, 1.0f);
        const std::string_view label = name.empty() ? "（无名称）" : std::string_view(name);
        if (outer_cloak) {
            return std::format("{}（外层）：+{} 保暖，+{}% 挡风",
                label, std::lround(ins), std::lround(seal * 100.0f));
        }
        return std::format("{}：{}，{}（{}，{}%）", label,
            WarmthWords(WarmthBand(ins, params)), WindWords(WindBand(seal, params)), std::lround(ins),
            std::lround(seal * 100.0f));
    }

    const char* CauseName(Cause cause)
    {
        switch (cause) {
        case Cause::Vento: return "wind";
        case Cause::Suor: return "sweat";
        case Cause::Molhado: return "wet_cold";
        }
        return "?";
    }

    std::string CauseText(Cause cause, const CauseParams& params)
    {
        static const CauseParams kDefaults{};
        const auto pick = [](const std::string& text, const std::string& fallback) {
            return text.empty() ? fallback : text;
        };
        switch (cause) {
        case Cause::Vento: return pick(params.texto_vento, kDefaults.texto_vento);
        case Cause::Suor: return pick(params.texto_suor, kDefaults.texto_suor);
        case Cause::Molhado: return pick(params.texto_molhado, kDefaults.texto_molhado);
        }
        return {};
    }

    bool CauseFlags::Get(Cause cause) const
    {
        switch (cause) {
        case Cause::Vento: return vento;
        case Cause::Suor: return suor;
        case Cause::Molhado: return molhado;
        }
        return false;
    }

    CauseFlags CausesOf(const Engine::Thermal::ThermalInput& input, const Engine::Thermal::ThermalParams& thermal,
        float line_wet, const CauseParams& params)
    {
        CauseFlags out;
        // The same terms the core builds its target from (ThermalModel.cpp,
        // passo 2): the environment, the insulation the water leaves, the
        // clothed target and the activity.
        const float wet_body = std::clamp(Finite(input.wetness, 0.0f), 0.0f, 1.0f)
                             * std::clamp(Finite(input.wet_weight, 1.0f), 0.0f, 1.0f);
        const float env = Engine::Thermal::EffectiveEnvironment(input, thermal);
        const float insulation = Engine::Thermal::EffectiveInsulation(input, wet_body, thermal);
        const float target = Engine::Thermal::ClothedTarget(env, insulation, thermal, wet_body) + Finite(input.activity, 0.0f);
        const float sealing = std::clamp(Finite(input.clothing_sealing, 0.0f), 0.0f, 1.0f);

        out.vento = params.vento && Finite(input.wind_raw, 0.0f) <= -std::max(0.0f, Finite(params.vento_forte, 0.0f))
                 && sealing < Finite(params.vedacao_baixa, 0.0f) && target < 0.0f;

        const float trapped = env > 0.0f ? env * Engine::Thermal::HeatRetention(insulation, thermal) : 0.0f;
        out.suor = params.suor && env > 0.0f && trapped >= Finite(params.suor_extra, 0.0f) && trapped > 0.0f
                && target >= Engine::Thermal::kStageBorders[4];

        out.molhado = params.molhado && wet_body > 0.0f && wet_body >= Finite(line_wet, 1.0f) && target < 0.0f
                   && Engine::Thermal::SumHeatSources(input.heat_sources, thermal) < Finite(thermal.molhado_calor_limiar, 5.0f);
        return out;
    }

    std::vector<CauseEvent> CauseGate::Step(const CauseFlags& now, float delta_seconds, float interval_seconds,
        bool stage_spoke)
    {
        std::vector<CauseEvent> events;
        const float dt = std::isfinite(delta_seconds) && delta_seconds > 0.0f ? delta_seconds : 0.0f;
        const float interval = std::isfinite(interval_seconds) ? interval_seconds : 0.0f;
        for (std::size_t i = 0; i < kCauseCount; ++i) {
            const auto cause = static_cast<Cause>(i);
            Slot& slot = slots_[i];
            slot.since_shown += dt;
            if (!now.Get(cause)) {
                slot.active = false;
                continue;
            }
            if (slot.active) {
                continue;
            }
            if (stage_spoke) {
                events.push_back({ cause, false, "stage_tick" }); // retried on the next tick
                continue;
            }
            slot.active = true;
            if (slot.since_shown < interval) {
                events.push_back({ cause, false, "lock" });
                continue;
            }
            slot.since_shown = 0.0f;
            events.push_back({ cause, true, "new" });
        }
        return events;
    }
}
