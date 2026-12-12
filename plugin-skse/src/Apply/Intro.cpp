// Intro.cpp
// Longwinter - Apply (pure, Fase 18, D317-D323). See Intro.h.

#include "Apply/Intro.h"
#include <cmath>
#include <algorithm>

namespace Longwinter::Apply
{
    namespace
    {
        constexpr std::size_t Index(IntroEvent event)
        {
            return static_cast<std::size_t>(event);
        }

        constexpr std::uint32_t Bit(IntroEvent event)
        {
            return 1u << static_cast<std::uint32_t>(event);
        }

        // The texts a player reads. Plain words, no number of the model, and
        // never ; or # (the .ini would cut them there).
        constexpr std::array<std::string_view, kIntroEventCount> kDefaultTexts = {
            // Book
            "《长冬手记》已加入你的背包。",
            // Welcome
            "长冬\n\n从此，寒冷、风与湿意都是旅途的一部分。分层穿衣、保持干燥，在夜色夺走你的体温之前找到屋檐或扎营。天气炎热时，过多的衣物同样会害了你。\n\n背包里的《长冬手记》讲清了整套机制。扎营能力在「能力」菜单中，「解读元素」会告诉你天气正对你做什么。",
            // Cold
            "你感到寒冷。保暖衣物、火堆或屋檐都能让你回暖。受寒越久，恢复越慢。「能力」菜单中的「解读元素」会显示是什么在让你变冷。",
            // Wet
            "你湿了。湿衣会失去大半保暖，在寒冷中还会结冰。到火边或屋檐下烘干。能挡风的外层同样能挡雨。",
            // Shelter
            "你已避开风雨。在屋檐下，风、雨、雪都够不到你，衣物也开始变干。自己的帐篷在任何扎营处都有同样效果。",
            // Campfire
            "你的篝火已点燃。靠近它取暖、烘干。它会燃烧数小时后熄灭。架上锅具可烹制热食热饮，暂时缓解寒冷。",
            // Tent
            "你的营地已搭好。在其中停留会获得「营地舒适」，持续期间你回暖更快。帐篷旁的火与工作台会增强它。使用「收起营地」或直接激活帐篷即可撤营。",
            // Faint
            "你昏迷了。当寒冷或高温超过极限，身体会垮掉，数小时后你会在倒地处或被人带走的地方虚弱醒来。在到那一步之前，请留意体温。",
            // SkillPoint
            "你可以选择一个长冬专长。施放「能力」菜单中的生存技能或露营技能即可打开其技能树。",
            // Heat
            "你过于暖和了。在雪地里救命的衣服，在火边或阳光下会闷热。脱掉一层、找阴凉处或下水。",
        };

        constexpr std::array<std::string_view, kIntroEventCount> kNames = {
            "book", "welcome", "cold", "湿", "shelter", "campfire", "tent", "faint", "skill_point", "heat",
        };

        constexpr std::array<std::string_view, kIntroEventCount> kSuffixes = {
            "Livro", "BoasVindas", "Frio", "Molhado", "Abrigo", "Fogueira", "Tenda", "Desmaio", "Pericia", "Calor",
        };
    }

    std::string_view ToString(IntroEvent event)
    {
        return Index(event) < kIntroEventCount ? kNames[Index(event)] : std::string_view{ "?" };
    }

    std::string_view IntroIniSuffix(IntroEvent event)
    {
        return Index(event) < kIntroEventCount ? kSuffixes[Index(event)] : std::string_view{};
    }

    bool IsIntroHint(IntroEvent event)
    {
        return event != IntroEvent::Book && event != IntroEvent::Welcome && Index(event) < kIntroEventCount;
    }

    std::string_view DefaultIntroText(IntroEvent event)
    {
        return Index(event) < kIntroEventCount ? kDefaultTexts[Index(event)] : std::string_view{};
    }

    IntroParams::IntroParams()
    {
        for (std::size_t i = 0; i < kIntroEventCount; ++i) {
            texto[i] = std::string(kDefaultTexts[i]);
        }
    }

    std::string_view ToString(IntroReason reason)
    {
        switch (reason) {
        case IntroReason::None:
            return "none";
        case IntroReason::AlreadyShown:
            return "already_shown";
        case IntroReason::ModOff:
            return "intro_off";
        case IntroReason::PartOff:
            return "part_off";
        case IntroReason::HintsOff:
            return "hints_off";
        case IntroReason::EventOff:
            return "event_off";
        case IntroReason::Loading:
            return "loading";
        case IntroReason::Combat:
            return "combat";
        case IntroReason::Menu:
            return "menu";
        case IntroReason::Refused:
            return "refused";
        case IntroReason::Controls:
            return "controls";
        case IntroReason::Busy:
            return "busy";
        case IntroReason::Spacing:
            return "spacing";
        }
        return "?";
    }

