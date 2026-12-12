#include "Apply/StageEffect.h"
#include "Engine/Thermal/ThermalModel.h"

#include "Apply/Frostbite.h"
#include "Engine/Thermal/DifficultyTable.h"

#include <algorithm>
#include <array>
#include <cmath>
#include <format>

namespace Longwinter::Apply
{
    namespace
    {
        using Engine::Thermal::Stage;

        int Percent(float fraction)
        {
            if (!std::isfinite(fraction)) {
                return 0;
            }
            return static_cast<int>(std::lround(fraction * 100.0f));
        }

        void Add(std::string& text, const std::string& line)
        {
            if (!text.empty()) {
                text += ' ';
            }
            text += line;
        }

        int Points(float points)
        {
            return std::isfinite(points) ? static_cast<int>(std::lround(points)) : 0;
        }

        // D256: the skill lines - a pair that loses the same says it once.
        void AddSkills(std::string& text, const SkillPenalty& k)
        {
            const int combat = Points(k.combat);
            const int magic = Points(k.magic);
            if (combat > 0 && combat == magic) {
                Add(text, std::format("你的战斗与魔法技能降低 {}。", combat));
            } else {
                if (combat > 0) {
                    Add(text, std::format("你的战斗技能降低 {}。", combat));
                }
                if (magic > 0) {
                    Add(text, std::format("你的魔法技能降低 {}。", magic));
                }
            }
            if (const int thievery = Points(k.thievery); thievery > 0) {
                Add(text, std::format("开锁与扒窃降低 {}。", thievery));
            }
            const int sneak = Points(k.sneak);
            const int speech = Points(k.speech);
            if (sneak > 0 && sneak == speech) {
                Add(text, std::format("潜行与口才降低 {}。", sneak));
            } else {
                if (sneak > 0) {
                    Add(text, std::format("潜行降低 {}。", sneak));
                }
                if (speech > 0) {
                    Add(text, std::format("口才降低 {}。", speech));
                }
            }
        }
    }

    std::string StageEffectText(Stage stage, const Consequences& c, const ConsequenceParams& params,
        Engine::Thermal::Difficulty difficulty)
    {
        std::string text;
        if (stage == Stage::Morno) {
            return text;
        }
        if (const int slow = Percent(c.thermal_slowness); slow > 0) {
            Add(text, std::format("移动速度降低 {}%。", slow));
        }
        const float per_second = ColdDamagePerSecond(stage, params, difficulty);
        if (c.health_regen_penalty >= 1.0f) {
            Add(text, "你的生命不再恢复。");
        } else if (per_second > 0.0f) {
            Add(text, std::format("你每秒失去约 {:.1f}% 的生命。", per_second * 100.0f));
        } else if (const int heal = Percent(c.health_regen_penalty); heal > 0) {
            Add(text, std::format("生命恢复速度降低 {}%。", heal)); // D256
        }
        // D263: the floor the cold damage stops at, said where it stops - a bar
        // that halts at it is the floor, not the cold letting go.
        if (per_second > 0.0f && stage != Stage::Morte) {
            const int floor = static_cast<int>(std::lround(std::clamp(params.dano_frio_piso_vida, 0.0f, 1.0f) * 100.0f));
            if (floor > 0) {
                Add(text, std::format("寒冷最多把你的生命压到 {}%，再冷就会将你击倒。", floor));
            }
        }
        if (const int magicka = Percent(c.magicka_regen_penalty); magicka > 0) {
            Add(text, std::format("法力恢复速度降低 {}%。", magicka));
        }
        if (const int stamina = Percent(c.stamina_regen_penalty); stamina > 0) {
            Add(text, std::format("耐力恢复速度降低 {}%。", stamina));
        }
        if (c.cast_time_offset >= 0.05f) {
            Add(text, std::format("法术施放延长 {:.1f} 秒。", c.cast_time_offset));
        }
        AddSkills(text, c.stage_skills);
        // The two stages that end in a fall say so - but only when they
        // already carry a line: the text tells what the stage does now.
        if (!text.empty() && stage == Stage::Morte) {
            Add(text, "立刻取暖，否则寒冷会将你击倒。");
        } else if (!text.empty() && stage == Stage::Desmaio) {
            Add(text, "立刻降温，否则高温会将你击倒。");
        }
        return text;
    }

    std::string FrostbiteEffectText(const Consequences& c)
    {
        std::string text;
        if (!(c.frostbite_health_penalty > 0.0f)) {
            return text;
        }
        const int frost = Percent(c.frostbite_health_penalty);
        Add(text, frost > 0 ? std::format("你的生命上限降低 {}%。", frost) : "你的生命上限略微降低。");
        Add(text, "在温和的地方保持舒适即可恢复。想立刻治愈，可在床上睡觉、在神龛祈祷，或喝下治病药水。");
        return text;
    }

    std::string HeatstrokeEffectText(const ThermalRecovery& recovery, const Consequences& c)
    {
        std::string text;
        if (!(recovery.heat_left > 0.0f) || c.heat_regime == Engine::Thermal::HeatRegime::Ignorado) {
            return text;
        }
        if (c.combat_suspended) {
            Add(text, "战斗中耐力惩罚暂停。");
        } else if (const int stamina = Percent(c.heatstroke_stamina_penalty); stamina > 0) {
            Add(text, std::format("耐力恢复速度降低 {}%。", stamina));
        } else {
            Add(text, "耐力恢复速度略微降低。");
        }
        Add(text, "在凉爽处休息并保持舒适即可恢复。");
        return text;
    }

    std::string FrostbitePartText(BodyPart part, int grade, const ConsequenceParams& params,
        Engine::Thermal::Difficulty difficulty)
    {
        std::string text;
        if (grade <= 0) {
            return text;
        }
        const float dano = std::max(0.0f, Engine::Thermal::GetDifficultyMultipliers(difficulty).dano);
        std::array<int, kBodyPartCount> grades{};
        grades[static_cast<std::size_t>(part)] = grade;
        const FrostbitePenalty p = FrostbitePenaltyOf(grades, params, dano);
        Add(text, std::format("第 {} 级，共 {} 级。", grade, FrostbiteCap(params)));
        switch (part) {
        case BodyPart::Corpo:
            if (const int regen = Percent(p.regen); regen > 0) {
                Add(text, std::format("生命、法力与耐力恢复速度降低 {}%。", regen));
            }
            break;
        case BodyPart::Cabeca:
            AddSkills(text, p.skills);
            break;
        case BodyPart::Maos:
            AddSkills(text, p.skills);
            if (const int bow = Percent(p.bow); bow > 0) {
                Add(text, std::format("拉弓速度降低 {}%。", bow));
            }
            if (p.cast_seconds >= 0.05f) {
                Add(text, std::format("法术施放延长 {:.1f} 秒。", p.cast_seconds));
            }
            break;
        case BodyPart::Pes:
            if (const int speed = Percent(p.speed); speed > 0) {
                Add(text, std::format("移动速度降低 {}%。", speed));
            }
            AddSkills(text, p.skills);
            break;
        }
        const float period = std::isfinite(params.ulceracao_cura_segundos) ? std::max(0.0f, params.ulceracao_cura_segundos) : 0.0f;
        if (period >= 60.0f) {
            Add(text, std::format("保暖每 {} 分钟治愈一级；", static_cast<int>(std::lround(period / 60.0f))));
        } else {
            Add(text, std::format("保暖每 {} 秒治愈一级；", static_cast<int>(std::lround(period))));
        }
        Add(text, "在床、神龛或治病药水可一次治愈全部。");
        return text;
    }

    std::string WetEffectText(WetLevel level, float wetness, float wet_weight,
        const Engine::Thermal::ThermalParams& thermal)
    {
        std::string text;
        switch (level) {
        case WetLevel::Seco: return text;
        case WetLevel::Umido: Add(text, "你的衣物微湿。"); break;
        case WetLevel::Molhado: Add(text, "你的衣物湿了。"); break;
        case WetLevel::Encharcado: Add(text, "你的衣物湿透了。"); break;
        }
        // The wetness the body feels (D166), as the core reads it.
        const float w = std::isfinite(wetness) ? std::clamp(wetness, 0.0f, 1.0f) : 0.0f;
        const float weight = std::isfinite(wet_weight) ? std::clamp(wet_weight, 0.0f, 1.0f) : 1.0f;
        const float body = w * weight;
        if (const int loss = Percent(Engine::Thermal::WetInsulationLoss(body, thermal)); loss > 0) {
            Add(text, std::format("它们少保留 {}% 的保暖。", loss));
        }
        if (const int worse = Percent(std::max(0.0f, body * thermal.agravo_molhado)); worse > 0) {
            Add(text, std::format("寒意的侵袭增强 {}%。", worse));
        }
        const float line = thermal.molhado_sem_recuperar;
        if (body > 0.0f && std::isfinite(line) && body >= line) {
            Add(text, "在零度以下且远离火堆时，若衣物不干就无法回暖。");
        }
        Add(text, "烘干会消耗体温。");
        return text;
    }

    std::string DebtEffectText(float debt, const ConsequenceParams& params)
    {
        std::string text;
        if (!std::isfinite(debt) || debt <= 0.0f) {
            return text;
        }
        const int slower = Percent(1.0f - RecoveryFactor(debt, params));
        if (slower > 0) {
            Add(text, std::format("你从寒冷与高温中恢复的速度降低 {}%。", slower));
        } else {
            Add(text, "你从寒冷与高温中恢复的速度略慢。");
        }
        Add(text, "保持舒适期间，受冻亏欠会逐渐偿还。");
        return text;
    }

    CarryAction PlanCarry(bool resolved, bool has, bool want)
    {
        if (!resolved) {
            return CarryAction::Skip;
        }
        if (want == has) {
            return CarryAction::Keep;
        }
        return want ? CarryAction::Add : CarryAction::Remove;
    }

    std::string ColdDamageEffectText(Stage stage, const ConsequenceParams& params, Engine::Thermal::Difficulty difficulty)
    {
        std::string text;
        const float per_second = ColdDamagePerSecond(stage, params, difficulty);
        if (!(per_second > 0.0f)) {
            return text;
        }
        Add(text, std::format("寒冷正在伤害你：每秒约 {:.1f}% 的生命。", per_second * 100.0f));
        if (stage != Stage::Morte) {
            const int floor = static_cast<int>(std::lround(std::clamp(params.dano_frio_piso_vida, 0.0f, 1.0f) * 100.0f));
            if (floor > 0) {
                Add(text, std::format("它会在生命降到 {}% 时停止；再冷就会将你击倒。", floor));
            }
        }
        Add(text, "火堆、屋檐或更暖的衣物都能止住它。");
        return text;
    }
}