    std::string_view ToString(IntroVerdict verdict)
    {
        switch (verdict) {
        case IntroVerdict::Show:
            return "show";
        case IntroVerdict::Wait:
            return "wait";
        case IntroVerdict::Skip:
            return "skip";
        }
        return "?";
    }

    bool IntroEnabled(IntroEvent event, const IntroParams& params)
    {
        if (!params.ligado || Index(event) >= kIntroEventCount) {
            return false;
        }
        if (event == IntroEvent::Book) {
            return params.livro;
        }
        if (event == IntroEvent::Welcome) {
            return params.boas_vindas;
        }
        return params.avisos && params.aviso[Index(event)];
    }

    IntroDecision DecideIntro(IntroEvent event, bool shown, const IntroParams& params, const IntroMoment& moment)
    {
        if (shown) {
            return { IntroVerdict::Skip, IntroReason::AlreadyShown };
        }
        if (params.recusado) {
            return { IntroVerdict::Skip, IntroReason::Refused }; // D343
        }
        if (!params.ligado) {
            return { IntroVerdict::Skip, IntroReason::ModOff };
        }
        if (!IntroEnabled(event, params)) {
            if (event == IntroEvent::Book || event == IntroEvent::Welcome) {
                return { IntroVerdict::Skip, IntroReason::PartOff };
            }
            return { IntroVerdict::Skip, params.avisos ? IntroReason::EventOff : IntroReason::HintsOff };
        }
        if (moment.seconds_since_load < params.espera_apos_carga_segundos) {
            return { IntroVerdict::Wait, IntroReason::Loading };
        }
        if (moment.in_combat) {
            return { IntroVerdict::Wait, IntroReason::Combat };
        }
        if (moment.menu_open) {
            return { IntroVerdict::Wait, IntroReason::Menu };
        }
        if (moment.controls_locked) {
            return { IntroVerdict::Wait, IntroReason::Controls };
        }
        if (moment.busy) {
            return { IntroVerdict::Wait, IntroReason::Busy };
        }
        if (event != IntroEvent::Book && moment.seconds_since_last < params.intervalo_segundos) {
            return { IntroVerdict::Wait, IntroReason::Spacing };
        }
        return { IntroVerdict::Show, IntroReason::None };
    }

    void IntroQueue::Note(IntroEvent event)
    {
        if (Index(event) < kIntroEventCount) {
            pending |= Bit(event);
        }
    }

    bool IntroQueue::Has(IntroEvent event) const
    {
        return Index(event) < kIntroEventCount && (pending & Bit(event)) != 0;
    }

    void IntroQueue::Drop(IntroEvent event)
    {
        if (Index(event) < kIntroEventCount) {
            pending &= ~Bit(event);
        }
    }

    IntroStep StepIntro(IntroQueue& queue, const std::array<bool, kIntroEventCount>& shown, const IntroParams& params,
        const IntroMoment& moment)
    {
        IntroStep step;
        for (std::size_t i = 0; i < kIntroEventCount; ++i) {
            const auto event = static_cast<IntroEvent>(i);
            if (!queue.Has(event)) {
                continue;
            }
            const IntroDecision d = DecideIntro(event, shown[i], params, moment);
            if (d.verdict == IntroVerdict::Skip) {
                if (step.dropped) {
                    continue; // one drop per step; this one goes on the next
                }
                queue.Drop(event);
                step.dropped = event;
                step.dropped_reason = d.reason;
                continue;
            }
            if (d.verdict == IntroVerdict::Wait) {
                if (!step.waiting) {
                    step.waiting = event;
                    step.waiting_reason = d.reason;
                }
                // The spacing holds the hints but not the book; every other
                // wait is the moment's, and holds them all.
                if (d.reason != IntroReason::Spacing) {
                    break;
                }
                continue;
            }
            queue.Drop(event);
            step.show = event;
            break;
        }
        return step;
    }

    std::optional<IntroEvent> IntroStageEvent(int stage_index)
    {
        if (stage_index >= 0 && stage_index <= 3) {
            return IntroEvent::Cold;
        }
        if (stage_index == 7 || stage_index == 8) {
            return IntroEvent::Heat;
        }
        return std::nullopt;
    }

    bool StepDamageWarning(DamageWarningState& state, bool damaging, float delta_seconds, const IntroParams& params)
    {
        const float dt = (std::isfinite(delta_seconds) && delta_seconds > 0.0f) ? delta_seconds : 0.0f;
        state.since_shown = std::min(state.since_shown + dt, 1.0e9f);
        const bool starts = damaging && !state.damaging;
        state.damaging = damaging;
        if (!starts || !params.aviso_dano || params.texto_dano.empty()) {
            return false;
        }
        const float gap = std::isfinite(params.aviso_dano_intervalo_segundos) ? std::max(0.0f, params.aviso_dano_intervalo_segundos) : 0.0f;
        if (state.since_shown < gap) {
            return false;
        }
        state.since_shown = 0.0f;
        return true;
    }
}
