#include "Mapper/SettingsCatalog.h"
#include "Apply/Visual.h"
#include "Mapper/KeyNames.h"

#include <array>
#include <cctype>

namespace Longwinter::Mapper
{
    namespace
    {
        using K = SettingKind;

        constexpr SettingEntry B(std::string_view page, std::string_view section, std::string_view key,
            std::string_view label, std::string_view def)
        {
            return { page, section, key, label, K::Bool, def, 0.0f, 1.0f, 1.0f, 0 };
        }

        constexpr SettingEntry I(std::string_view page, std::string_view section, std::string_view key,
            std::string_view label, std::string_view def, float min, float max)
        {
            return { page, section, key, label, K::Int, def, min, max, 1.0f, 0 };
        }

        constexpr SettingEntry F(std::string_view page, std::string_view section, std::string_view key,
            std::string_view label, std::string_view def, float min, float max, float step, int decimals)
        {
            return { page, section, key, label, K::Float, def, min, max, step, decimals };
        }

        constexpr SettingEntry T(std::string_view page, std::string_view section, std::string_view key,
            std::string_view label, std::string_view def)
        {
            return { page, section, key, label, K::Text, def, 0.0f, 0.0f, 0.0f, 0 };
        }

        // D171: a Choice holds 0..N-1, N = the names split at '|'.
        constexpr float ChoiceMax(std::string_view choices)
        {
            float bars = 0.0f;
            for (const char c : choices) {
                if (c == '|') {
                    bars += 1.0f;
                }
            }
            return bars;
        }

        constexpr SettingEntry C(std::string_view page, std::string_view section, std::string_view key,
            std::string_view label, std::string_view def, std::string_view choices)
        {
            SettingEntry e{ page, section, key, label, K::Choice, def, 0.0f, ChoiceMax(choices), 1.0f, 0 };
            e.choices = choices;
            return e;
        }

        constexpr SettingEntry Key(std::string_view page, std::string_view section, std::string_view key,
            std::string_view label, std::string_view def)
        {
            return { page, section, key, label, K::Key, def, 0.0f, static_cast<float>(kShortcutMax), 1.0f, 0 };
        }

        // D171: an entry for the player pages, with its help line.
        constexpr SettingEntry P(SettingEntry e, std::string_view help)
        {
            e.tier = SettingTier::Player;
            e.help = help;
            return e;
        }

        // D171: page names are never one bare word. A word the VM's string
        // cache already holds in another case comes back in that case
        // (D168), and a whole phrase is not a word anything else interns.
        // Player pages first, then the model's numbers under "Advanced:".
        constexpr std::string_view kGeneral = "常规选项";
        constexpr std::string_view kInterface = "界面选项";
        constexpr std::string_view kCampPlayer = "营地选项";
        constexpr std::string_view kGuide = "引导选项"; // Fase 18
        constexpr std::string_view kModel = "进阶：体温模型";
        constexpr std::string_view kWeather = "进阶：天气与水";
        constexpr std::string_view kActivity = "进阶：活动与火";
        constexpr std::string_view kShelter = "进阶：遮蔽";
        constexpr std::string_view kCamp = "进阶：营地";
        constexpr std::string_view kMagic = "进阶：魔法";
        constexpr std::string_view kConsequences = "进阶：后果";
        constexpr std::string_view kNpcs = "进阶：NPC";
        constexpr std::string_view kVisual = "进阶：视觉";
        constexpr std::string_view kMessages = "进阶：提示文本";
        constexpr std::string_view kThermometer = "进阶：温度计";
        constexpr std::string_view kPerks = "进阶：专长（CSF）";

        constexpr std::array kPages = { kGeneral, kInterface, kCampPlayer, kGuide, kModel, kWeather, kActivity, kShelter,
            kCamp, kMagic, kConsequences, kNpcs, kVisual, kMessages, kThermometer, kPerks };

        // D181: the sentence at the top of each page, its own per page. The
        // advanced pages said the same line on every page, Messages and
        // Visual included, where nothing is a number of the model.
        struct PageIntroEntry
        {
            std::string_view page;
            std::string_view intro;
        };
        constexpr std::array kPageIntros = {
            PageIntroEntry{ kGeneral, "气候对你有多严酷，以及它最坏能做到什么地步。" },
            PageIntroEntry{ kInterface, "长冬在屏幕上显示什么：温度条、消息、温度计。" },
            PageIntroEntry{ kCampPlayer, "扎营：蓝图以及放置营地用的按键。" },
            PageIntroEntry{ kGuide, "欢迎消息、指南书和首次提示。每个存档各只出现一次。" },
            PageIntroEntry{ kModel, "进阶：身体变冷和回暖的速度，以及衣物、湿度与亏欠对其的影响。" },
            PageIntroEntry{ kWeather, "进阶：地点、天气与时辰如何决定气温、水温与淋湿程度。" },
            PageIntroEntry{ kActivity, "进阶：移动与战斗产生的暖意，以及各类火焰的 warmth 值。" },
            PageIntroEntry{ kShelter, "进阶：每种帐篷能挡住什么——地面温度、遮蔽范围、雨水与阳光。" },
            PageIntroEntry{ kCamp, "进阶：营地在地面上的布置，以及它提供的舒适与休息。" },
            PageIntroEntry{ kMagic, "进阶：各取暖与降温法术、以及「冰镇药剂」对温度的影响幅度。" },
            PageIntroEntry{ kConsequences, "进阶：各阶段损失的伤害、减速与恢复，以及昏迷如何收场。" },
            PageIntroEntry{ kNpcs, "进阶：身边有多少人会感到寒冷，以及它对随从的影响。" },
            PageIntroEntry{ kVisual, "进阶：屏幕色调、镜头震动及其使用的特效。" },
            PageIntroEntry{ kMessages, "进阶：各阶段与成因提示的文本，以及成因何时播报。要翻译就直接改文本；文本中不能含 ; 或 #。" },
            PageIntroEntry{ kThermometer, "进阶：温度计行的更新频率，以及读数所在的分档。" },
            PageIntroEntry{ kPerks, "进阶：每个生存与露营专长增加什么，以及这两项技能如何成长。需 Custom Skills Framework。" },
        };
        static_assert(kPageIntros.size() == kPages.size(), "every page has its sentence");

        // Ranges: wide enough to reach every sensible value, with the
        // default inside; the reader still validates what is written.
        // Defaults are the shipped Longwinter.ini text (banco D149).
        constexpr std::array kEntries = {
            // --- Player pages (D171): what a player changes by taste or
            // difficulty without knowing the model. Every one has a help line.

            // General Options: difficulty, outcomes, modules.
            P(C(kGeneral, "Geral", "iDificuldade", "难度", "1",
                  "基础 - 宽容|中级 - 默认|写实 - 严酷"),
                "气候对你有多严酷。基础：天气更温和，伤害减半，高温不起作用。中级：最后几个阶段会让你昏迷。写实：天气更恶劣，伤害更重，寒冷可以致命。"),
            P(C(kGeneral, "Consequencias", "iDesfechoFrio", "寒冷最坏的结果", "2",
                  "仅造成伤害|最多昏迷|死亡（致命档）"),
                "为最冷的那个阶段设一个上限。死亡沿用难度设定（只有写实档会致死）。昏迷则把死亡改成昏迷。「无」连昏迷也不发生。"),
            P(B(kGeneral, "Consequencias", "bCalorLetal", "高温可致死（写实档）", "0"),
                "在写实难度下，最热的那一阶段可以致死。关闭时只会让你昏迷，与中级相同。"),
            P(B(kGeneral, "Consequencias", "bLigado", "寒冷与高温惩罚", "1"),
                "寒冷与高温的全部惩罚：伤害、减速、恢复与施法。关闭后体温仍会被计算并显示。"),
            P(B(kGeneral, "Desmaio", "bResgate", "昏迷后获救", "1"),
                "昏迷后画面变黑，数小时过去，你会在附近获救或在倒地处醒来。关闭后，昏迷只是倒地加一段短暂淡出。"),
            P(B(kGeneral, "Desmaio", "bAntesDaMorte", "致命档：先昏迷再死亡", "1"),
                "在寒冷或高温可以致死的情况下，你先昏迷，只有救援失败才会死亡。关闭时，最后一个阶段会当场致死。"),
            P(B(kGeneral, "Desmaio", "bCaixaAoAcordar", "醒来时：消息框（关：角落提示）", "1"),
                "昏迷醒来时弹出消息框，说明发生了什么、过去了几个小时、被拿走了多少金币。关闭则只在角落提示。"),
            P(B(kGeneral, "NPCs", "bLigado", "NPC 也会感到寒冷", "0"),
                "身边的人和你的随从也会感到寒冷。但他们不会因此死亡。"),
            P(B(kGeneral, "CSF", "bLigado", "生存与露营技能", "1"),
                "两项随你忍受寒冷与扎营而成长的技能，可购买专长。需要 Custom Skills Framework 与 Longwinter_CSF.esp；缺少它们时，长冬的其他功能照常运行。"),

            // Interface Options: what shows on screen.
            P(B(kInterface, "Visual", "bBarra", "温度条", "1"),
                "屏幕顶部的温度条。当您舒适且干燥时它会自动隐藏。若与 ENB、ReShade 或社区着色器冲突，请关闭它。"),
            P(B(kInterface, "Visual", "bEfeitoEstagio", "当前效果中的阶段说明", "1"),
                "当前所处的阶段会显示在「当前效果」中，并说明它对你的影响；冻伤、湿衣与受冻亏欠在持续期间也会显示。这些只是显示。"),
            P(B(kInterface, "Visual", "bMensagem", "阶段消息", "1"),
                "阶段变差或好转时在角落显示一条消息。"),
            P(B(kInterface, "Visual", "bMensagemCor", "彩色消息", "0"),
                "阶段消息：寒冷为蓝色，高温为橙色。若看到未解析的字体标签，请关闭此项。"),
            P(F(kInterface, "Visual", "fMensagemIntervaloSeg", "消息间隔（秒）", "30", 0.0f, 300.0f, 5.0f, 0),
                "同一阶段在此秒数内不会重复播报。"),
            P(B(kInterface, "Visual", "bTela", "屏幕色调", "1"),
                "在冷热两侧各自最深的三个阶段给屏幕加一层淡蓝或淡橙色。"),
            P(B(kInterface, "Visual", "bTremor", "镜头震动", "1"),
                "在冷热两侧各自最深的两个阶段轻微震动镜头。"),
            P(B(kInterface, "Visual", "bSomGelo", "冰霜音效", "1"),
                "在最深的阶段，每当寒冷色调加深或缓解并伴随震动时，播放一次冰霜音效。"),
            P(B(kInterface, "Visual", "bSinalFrio", "角色受寒动作", "1"),
                "处于「寒冷」或更冷，或在零度以下的地方湿身时，角色会不时搓臂御寒——只在空手站立不动时发生，战斗中、刚结束战斗或有敌人在附近时绝不会播放。"),
            P(B(kInterface, "Marcadores", "bMarcadores", "供其他模组读取的标记", "1"),
                "加在你身上的隐藏效果，供其他模组读取：感到寒冷、感到炎热、浸透。动画包通过可选补丁使用它们。它们自身不显示也不产生任何效果。"),
            P(B(kInterface, "Visual", "bDesmaioFade", "昏迷时画面变黑", "1"),
                "被高温击倒时画面淡出至黑。"),
            P(B(kInterface, "Visual", "bBeber", "饮用动画", "1"),
                "「冰镇药剂」生效时，你会举起一只幻术杯饮用。"),
            P(B(kInterface, "Visual", "bBeberCaneca", "饮具显示为幻术杯", "1"),
                "饮用时显示召唤出的杯子，而不是药水瓶。"),
            P(B(kInterface, "Thermometer", "bThermometerWidget", "温度计组件", "1"),
                "在温度条旁边显示你所在之地的温度、身体的感受值，以及对应的一个词。它和温度条一样，在菜单和读档画面中隐藏。"),
            P(B(kInterface, "Thermometer", "bBodyWidget", "体温组件", "1"),
                "你的体温和当前阶段名称，以与温度计相同的样式显示在一个框里。它随温度条一起隐藏。"),
            P(F(kInterface, "Thermometer", "fThermometerWidgetX", "温度计组件：左边缘（屏幕比例）", "0.60",
                  0.0f, 1.0f, 0.01f, 2),
                "温度计组件在屏幕上的横向位置：0 为最左，1 为最右。"),
            P(F(kInterface, "Thermometer", "fThermometerWidgetY", "温度计组件：上边缘（像素）", "38", 0.0f, 2000.0f,
                  1.0f, 0),
                "温度计组件距屏幕顶部的像素距离。"),
            P(C(kInterface, "Thermometer", "iBodyWidgetPlace", "体温组件位置", "0",
                  "温度计下方|温度计旁边|独立位置"),
                "体温组件放哪里。放在温度计下方或旁边时，它会跟随温度计；关闭温度计组件时，它取而代之。「独立位置」使用下面两项设置。"),
            P(F(kInterface, "Thermometer", "fBodyWidgetX", "体温组件：左边缘（屏幕比例）", "0.60", 0.0f, 1.0f, 0.01f, 2),
                "体温组件使用独立位置时：它在屏幕上的横向位置，0 为最左，1 为最右。"),
            P(F(kInterface, "Thermometer", "fBodyWidgetY", "体温组件：上边缘（像素）", "72", 0.0f, 2000.0f, 1.0f, 0),
                "体温组件使用独立位置时：它距屏幕顶部的像素距离。"),
            P(F(kInterface, "Thermometer", "fHudScale", "界面缩放（条与组件大小）", "1.00", 0.5f, 3.0f, 0.25f, 2),
                "同时放大温度条、湿度条和两个文字组件的字号。1.00 是 1080p 下的原设计大小，4K 推荐 2.00（视觉上等大）。只改大小，不改位置。"),
            // Conserto rodada 10 C (D344): the cold and heat bar and the wetness bar.
            P(F(kInterface, "Thermometer", "fBarX", "温度条：水平位置（屏幕比例）", "0.50", 0.0f, 1.0f, 0.01f, 2),
                "顶部温度条在屏幕上的横向位置（按其中心计）：0 为最左，1 为最右。"),
            P(F(kInterface, "Thermometer", "fBarY", "温度条：上边缘（像素）", "40", 0.0f, 2000.0f, 1.0f, 0),
                "顶部温度条距屏幕顶部的像素距离。"),
            P(B(kInterface, "Thermometer", "bWetBarOwnPlace", "湿度条使用独立位置", "0"),
                "关闭时，湿度条紧贴温度条下方并随它移动。开启时使用下面两项设置。"),
            P(F(kInterface, "Thermometer", "fWetBarX", "湿度条：居中位置（屏幕比例）", "0.50", 0.0f, 1.0f, 0.01f, 2),
                "湿度条使用独立位置时：它在屏幕上的横向位置（按其中心计），0 为最左，1 为最右。"),
            P(F(kInterface, "Thermometer", "fWetBarY", "湿度条：上边缘（像素）", "58", 0.0f, 2000.0f, 1.0f, 0),
                "湿度条使用独立位置时：它距屏幕顶部的像素距离。"),
            P(B(kInterface, "Thermometer", "bThermometerEnabled", "读数能力", "1"),
                "授予你次级能力「解读元素」：所在之地的温度及其走向、你的体温、衣物对寒冷与风的抵御、衣物含的水分、你的遮蔽以及附近的火。"),
            P(Key(kInterface, "Leitura", "iTecla", "读数快捷键", "0"),
                "一个与能力效果相同的读数快捷键。默认不绑定按键。"),
            P(C(kInterface, "Leitura", "iForma", "读数显示形式", "0", "一个消息框|每行一条提示"),
                "读数显示为一个需要你关闭的消息框（游戏会暂停等待），或每行一条短提示。"),
            P(B(kInterface, "Causas", "bVento", "消息：寒风刺骨", "1"),
                "当强风穿透挡不住风的衣物时，显示一条短消息。"),
            P(B(kInterface, "Causas", "bSuor", "消息：出汗", "1"),
                "在温暖的地方因衣物层数太多而闷热时，显示一条短消息。"),
            P(B(kInterface, "Causas", "bMolhado", "消息：湿衣结冰", "1"),
                "在寒冷处、远离火堆时，湿衣在你身上结冰则显示一条短消息。"),
            P(C(kInterface, "Thermometer", "iThermometerMode", "温度计显示", "2",
                  "仅温度条|仅数字|温度条与数字"),
                "温度计行显示什么：从冷到热的条、数字，或两者兼有。"),
            P(B(kInterface, "Thermometer", "bThermometerAlways", "温度计行动态弹出", "0"),
                "体温发生变化时，温度计行也会自行弹出。"),
            P(B(kInterface, "Thermometer", "bThermometerShowSheltered", "处于遮蔽时显示温度计", "1"),
                "处于遮蔽时温度计也会显示。"),

            // Camp Options: the blueprint and its keys.
            P(B(kCampPlayer, "Acampamento", "bBlueprint", "扎营前显示蓝图", "1"),
                "扎营能力会先在你前方以轮廓预览营地，确认后才建造。关闭则立即建成。"),
            P(Key(kCampPlayer, "Acampamento", "iTeclaConfirmar", "确认键", "18"),
                "在蓝图所在处建造营地。"),
            P(Key(kCampPlayer, "Acampamento", "iTeclaGirarEsquerda", "左转键", "47"),
                "向左旋转蓝图。"),
            P(Key(kCampPlayer, "Acampamento", "iTeclaGirarDireita", "右转键", "48"),
                "向右旋转蓝图。"),
            P(Key(kCampPlayer, "Acampamento", "iTeclaCancelar", "取消键", "14"),
                "收起蓝图。拔出武器、打开菜单或进入战斗同样会取消。"),
            P(B(kCampPlayer, "Acampamento", "bRoda", "营地轮盘", "1"),
                "按键打开轮盘，列出你和附近随从携带的营具。用鼠标选中并点击；Esc 或再按一次关闭。需要 SKSE 菜单框架。"),
            P(Key(kCampPlayer, "Acampamento", "iTeclaRoda", "营地轮盘键", "37"),
                "打开与关闭营地轮盘。"),

            // Guide Options (Fase 18, D317-D323): the first run.
            P(B(kGuide, "Inicio", "bLigado", "首次运行消息", "1"),
                "欢迎消息、指南书与首次提示，每个存档各出现一次。关闭后都不出现；之后再开启，仍未看过的内容仍会显示。"),
            P(B(kGuide, "Inicio", "bBoasVindas", "欢迎消息", "1"),
                "在装有长冬的存档首次读档时，用一个短消息框说明模组做什么、到哪里了解更多。"),
            P(B(kGuide, "Inicio", "bLivro", "首次读档时给予指南书", "1"),
                "在存档首次读档时把《长冬手记》放进你的背包。状态页可再取一份。"),
            P(B(kGuide, "Inicio", "bAvisos", "首次提示", "1"),
                "某件事第一次发生时的短提示：受寒、淋湿、生火、搭帐、昏迷。关闭则所有提示都关闭。"),
            P(C(kGuide, "Inicio", "iForma", "提示显示形式", "0", "消息框|角落提示"),
                "消息框会等你阅读。角落提示一闪即过。"),
            P(B(kGuide, "Inicio", "bAvisoDano", "寒冷开始致伤时警告", "1"),
                "当寒冷开始扣减你的生命时，以与提示相同的形式给出警告。它不是一次性提示：它会反复出现。"),
            P(F(kGuide, "Inicio", "fAvisoDanoIntervaloSeg", "寒冷致伤警告间隔（秒）", "120", 0.0f, 3600.0f, 10.0f, 0),
                "两次寒冷致伤警告之间的最短间隔。"),
            P(B(kGuide, "Inicio", "bAvisoFrio", "提示：初次真正受寒", "1"),
                "第一次受寒时，提示如何回暖。"),
            P(B(kGuide, "Inicio", "bAvisoMolhado", "提示：初次淋湿", "1"),
                "第一次衣物湿透时，提示如何烘干。"),
            P(B(kGuide, "Inicio", "bAvisoAbrigo", "提示：初次进入遮蔽", "1"),
                "第一次处在屋檐下或帐篷中时，提示关于遮蔽。"),
            P(B(kGuide, "Inicio", "bAvisoFogueira", "提示：初次生篝火", "1"),
                "你第一次点燃篝火时，提示关于火与锅具。"),
            P(B(kGuide, "Inicio", "bAvisoTenda", "提示：初次扎营", "1"),
                "你第一次用帐篷扎营时，提示关于舒适与收起。"),
            P(B(kGuide, "Inicio", "bAvisoDesmaio", "提示：初次昏迷", "1"),
                "你第一次昏迷后，提示说明发生了什么。"),
            P(B(kGuide, "Inicio", "bAvisoPericia", "提示：首个技能专长", "1"),
                "长冬技能获得第一个专长点时，提示如何打开其技能树。"),
            P(B(kGuide, "Inicio", "bAvisoCalor", "提示：初次过热", "1"),
                "第一次过于暖和时，提示脱掉一层衣物。"),
            P(B(kGuide, "Inicio", "bAvisoKit", "提示：首次获得营具", "1"),
                "背包里第一次出现营具时，用消息框说明如何扎营。"),
            P(F(kGuide, "Inicio", "fEsperaAposCargaSeg", "读档后到提示出现的秒数", "8", 0.0f, 120.0f, 1.0f, 0),
                "读档后，首次运行消息会等待这么多秒的实际游玩时间。"),
            P(F(kGuide, "Inicio", "fIntervaloSeg", "两条提示之间的间隔（秒）", "45", 0.0f, 600.0f, 5.0f, 0),
                "两条提示的间隔不会短于此值，以免堆积。"),

            // --- Advanced pages: the model's numbers.

            // Advanced: Model (clothing weights, model rates, the tick).
            F(kModel, "Tique", "fSegundos", "更新间隔（秒）", "3", 0.5f, 10.0f, 0.5f, 1),
            F(kModel, "Roupa", "fPesoCorpo", "躯干区权重", "0.50", 0.0f, 1.0f, 0.05f, 2),
            F(kModel, "Roupa", "fPesoCabeca", "头部区权重", "0.15", 0.0f, 1.0f, 0.05f, 2),
            F(kModel, "Roupa", "fPesoMaos", "手部区权重", "0.15", 0.0f, 1.0f, 0.05f, 2),
            F(kModel, "Roupa", "fPesoPes", "足部区权重", "0.20", 0.0f, 1.0f, 0.05f, 2),
            F(kModel, "Modelo", "fTaxaEsfriar", "降温速率", "0.022", 0.0f, 0.2f, 0.001f, 3),
            F(kModel, "Modelo", "fTaxaAquecer", "回暖速率（回到舒适）", "0.035", 0.0f, 0.2f, 0.001f, 3),
            F(kModel, "Modelo", "fTaxaCalor", "升温速率（走向高温）", "0.019", 0.0f, 0.2f, 0.001f, 3),
            F(kModel, "Modelo", "fAgravoMolhado", "湿：额外寒冷", "0.55", 0.0f, 2.0f, 0.05f, 2),
            F(kModel, "Modelo", "fPerdaPorMolhado", "湿：失去的保暖", "1.0", 0.0f, 1.0f, 0.05f, 2),
            F(kModel, "Modelo", "fPerdaMolhadoCurva", "湿：损失曲线指数", "1.5", 0.5f, 4.0f, 0.1f, 1),
            F(kModel, "Modelo", "fMolhadoResfriaCalor", "湿：温暖环境中的降温", "0.30", 0.0f, 1.0f, 0.05f, 2),
            F(kModel, "Modelo", "fRoupaNaAgua", "入水时保留的保暖", "0.00", 0.0f, 1.0f, 0.05f, 2),
            F(kModel, "Modelo", "fVolumeLimiar", "蓬松阈值", "60", 0.0f, 200.0f, 5.0f, 0),
            F(kModel, "Modelo", "fVolumeFator", "每点蓬松惩罚", "0.004", 0.0f, 0.05f, 0.001f, 3),
            F(kModel, "Modelo", "fDividaAcumulo", "受冻亏欠累积", "0.02", 0.0f, 0.5f, 0.01f, 2),
            F(kModel, "Modelo", "fDividaDecaimento", "受冻亏欠消退", "0.08", 0.0f, 1.0f, 0.01f, 2),
            F(kModel, "Modelo", "fCalorQuedaPorDistancia", "火焰热度衰减", "0.125", 0.0f, 1.0f, 0.005f, 3),
            F(kModel, "Modelo", "fTetoFogo", "火焰暖意上限", "36", 0.0f, 90.0f, 1.0f, 1),
            F(kModel, "Modelo", "fCalorRetidoMaximo", "衣物闷住的热量上限", "0.75", 0.0f, 2.0f, 0.05f, 2),
            F(kModel, "Modelo", "fCalorRetidoMeia", "热量闷住达半的点", "128", 1.0f, 200.0f, 1.0f, 0),
            F(kModel, "Modelo", "fDescansoBonusAquecer", "休息后：回暖更快", "0.5", 0.0f, 2.0f, 0.05f, 2),
            F(kModel, "Modelo", "fDescansoReducaoDivida", "休息后：亏欠更慢", "0.5", 0.0f, 1.0f, 0.05f, 2),
            F(kModel, "Modelo", "fIsolamentoTeto", "衣物可挡住的最高寒冷", "0.88", 0.0f, 1.0f, 0.01f, 2),
            F(kModel, "Modelo", "fExtremoInicio", "露天极寒起始于", "-58", -200.0f, 0.0f, 1.0f, 0),
            F(kModel, "Modelo", "fExtremoPleno", "极寒完全生效于", "-68", -200.0f, 0.0f, 1.0f, 0),
            F(kModel, "Modelo", "fExtremoAlvo", "极寒把体温拉向", "-100", -100.0f, 0.0f, 1.0f, 0),
            F(kModel, "Modelo", "fExtremoFreio", "极寒：衣物能减缓多少", "6", 0.0f, 30.0f, 0.5f, 1),
            F(kModel, "Modelo", "fMolhadoSemRecuperar", "湿：无法回暖的阈值", "0.30", 0.0f, 2.0f, 0.05f, 2),
            F(kModel, "Modelo", "fMolhadoFrioLimiar", "湿：低温判定低于", "0", -50.0f, 30.0f, 1.0f, 0),
            F(kModel, "Modelo", "fMolhadoCalorLimiar", "湿：可回暖所需热量", "5", 0.0f, 50.0f, 1.0f, 0),
            F(kModel, "Modelo", "fCustoSecarMaximo", "干燥：最多消耗的体温", "30", 0.0f, 100.0f, 1.0f, 0),
            F(kModel, "Modelo", "fCustoSecarMeia", "干燥：付出半数代价的每分钟速率", "0.048", 0.0f, 0.6f, 0.002f, 3),
            F(kModel, "Modelo", "fChoqueNado", "冷水：冲击目标值", "22", 0.0f, 60.0f, 1.0f, 0),
            F(kModel, "Modelo", "fEsfriarAguaGelida", "冷水：降温（浸透）", "3", 1.0f, 10.0f, 0.5f, 1),
            F(kModel, "Modelo", "fEsfriarAguaGelidaPlena", "冷水：降温（严寒）", "6", 1.0f, 15.0f, 0.5f, 1),

            // Weather & Water.
            F(kWeather, "Celula", "fInteriorHabitado", "有人居住的室内", "0", -50.0f, 50.0f, 1.0f, 0),
            F(kWeather, "Celula", "fInteriorBrando", "温和室内", "-5", -50.0f, 50.0f, 1.0f, 0),
            F(kWeather, "Celula", "fInteriorFrio", "寒冷室内", "-15", -50.0f, 50.0f, 1.0f, 0),
            F(kWeather, "Celula", "fInteriorMinaQuente", "炎热矿洞室内", "76", 0.0f, 120.0f, 1.0f, 0),
            F(kWeather, "Celula", "fInteriorPadrao", "其他室内", "-5", -50.0f, 50.0f, 1.0f, 0),
            F(kWeather, "Celula", "fLuzAmplitude", "室内光照影响幅度", "20", 0.0f, 60.0f, 1.0f, 0),
            F(kWeather, "Celula", "fExteriorAmeno", "温和室外", "10", -50.0f, 50.0f, 1.0f, 0),
            F(kWeather, "Celula", "fCalorRegiaoVulcanica", "火山区域暖意", "34", 0.0f, 100.0f, 1.0f, 0),
            F(kWeather, "Celula", "fCalorTermas", "温泉空气暖意", "30", 0.0f, 100.0f, 1.0f, 0),
            F(kWeather, "Celula", "fEscalaCalorRegional", "区域热量倍率", "1", 0.0f, 2.0f, 0.05f, 0),
            F(kWeather, "Celula", "fAguaVulcanica", "火山水温", "35", 0.0f, 80.0f, 1.0f, 0),
            F(kWeather, "Celula", "fExteriorAmplitudeNeve", "每份积雪占比带来的低温", "59.74", 0.0f, 120.0f, 0.5f, 2),
            F(kWeather, "Celula", "fTempoNeve", "降雪天气", "-43", -100.0f, 20.0f, 1.0f, 0),
            F(kWeather, "Celula", "fTempoChuva", "降雨天气", "-8", -50.0f, 20.0f, 1.0f, 0),
            F(kWeather, "Celula", "fTempoAgradavel", "宜人天气", "3", -20.0f, 30.0f, 1.0f, 0),
            F(kWeather, "Celula", "fNoite", "夜间多云", "-20", -60.0f, 0.0f, 1.0f, 0),
            F(kWeather, "Celula", "fNoiteLimpa", "夜间晴空", "-28", -60.0f, 0.0f, 1.0f, 0),
            F(kWeather, "Celula", "fHoraNoiteInicio", "入夜时刻（小时）", "20", 0.0f, 24.0f, 0.5f, 1),
            F(kWeather, "Celula", "fHoraNoiteFim", "天亮时刻（小时）", "6", 0.0f, 24.0f, 0.5f, 1),
            F(kWeather, "Celula", "fVentoMax", "最强风力", "75", 0.0f, 150.0f, 1.0f, 0),
            F(kWeather, "Celula", "fSolDia", "晴天日照", "8", 0.0f, 30.0f, 1.0f, 0),
            F(kWeather, "Celula", "fSolVentoAnula", "抵消日照的风力", "0.6", 0.0f, 1.0f, 0.05f, 2),
            F(kWeather, "Celula", "fTetoNeve", "降雪把气温压在", "-55", -150.0f, 100.0f, 1.0f, 0),
            F(kWeather, "Celula", "fTetoNeveRegiao", "积雪区域：降雪把气温压在", "-75", -150.0f, 100.0f, 1.0f, 0),
            F(kWeather, "Celula", "fTetoNeveRegiaoFracao", "积雪区域判定占比", "0.45", 0.0f, 1.0f, 0.05f, 2),
            F(kWeather, "Celula", "fTetoChuva", "降雨把气温压在", "-28", -150.0f, 100.0f, 1.0f, 0),
            F(kWeather, "Celula", "fChuvaAmenaFracao", "温和区域：积雪占比低于", "0.30", 0.0f, 1.0f, 0.05f, 2),
            F(kWeather, "Celula", "fChuvaAmenaMinutos", "温和区域：降雨达全冷的分钟数", "15", 0.0f, 120.0f, 1.0f, 0),
            F(kWeather, "Celula", "fTetoChuvaAmeno", "温和区域：降雨初始把气温压在", "0", -150.0f, 100.0f, 1.0f, 0),
            F(kWeather, "Celula", "fUmidadeAmenaPeso", "温和区域：微湿时的湿度权重", "0.0", 0.0f, 1.0f, 0.05f, 2),
            F(kWeather, "Celula", "fAguaInteiraInicio", "水温致浸透起始（气温）", "-15", -100.0f, 50.0f, 1.0f, 0), // D337
            F(kWeather, "Celula", "fAguaInteiraPlena", "水温致浸透完全（气温）", "-25", -100.0f, 50.0f, 1.0f, 0),
            F(kWeather, "Celula", "fNeveChaoTeto", "雪地把气温压至", "-39", -60.0f, 0.0f, 1.0f, 0),
            F(kWeather, "Celula", "fNeveChaoInicio", "雪地：起始占比", "0.10", 0.0f, 1.0f, 0.05f, 2),
            F(kWeather, "Celula", "fNeveChaoCheio", "雪地：完全生效占比", "0.70", 0.0f, 1.0f, 0.05f, 2),
            F(kWeather, "Celula", "fMarGeladoTeto", "寒海把气温压至", "-30", -60.0f, 0.0f, 1.0f, 0),
            F(kWeather, "Celula", "fMarAbertoInicio", "寒海：开阔水面起始占比", "0.20", 0.0f, 1.0f, 0.05f, 2),
            F(kWeather, "Celula", "fMarAbertoCheio", "寒海：开阔水面完全占比", "0.70", 0.0f, 1.0f, 0.05f, 2),
            F(kWeather, "Celula", "fGeloFlutuanteCheio", "寒海：附近浮冰数达全冷", "24", 1.0f, 200.0f, 1.0f, 0),
            F(kWeather, "Celula", "fGeloFlutuanteRaioMetros", "寒海：浮冰统计半径（米）", "58.5", 0.0f, 150.0f, 0.5f, 1),
            F(kWeather, "Celula", "fRelaxamentoPorSegundo", "环境温度每秒漂移", "0", 0.0f, 5.0f, 0.05f, 2),
            F(kWeather, "Agua", "fAguaBase", "水温", "-12", -100.0f, 20.0f, 1.0f, 0),
            F(kWeather, "Agua", "fAguaAmplitudeNeve", "每份积雪占比带来的水温降幅", "-70", -150.0f, 0.0f, 1.0f, 0),
            F(kWeather, "Umidade", "fMolharChuva", "雨中淋湿速率", "0.020", 0.0f, 0.1f, 0.001f, 3),
            F(kWeather, "Umidade", "fMolharNeve", "湿雪中淋湿速率", "0.016", 0.0f, 0.05f, 0.001f, 3),
            F(kWeather, "Umidade", "fSecar", "干燥速率", "0.004", 0.0f, 0.05f, 0.001f, 3),
            F(kWeather, "Umidade", "fSecarVedacaoFreio", "密封衣物干燥更慢", "0.6", 0.0f, 1.0f, 0.05f, 2),
            F(kWeather, "Umidade", "fSecarPorCalor", "受热干燥", "0.10", 0.0f, 0.5f, 0.01f, 2),
            F(kWeather, "Umidade", "fSecarFrioInicio", "低温开始拖慢干燥于", "0", -50.0f, 30.0f, 1.0f, 0),
            F(kWeather, "Umidade", "fSecarFrioPleno", "低温干燥最慢于", "-25", -100.0f, 0.0f, 1.0f, 0),
            F(kWeather, "Umidade", "fSecarFrioMinimo", "深寒中剩下多少干燥", "0.15", 0.0f, 1.0f, 0.05f, 2),
            F(kWeather, "Umidade", "fSecarVento", "风力加速干燥", "2", 0.0f, 10.0f, 0.1f, 1),
            F(kWeather, "Umidade", "fSecarSol", "日照加速干燥", "0.35", 0.0f, 2.0f, 0.05f, 2),
            F(kWeather, "Umidade", "fSecarInterior", "室内干燥", "0.55", 0.0f, 2.0f, 0.05f, 2),
            F(kWeather, "Umidade", "fSecarChuvaAr", "雨中空气干燥", "0", 0.0f, 1.0f, 0.05f, 2),
            F(kWeather, "Umidade", "fSecarNeveAr", "雪中空气干燥", "0.15", 0.0f, 1.0f, 0.05f, 2),
            B(kWeather, "Umidade", "bMolhandoNaoSeca", "淋湿过程中不干燥", "1"),
            F(kWeather, "Umidade", "fFogoSeca", "火焰伤害致干（每次占比）", "0.35", 0.0f, 1.0f, 0.05f, 2),
            F(kWeather, "Umidade", "fFogoSecaPiso", "火焰不会干到此值以下", "0", 0.0f, 1.0f, 0.05f, 2),
            F(kWeather, "Umidade", "fFogoSecaTrava", "火焰干燥：两次生效间隔（秒）", "4", 0.0f, 60.0f, 1.0f, 0),
            F(kWeather, "Umidade", "fNeveUmidaAcima", "湿雪起始温度", "-5", -60.0f, 30.0f, 1.0f, 0),
            F(kWeather, "Umidade", "fNeveSecaAbaixo", "干雪低于此温度", "-25", -100.0f, 0.0f, 1.0f, 0),
            F(kWeather, "Umidade", "fNeveSecaFator", "干雪剩余淋湿", "0.02", 0.0f, 1.0f, 0.01f, 2),
            F(kWeather, "Umidade", "fTetoNeveMolhado", "积雪最多致湿到", "0.60", 0.0f, 1.0f, 0.01f, 2), // D342
            F(kWeather, "Umidade", "fNivelUmido", "微湿起始于", "0.05", 0.0f, 1.0f, 0.01f, 2),
            F(kWeather, "Umidade", "fNivelMolhado", "湿透起始于", "0.27", 0.0f, 1.0f, 0.01f, 2),
            F(kWeather, "Umidade", "fNivelEncharcado", "浸透起始于", "0.73", 0.0f, 1.0f, 0.01f, 2),
            F(kWeather, "Umidade", "fNivelHisterese", "回退滞后量", "0.03", 0.0f, 0.5f, 0.01f, 2),
            F(kWeather, "Umidade", "fAguaPesFundo", "水位及脚起始（米）", "0.05", 0.0f, 3.0f, 0.05f, 2),
            F(kWeather, "Umidade", "fAguaPernasFundo", "水位及腿起始（米）", "0.25", 0.0f, 3.0f, 0.05f, 2),
            F(kWeather, "Umidade", "fAguaTroncoFundo", "水位及躯干起始（米）", "0.90", 0.0f, 3.0f, 0.05f, 2),
            F(kWeather, "Umidade", "fAguaCabecaFundo", "水位及头起始（米）", "1.55", 0.0f, 3.0f, 0.05f, 2),
            F(kWeather, "Umidade", "fAguaPesTeto", "脚在水中最多致湿到", "0.10", 0.0f, 1.0f, 0.01f, 2),
            F(kWeather, "Umidade", "fAguaPernasTeto", "腿在水中最多致湿到", "0.35", 0.0f, 1.0f, 0.01f, 2),
            F(kWeather, "Umidade", "fAguaTroncoTeto", "躯干在水中最多致湿到", "0.75", 0.0f, 1.0f, 0.01f, 2),
            F(kWeather, "Umidade", "fAguaCabecaTeto", "头在水中最多致湿到", "1.0", 0.0f, 1.0f, 0.01f, 2),
            F(kWeather, "Umidade", "fAguaPesTaxa", "脚在水中淋湿速率", "0.005", 0.0f, 0.1f, 0.001f, 3),
            F(kWeather, "Umidade", "fAguaPernasTaxa", "腿在水中淋湿速率", "0.010", 0.0f, 0.1f, 0.001f, 3),
            F(kWeather, "Umidade", "fAguaTroncoTaxa", "躯干在水中淋湿速率", "0.020", 0.0f, 0.1f, 0.001f, 3),
            F(kWeather, "Umidade", "fAguaCabecaTaxa", "头在水中淋湿速率", "0.050", 0.0f, 0.2f, 0.001f, 3),

            // Activity & Fire.
            F(kActivity, "Atividade", "fAndar", "行走暖意", "0", -20.0f, 40.0f, 1.0f, 0),
            F(kActivity, "Atividade", "fCorrer", "奔跑暖意", "5", -20.0f, 40.0f, 1.0f, 0),
            F(kActivity, "Atividade", "fDisparar", "冲刺暖意", "12", -20.0f, 40.0f, 1.0f, 0),
            F(kActivity, "Atividade", "fCombate", "战斗暖意", "8", -20.0f, 40.0f, 1.0f, 0),
            F(kActivity, "Atividade", "fNadar", "游泳暖意", "2", -20.0f, 40.0f, 1.0f, 0),
            F(kActivity, "Calor", "fGrande", "大火", "60", 0.0f, 150.0f, 1.0f, 0),
            F(kActivity, "Calor", "fLava", "附近岩浆暖意", "54", 0.0f, 150.0f, 1.0f, 0),
            F(kActivity, "Calor", "fMedio", "中火", "40", 0.0f, 150.0f, 1.0f, 0),
            F(kActivity, "Calor", "fPequeno", "小火", "25", 0.0f, 150.0f, 1.0f, 0),
            F(kActivity, "Calor", "fOutro", "其他热源", "15", 0.0f, 150.0f, 1.0f, 0),
            F(kActivity, "Calor", "fRaioBuscaMetros", "热源搜索半径（米）", "15", 1.0f, 50.0f, 1.0f, 0),

            // Shelter.
            F(kShelter, "Abrigo", "fImprovisadaPiso", "简易帐篷地面温度", "-80", -150.0f, 50.0f, 1.0f, 0),
            F(kShelter, "Abrigo", "fImprovisadaRaioMetros", "简易帐篷半径（米）", "2.0", 0.5f, 10.0f, 0.25f, 2),
            F(kShelter, "Abrigo", "fImprovisadaFrenteMetros", "简易帐篷正面（米）", "2.0", 0.0f, 10.0f, 0.25f, 2),
            F(kShelter, "Abrigo", "fImprovisadaLadoMetros", "简易帐篷：外侧工作台位置（米）", "1.95", 0.5f, 12.0f, 0.05f, 2),
            F(kShelter, "Abrigo", "fBasicaPiso", "小帐篷地面温度", "-80", -150.0f, 50.0f, 1.0f, 0),
            F(kShelter, "Abrigo", "fBasicaRaioMetros", "小帐篷半径（米）", "3.25", 0.5f, 10.0f, 0.25f, 2),
            F(kShelter, "Abrigo", "fBasicaFrenteMetros", "小帐篷正面（米）", "2.5", 0.0f, 10.0f, 0.25f, 2),
            F(kShelter, "Abrigo", "fBasicaLadoMetros", "小帐篷：外侧工作台位置（米）", "4.2", 0.5f, 12.0f, 0.05f, 2),
            F(kShelter, "Abrigo", "fAvancadaPiso", "中帐篷地面温度", "-60", -150.0f, 50.0f, 1.0f, 0),
            F(kShelter, "Abrigo", "fAvancadaRaioMetros", "中帐篷半径（米）", "4.0", 0.5f, 10.0f, 0.25f, 2),
            F(kShelter, "Abrigo", "fAvancadaFrenteMetros", "中帐篷正面（米）", "3.25", 0.0f, 10.0f, 0.25f, 2),
            F(kShelter, "Abrigo", "fAvancadaLadoMetros", "中帐篷：外侧工作台位置（米）", "5.5", 0.5f, 12.0f, 0.05f, 2),
            F(kShelter, "Abrigo", "fEspecialPiso", "大帐篷地面温度", "-37", -150.0f, 50.0f, 1.0f, 0),
            F(kShelter, "Abrigo", "fEspecialRaioMetros", "大帐篷半径（米）", "4.5", 0.5f, 10.0f, 0.25f, 2),
            F(kShelter, "Abrigo", "fEspecialFrenteMetros", "大帐篷正面（米）", "3.75", 0.0f, 10.0f, 0.25f, 2),
            F(kShelter, "Abrigo", "fEspecialLadoMetros", "大帐篷：外侧工作台位置（米）", "6.3", 0.5f, 12.0f, 0.05f, 2),
            F(kShelter, "Abrigo", "fEnceradaDeslocaPiso", "打蜡：地面温度修正", "-2", -20.0f, 20.0f, 1.0f, 0),
            F(kShelter, "Abrigo", "fEnceradaBarraChuva", "打蜡：挡雨", "1.0", 0.0f, 1.0f, 0.05f, 2),
            F(kShelter, "Abrigo", "fEnceradaSecar", "打蜡：干燥", "0.004", 0.0f, 0.05f, 0.001f, 3),
            F(kShelter, "Abrigo", "fForradaDeslocaPiso", "衬里：地面温度修正", "2", -20.0f, 20.0f, 1.0f, 0),
            F(kShelter, "Abrigo", "fForradaBarraChuva", "衬里：挡雨", "0.0", 0.0f, 1.0f, 0.05f, 2),
            F(kShelter, "Abrigo", "fForradaSecar", "衬里：干燥", "0.002", 0.0f, 0.05f, 0.001f, 3),
            F(kShelter, "Abrigo", "fSolBasico", "帐篷日照，基础档", "0", 0.0f, 60.0f, 1.0f, 0),
            F(kShelter, "Abrigo", "fSolIntermediario", "帐篷日照，中级档", "0", 0.0f, 60.0f, 1.0f, 0),
            F(kShelter, "Abrigo", "fSolRealista", "帐篷日照，写实档", "20", 0.0f, 60.0f, 1.0f, 0),
            F(kShelter, "Abrigo", "fEnceradaRetemSol", "打蜡：挡阳光", "0", 0.0f, 1.0f, 0.05f, 2),
            F(kShelter, "Abrigo", "fForradaRetemSol", "衬里：挡阳光", "1", 0.0f, 1.0f, 0.05f, 2),
            F(kShelter, "Abrigo", "fSimplesDeslocaPiso", "素面：地面温度修正", "-3", -20.0f, 20.0f, 1.0f, 0),
            F(kShelter, "Abrigo", "fSimplesBarraChuva", "素面：挡雨", "0.0", 0.0f, 1.0f, 0.05f, 2),
            F(kShelter, "Abrigo", "fSimplesSecar", "素面：干燥", "0.002", 0.0f, 0.05f, 0.001f, 3),
            F(kShelter, "Abrigo", "fSimplesRetemSol", "素面：挡阳光", "0", 0.0f, 1.0f, 0.05f, 2),
            F(kShelter, "Abrigo", "fEnceradaVedaVento", "打蜡：挡风", "1.0", 0.0f, 1.0f, 0.05f, 2),
            F(kShelter, "Abrigo", "fForradaVedaVento", "衬里：挡风", "1.0", 0.0f, 1.0f, 0.01f, 2),
            F(kShelter, "Abrigo", "fSimplesVedaVento", "素面：挡风", "0.93", 0.0f, 1.0f, 0.01f, 2),
            B(kShelter, "Abrigo", "bEnceradaSoltaMolhado", "打蜡：湿衣在帐内仍保暖", "0"),
            B(kShelter, "Abrigo", "bForradaSoltaMolhado", "衬里：湿衣在帐内仍保暖", "1"),
            B(kShelter, "Abrigo", "bSimplesSoltaMolhado", "素面：湿衣在帐内仍保暖", "0"),

            // Camp.
            F(kCamp, "Acampamento", "fGrupoRaioMetros", "随从材料计入半径（米）", "25", 1.0f, 100.0f, 1.0f, 0),
            F(kCamp, "Acampamento", "fLenhaFogueira", "搭建篝火所需木柴", "2", 0.0f, 20.0f, 1.0f, 0),
            F(kCamp, "Acampamento", "fLenhaAcender", "点燃篝火所需木柴", "4", 0.0f, 20.0f, 1.0f, 0),
            F(kCamp, "Acampamento", "fFogueiraQueimaHoras", "篝火燃烧时长（游戏小时）", "8", 0.0f, 48.0f, 1.0f, 0),
            F(kCamp, "Acampamento", "fFogueiraSomeDias", "未点燃篝火留存（游戏天）", "3", 0.0f, 30.0f, 1.0f, 0),
            F(kCamp, "Acampamento", "fPanelaRaioFogueira", "锅具取用火源半径（米）", "3", 0.5f, 15.0f, 0.5f, 1),
            F(kCamp, "Acampamento", "fFogueiraExistenteMetros", "半径内的火可代替营地火（米）", "10", 0.0f, 50.0f, 1.0f, 0), // D328
            F(kCamp, "Acampamento", "fRaioMetros", "营地半径（米）", "15", 1.0f, 100.0f, 1.0f, 0),
            F(kCamp, "Acampamento", "fFogueiraFolgaMetros", "火与帐篷距离（米）", "1.0", 0.0f, 10.0f, 0.5f, 1),
            F(kCamp, "Acampamento", "fEstacaoFolgaMetros", "工作台与帐篷距离（米）", "1.5", 0.0f, 10.0f, 0.5f, 1),
            F(kCamp, "Acampamento", "fPanelaRecolherMetros", "取回锅具的半径（米）", "1.0", 0.0f, 5.0f, 0.5f, 1),
            F(kCamp, "Acampamento", "fPanelaRecuoMetros", "锅具距火堆距离（米）", "1.7", 0.0f, 5.0f, 0.1f, 1), // D301
            B(kCamp, "Acampamento", "bLuzNaTenda", "帐篷内挂灯", "1"),
            C(kCamp, "Acampamento", "iModeloTenda", "帐篷外观", "1", "诺德帐篷|长冬帐篷"), // D278, D352
            F(kCamp, "Acampamento", "fLuzAlturaMetros", "挂灯高度（米）", "0.4", 0.0f, 2.0f, 0.1f, 1),
            F(kCamp, "Acampamento", "fEstacaoPassoMetros", "工作台间距（米）", "1.5", 0.0f, 10.0f, 0.5f, 1),
            F(kCamp, "Acampamento", "fSemTendaMetros", "无帐篷时距离（米）", "1.5", 0.0f, 10.0f, 0.5f, 1),
            F(kCamp, "Acampamento", "fBlueprintDistanciaMetros", "蓝图前置距离（米）", "2.0", 0.0f, 10.0f, 0.5f, 1),
            F(kCamp, "Acampamento", "fRodaRaio", "营地轮盘半径（1080p 像素）", "230", 120.0f, 400.0f, 10.0f, 0),
            F(kCamp, "Acampamento", "fBlueprintDistanciaMaximaMetros", "最远可扎营距离（米）", "20", 1.0f, 100.0f, 1.0f, 0),
            F(kCamp, "Acampamento", "fPegadaFogueiraMetros", "篝火占位（米）", "0.6", 0.0f, 3.0f, 0.1f, 1),
            F(kCamp, "Acampamento", "fPegadaEstacaoMetros", "工作台占位（米）", "0.8", 0.0f, 3.0f, 0.1f, 1),
            F(kCamp, "Acampamento", "fInclinacaoMaximaGraus", "最大地面坡度（度）", "20", 0.0f, 60.0f, 1.0f, 0),
            F(kCamp, "Acampamento", "fObstaculoMetros", "最高障碍（米）", "0.4", 0.0f, 3.0f, 0.1f, 1),
            F(kCamp, "Acampamento", "fPortaDesnivelMetros", "帐篷门相对中心高差（米）", "0.3", 0.0f, 3.0f, 0.1f, 1), // D305
            F(kCamp, "Acampamento", "fGiroGrausPorSegundo", "旋转速度（度/秒）", "90", 10.0f, 360.0f, 10.0f, 0),
            F(kCamp, "Acampamento", "fConfortoFogueira", "篝火舒适度", "3", 0.0f, 20.0f, 0.5f, 1),
            F(kCamp, "Acampamento", "fSegundosPorPontoConforto", "每点舒适所需休息秒数", "1440", 0.0f, 3600.0f, 60.0f, 0),
            F(kCamp, "Acampamento", "fDescansoGanho", "每秒休息增长", "1", 0.0f, 10.0f, 0.1f, 1),

            // Magic.
            F(kMagic, "Magia", "fPeleNovato", "皮肤术，新手", "10", 0.0f, 100.0f, 1.0f, 0),
            F(kMagic, "Magia", "fPeleAprendiz", "皮肤术，学徒", "20", 0.0f, 100.0f, 1.0f, 0),
            F(kMagic, "Magia", "fPeleAdepto", "皮肤术，专家", "30", 0.0f, 100.0f, 1.0f, 0),
            F(kMagic, "Magia", "fVentoNovato", "寒风术，新手", "10", 0.0f, 100.0f, 1.0f, 0),
            F(kMagic, "Magia", "fVentoAprendiz", "寒风术，学徒", "20", 0.0f, 100.0f, 1.0f, 0),
            F(kMagic, "Magia", "fVentoAdepto", "寒风术，专家", "30", 0.0f, 100.0f, 1.0f, 0),
            F(kMagic, "Magia", "fVentoSeguraNovato", "寒风术覆盖占比，新手", "0.40", 0.0f, 1.0f, 0.05f, 2),
            F(kMagic, "Magia", "fVentoSeguraAprendiz", "寒风术覆盖占比，学徒", "0.70", 0.0f, 1.0f, 0.05f, 2),
            F(kMagic, "Magia", "fVentoSeguraAdepto", "寒风术覆盖占比，专家", "1.00", 0.0f, 1.0f, 0.05f, 2),
            F(kMagic, "Magia", "fAlivioNovato", "舒缓术，新手", "15", 0.0f, 100.0f, 1.0f, 0),
            F(kMagic, "Magia", "fAlivioAprendiz", "舒缓术，学徒", "25", 0.0f, 100.0f, 1.0f, 0),
            F(kMagic, "Magia", "fAlivioAdepto", "舒缓术，专家", "35", 0.0f, 100.0f, 1.0f, 0),
            F(kMagic, "Magia", "fAlivioRebote", "舒缓：每度抵消的亏欠", "1", 0.0f, 5.0f, 0.1f, 1),
            F(kMagic, "Magia", "fAlivioRecarga", "舒缓：再次生效所需秒数", "60", 0.0f, 600.0f, 5.0f, 0),
            F(kMagic, "Magia", "fBebida", "冷饮", "20", 0.0f, 100.0f, 1.0f, 0),
            F(kMagic, "Magia", "fAbrigoMenorHoras", "次级遮蔽，游戏小时", "2", 0.0f, 24.0f, 0.5f, 1),
            F(kMagic, "Magia", "fAbrigoMaiorHoras", "高级遮蔽，游戏小时", "8", 8.0f, 48.0f, 1.0f, 0),
            F(kMagic, "Magia", "fConjuradoDistanciaMetros", "召唤遮蔽，前置米数", "1", 0.0f, 10.0f, 0.5f, 1), // D331
            F(kMagic, "Magia", "fConfortoMaior", "高级营地舒适", "8", 0.0f, 30.0f, 0.5f, 1),
            // Fase 16 (D286-D290).
            F(kMagic, "Magia", "fProtecaoAgua", "挡雨术：阻止的淋湿占比", "0.75", 0.0f, 1.0f, 0.05f, 2),
            F(kMagic, "Magia", "fSecarCusto", "蒸汽烘干：每次全湿回复度数", "15", 0.0f, 60.0f, 1.0f, 0),
            B(kMagic, "Magia", "bVentoSegura", "寒风术在火边维持体温", "1"),
            F(kMagic, "Magia", "fResistFrioGraus", "抗寒：每 100% 对应度数", "40", 0.0f, 100.0f, 1.0f, 0),
            F(kMagic, "Magia", "fResistFrioTeto", "抗寒：计入的最高百分比", "85", 0.0f, 100.0f, 5.0f, 0),
            // Fase 15 (D280-D284): hot food and drink.
            B(kMagic, "Comida", "bLigado", "热食与热饮可暖身", "1"),
            B(kMagic, "Comida", "bNoBasico", "基础档也启用热食热饮", "0"),
            F(kMagic, "Comida", "fComidaCalor", "热食：暖意", "10", 0.0f, 50.0f, 1.0f, 0),
            F(kMagic, "Comida", "fComidaHoras", "热食：持续游戏小时", "2", 0.0f, 24.0f, 0.25f, 2),
            F(kMagic, "Comida", "fComidaTetoHoras", "热食：重复进食后最长小时", "2", 0.0f, 48.0f, 0.25f, 2),
            F(kMagic, "Comida", "fBebidaCalor", "热饮：暖意", "5", 0.0f, 50.0f, 1.0f, 0),
            F(kMagic, "Comida", "fBebidaHoras", "热饮：持续游戏小时", "1", 0.0f, 24.0f, 0.25f, 2),
            F(kMagic, "Comida", "fBebidaTetoHoras", "热饮：重复饮用后最长小时", "1", 0.0f, 48.0f, 0.25f, 2),
            T(kMagic, "Comida", "sComidas", "热食清单（插件|FormID 列表）", "Skyrim.esm|0EBA01, Skyrim.esm|0F4314, Skyrim.esm|0F4315, Skyrim.esm|0F431B, Skyrim.esm|0F431C, Skyrim.esm|0F431D, Skyrim.esm|0F431E, Skyrim.esm|0F4320, Skyrim.esm|0EBA02, HearthFires.esm|00353D, HearthFires.esm|00353E, Dragonborn.esm|03CD5B"),
            T(kMagic, "Comida", "sBebidas", "热饮清单（插件|FormID 列表）", "Longwinter_Core.esp|000929"),
            T(kMagic, "Comida", "sBebidasAlcoolicas", "额外酒类饮品（插件|FormID 列表）", ""),
            B(kMagic, "Comida", "bImpulsoLigado", "进食饮用的即时效果", "1"),
            B(kMagic, "Comida", "bCartaoCalor", "在 SkyUI 物品栏显示长冬暖意值", "1"),
            F(kMagic, "Comida", "fImpulsoComidaQuente", "热食：即时回暖", "4", 0.0f, 20.0f, 0.5f, 1),
            F(kMagic, "Comida", "fImpulsoBebidaQuente", "热饮：即时回暖", "3", 0.0f, 20.0f, 0.5f, 1),
            F(kMagic, "Comida", "fImpulsoAlcool", "酒类：即时回暖", "2", 0.0f, 10.0f, 0.5f, 1),
            F(kMagic, "Comida", "fImpulsoRefrescante", "清凉食物：即时降温", "2", 0.0f, 5.0f, 0.5f, 1),
            F(kMagic, "Comida", "fImpulsoTetoCalor", "饮食：回暖上限", "64", 0.0f, 69.0f, 1.0f, 0),
            F(kMagic, "Comida", "fImpulsoPisoRefrescante", "清凉食物：降温下限", "25", 0.0f, 50.0f, 1.0f, 0),
            T(kMagic, "Comida", "sRefrescantes", "清凉物品清单（插件|FormID 列表）", "HearthFires.esm|003534, HearthFires.esm|00353B"),

            // Consequences.
            F(kConsequences, "Consequencias", "fDanoCongelando", "「冻僵」阶段伤害", "0.002", 0.0f, 0.05f, 0.001f, 3),
            F(kConsequences, "Consequencias", "fDanoHipotermia", "「失温」阶段伤害", "0.008", 0.0f, 0.05f, 0.001f, 3),
            F(kConsequences, "Consequencias", "fDanoPisoVida", "寒冷伤害的生命下限", "0.10", 0.0f, 1.0f, 0.05f, 2),
            F(kConsequences, "Consequencias", "fDanoPisoMargem", "接近下限时不再回血的距离", "0.02", 0.0f, 0.5f, 0.01f, 2),
            F(kConsequences, "Consequencias", "fCongelamentoPenalidadeVida", "冻伤损失的生命", "0.15", 0.0f, 0.9f, 0.05f, 2),
            F(kConsequences, "Consequencias", "fMagickaFrioInicio", "法力：受寒起始于", "25", 0.0f, 100.0f, 1.0f, 0),
            F(kConsequences, "Consequencias", "fMagickaFrioPleno", "法力：受寒完全于", "90", 0.0f, 100.0f, 1.0f, 0),
            F(kConsequences, "Consequencias", "fMagickaFrioMaximo", "法力恢复全损值", "0.5", 0.0f, 1.0f, 0.05f, 2),
            F(kConsequences, "Consequencias", "fStaminaFrioInicio", "耐力：受寒起始于", "25", 0.0f, 100.0f, 1.0f, 0),
            F(kConsequences, "Consequencias", "fStaminaFrioPleno", "耐力：受寒完全于", "90", 0.0f, 100.0f, 1.0f, 0),
            F(kConsequences, "Consequencias", "fStaminaFrioMaximo", "耐力恢复全损值", "0.5", 0.0f, 1.0f, 0.05f, 2),
            F(kConsequences, "Consequencias", "fConjuracaoCalorInicio", "施法延迟：高温起始于", "50", 0.0f, 100.0f, 1.0f, 0),
            F(kConsequences, "Consequencias", "fConjuracaoCalorPleno", "施法延迟：高温完全于", "100", 0.0f, 100.0f, 1.0f, 0),
            F(kConsequences, "Consequencias", "fConjuracaoCalorMaximo", "完全时的施法延迟（秒）", "0.5", 0.0f, 3.0f, 0.05f, 2),
            F(kConsequences, "Consequencias", "fDividaReferencia", "使恢复减半的亏欠值", "100", 1.0f, 500.0f, 5.0f, 0),
            F(kConsequences, "Consequencias", "fDividaPisoRecuperacao", "最慢恢复系数", "0.4", 0.0f, 1.0f, 0.05f, 2),
            F(kConsequences, "Consequencias", "fDividaAvisoLeve", "亏欠警告：轻度", "25", 0.0f, 500.0f, 5.0f, 0),
            F(kConsequences, "Consequencias", "fDividaAvisoPesada", "亏欠警告：重度", "100", 0.0f, 500.0f, 5.0f, 0),
            F(kConsequences, "Consequencias", "fDesmaioIntervalo", "两次昏迷间隔（秒）", "30", 5.0f, 300.0f, 5.0f, 0),
            F(kConsequences, "Consequencias", "fVolumeTeto", "蓬松惩罚上限", "0.5", 0.0f, 1.0f, 0.05f, 2),
            F(kConsequences, "Consequencias", "fLentidaoFrioInicio", "寒冷减速起始于", "50", 0.0f, 100.0f, 1.0f, 0),
            F(kConsequences, "Consequencias", "fLentidaoFrioPleno", "寒冷减速完全于", "90", 0.0f, 100.0f, 1.0f, 0),
            F(kConsequences, "Consequencias", "fLentidaoFrioMaximo", "完全时的减速系数", "0.79", 0.0f, 1.0f, 0.01f, 2),
            F(kConsequences, "Consequencias", "fLentidaoCalorInicio", "高温减速起始于", "50", 0.0f, 100.0f, 1.0f, 0),
            F(kConsequences, "Consequencias", "fLentidaoCalorPleno", "高温减速完全于", "90", 0.0f, 100.0f, 1.0f, 0),
            F(kConsequences, "Consequencias", "fLentidaoCalorMaximo", "完全时的减速系数", "0.79", 0.0f, 1.0f, 0.01f, 2),
            B(kConsequences, "Consequencias", "bCombateSuspende", "战斗中暂停惩罚", "1"),
            F(kConsequences, "Consequencias", "fArcoEscala", "拉弓惩罚倍率", "1.0", 0.0f, 3.0f, 0.1f, 1),
            B(kConsequences, "Consequencias", "bRefrescarVelocidade", "以负重扰动刷新速度", "1"),
            F(kConsequences, "Consequencias", "fDesmaioEmpurrao", "昏迷推倒力度", "0.0", 0.0f, 100.0f, 1.0f, 1),
            F(kConsequences, "Desmaio", "fAldeiaChance", "寒冷：聚落救援几率", "0.60", 0.0f, 1.0f, 0.05f, 2),
            F(kConsequences, "Desmaio", "fAldeiaAlcance", "寒冷：聚落搜索半径（米）", "1000", 0.0f, 5000.0f, 50.0f, 0),
            F(kConsequences, "Desmaio", "fEstradaChance", "寒冷：路边救援几率", "0.35", 0.0f, 1.0f, 0.05f, 2),
            F(kConsequences, "Desmaio", "fEstradaAlcance", "寒冷：道路搜索半径（米）", "40", 0.0f, 200.0f, 5.0f, 0),
            F(kConsequences, "Desmaio", "fSeguidorChance", "随从在场：追加几率", "0.30", 0.0f, 1.0f, 0.05f, 2),
            F(kConsequences, "Desmaio", "fSeguidorAlcance", "随从搜索半径（米）", "30", 0.0f, 200.0f, 5.0f, 0),
            F(kConsequences, "Desmaio", "fChanceTeto", "救援几率上限", "0.95", 0.0f, 1.0f, 0.05f, 2),
            F(kConsequences, "Desmaio", "fRouboChance", "路边未获救被洗劫的几率", "1.0", 0.0f, 1.0f, 0.05f, 2),
            F(kConsequences, "Desmaio", "fRouboOuroMin", "被拿走金币下限", "0.25", 0.0f, 1.0f, 0.05f, 2),
            F(kConsequences, "Desmaio", "fRouboOuroMax", "被拿走金币上限", "0.60", 0.0f, 1.0f, 0.05f, 2),
            F(kConsequences, "Desmaio", "fMorteChance", "未获救即死亡（致命档）", "0.35", 0.0f, 1.0f, 0.05f, 2),
            F(kConsequences, "Desmaio", "fCalorChance", "高温：附近有阴凉、水或出口时的救援几率", "0.70", 0.0f, 1.0f, 0.05f, 2),
            F(kConsequences, "Desmaio", "fCalorAguaAlcance", "高温：水源搜索半径（米）", "60", 0.0f, 300.0f, 5.0f, 0),
            F(kConsequences, "Desmaio", "fCalorSombraAlcance", "高温：阴凉搜索半径（米）", "40", 0.0f, 300.0f, 5.0f, 0),
            F(kConsequences, "Desmaio", "fCalorSaidaAlcance", "高温：出口门搜索半径（米）", "150", 0.0f, 1000.0f, 10.0f, 0),
            F(kConsequences, "Desmaio", "fCalorSeguidorAlcance", "高温：随从携救距离倍率", "2.0", 1.0f, 5.0f, 0.5f, 1),
            F(kConsequences, "Desmaio", "fTelaPreta", "黑屏时长（秒）", "6", 1.0f, 30.0f, 1.0f, 0),
            F(kConsequences, "Desmaio", "fQueda", "黑屏前倒地（秒）", "3", 0.0f, 15.0f, 0.5f, 1),
            F(kConsequences, "Desmaio", "fVoltaDoPreto", "从黑屏淡回（秒）", "3", 0.0f, 15.0f, 0.5f, 1),
            // Fase 14: the blackout (D260), the stage skills (D256), frostbite (D257).
            B(kConsequences, "Desmaio", "bBlackoutPrimeiraPessoa", "第一人称：淡黑，不倒地", "1"),
            B(kConsequences, "Desmaio", "bQuedaAnimada", "第三人称：播放倒地动画", "1"), // D315
            F(kConsequences, "Desmaio", "fBlackout", "第一人称：淡黑时长（秒）", "3", 0.5f, 15.0f, 0.5f, 1),
            F(kConsequences, "Consequencias", "fRegenVidaComFrio", "「寒冷」阶段的回血损失", "0.10", 0.0f, 1.0f, 0.05f, 2),
            F(kConsequences, "Consequencias", "fPericiaCombateCongelando", "战斗与魔法技能损失，冻僵", "10", 0.0f, 100.0f, 5.0f, 0),
            F(kConsequences, "Consequencias", "fPericiaCombateHipotermia", "战斗与魔法技能损失，失温", "30", 0.0f, 100.0f, 5.0f, 0),
            F(kConsequences, "Consequencias", "fPericiaCombateMorte", "战斗与魔法技能损失，冻死", "60", 0.0f, 100.0f, 5.0f, 0),
            F(kConsequences, "Consequencias", "fPericiaLadinoCongelando", "开锁与扒窃损失，冻僵", "30", 0.0f, 100.0f, 5.0f, 0),
            F(kConsequences, "Consequencias", "fPericiaLadinoHipotermia", "开锁与扒窃损失，失温", "60", 0.0f, 100.0f, 5.0f, 0),
            F(kConsequences, "Consequencias", "fPericiaLadinoMorte", "开锁与扒窃损失，冻死", "100", 0.0f, 100.0f, 5.0f, 0),
            F(kConsequences, "Consequencias", "fPericiaFurtividadeFalaHipotermia", "潜行与口才损失，失温", "30", 0.0f, 100.0f, 5.0f, 0),
            F(kConsequences, "Consequencias", "fPericiaFurtividadeFalaMorte", "潜行与口才损失，冻死", "60", 0.0f, 100.0f, 5.0f, 0),
            B(kConsequences, "Ulceracao", "bLigado", "按部位发生的冻伤", "1"),
            I(kConsequences, "Ulceracao", "iTeto", "冻伤：最高级别", "3", 1.0f, 10.0f),
            F(kConsequences, "Ulceracao", "fLimiar", "冻伤：可发生的受寒深度", "70", 0.0f, 100.0f, 1.0f, 0),
            F(kConsequences, "Ulceracao", "fIntervalo", "冻伤：两次判定的间隔（秒）", "60", 5.0f, 600.0f, 5.0f, 0),
            F(kConsequences, "Ulceracao", "fChance", "冻伤：每次判定每处裸露部位的几率", "0.10", 0.0f, 1.0f, 0.01f, 2),
            F(kConsequences, "Ulceracao", "fChanceResgate", "冻伤：受寒昏迷时的几率", "0.50", 0.0f, 1.0f, 0.05f, 2),
            F(kConsequences, "Ulceracao", "fCuraSegundos", "冻伤：回暖治愈一级所需秒数", "300", 0.0f, 3600.0f, 30.0f, 0),
            F(kConsequences, "Ulceracao", "fCuraLimiar", "冻伤：受寒低于此值时可自愈", "25", 0.0f, 100.0f, 1.0f, 0),
            F(kConsequences, "Ulceracao", "fCorpoRegen", "冻伤，躯干：每级损失的回血", "0.15", 0.0f, 1.0f, 0.05f, 2),
            F(kConsequences, "Ulceracao", "fCabecaFala", "冻伤，头部：每级损失的口才", "10", 0.0f, 100.0f, 1.0f, 0),
            F(kConsequences, "Ulceracao", "fCabecaMagia", "冻伤，头部：每级损失的魔法技能", "10", 0.0f, 100.0f, 1.0f, 0),
            F(kConsequences, "Ulceracao", "fMaosArmas", "冻伤，手部：每级损失的战斗技能", "10", 0.0f, 100.0f, 1.0f, 0),
            F(kConsequences, "Ulceracao", "fMaosLadino", "冻伤，手部：每级损失的开锁与扒窃", "20", 0.0f, 100.0f, 1.0f, 0),
            F(kConsequences, "Ulceracao", "fMaosArco", "冻伤，手部：每级损失的拉弓速度", "0.05", 0.0f, 1.0f, 0.01f, 2),
            F(kConsequences, "Ulceracao", "fMaosConjuracao", "冻伤，手部：每级施法延迟（秒）", "0.15", 0.0f, 2.0f, 0.05f, 2),
            F(kConsequences, "Ulceracao", "fPesVelocidade", "冻伤，足部：每级损失的移动", "0.10", 0.0f, 1.0f, 0.05f, 2),
            F(kConsequences, "Ulceracao", "fPesFurtividade", "冻伤，足部：每级损失的潜行", "10", 0.0f, 100.0f, 1.0f, 0),
            F(kConsequences, "Desmaio", "fHorasMin", "昏迷经过小时下限", "2", 0.0f, 24.0f, 0.5f, 1),
            F(kConsequences, "Desmaio", "fHorasMax", "昏迷经过小时上限", "6", 0.0f, 24.0f, 0.5f, 1),
            F(kConsequences, "Desmaio", "fCorpoNoLugarFrio", "原地醒来，低温体温", "-89", -100.0f, 0.0f, 1.0f, 0),
            F(kConsequences, "Desmaio", "fCorpoNoLugarCalor", "原地醒来，高温体温", "89", 0.0f, 100.0f, 1.0f, 0),
            F(kConsequences, "Desmaio", "fCorpoResgatadoFrio", "受寒获救后的体温", "-55", -100.0f, 0.0f, 1.0f, 0),
            F(kConsequences, "Desmaio", "fCorpoResgatadoCalor", "中暑获救后的体温", "55", 0.0f, 100.0f, 1.0f, 0),
            F(kConsequences, "Desmaio", "fUmidadeAgua", "在水边醒来时的湿度", "0.5", 0.0f, 1.0f, 0.05f, 2),
            F(kConsequences, "Desmaio", "fIntervaloAposAcordar", "醒来后免再昏迷（秒）", "60", 30.0f, 900.0f, 10.0f, 0),
            F(kConsequences, "Desmaio", "fIntervaloAposAcordarNaAgua", "……在水中（秒）", "0", 0.0f, 900.0f, 10.0f, 0),
            F(kConsequences, "Desmaio", "fQuedaAckEspera", "倒地动画：等待时长（秒）", "2", 0.5f, 5.0f, 0.5f, 1),
            F(kConsequences, "Desmaio", "fQuedaSomJoelhos", "倒地动画：膝盖音效时点（秒）", "2.35", 0.0f, 6.0f, 0.05f, 2),
            F(kConsequences, "Desmaio", "fQuedaVolumeJoelhos", "倒地动画：膝盖音效音量", "0.25", 0.0f, 1.0f, 0.05f, 2),
            F(kConsequences, "Desmaio", "fQuedaSomCorpo", "倒地动画：身体音效时点（秒）", "4.08", 0.0f, 6.0f, 0.05f, 2),
            F(kConsequences, "Desmaio", "fQuedaVolumeCorpo", "倒地动画：身体音效音量", "0.80", 0.0f, 1.0f, 0.05f, 2),
            F(kConsequences, "Desmaio", "fQuedaSomAtraso", "倒地动画：超时丢弃音效（秒）", "0.45", 0.0f, 2.0f, 0.05f, 2),
            F(kConsequences, "Desmaio", "fQuedaEscuro", "倒地动画：黑屏时点（秒）", "5", 1.0f, 6.0f, 0.25f, 2),
            F(kConsequences, "Desmaio", "fSecoAlcance", "水中昏迷：干地搜索半径（米）", "150", 10.0f, 500.0f, 10.0f, 0),
            F(kConsequences, "Desmaio", "fSorteioRaio", "救援抽取：聚落半径（米）", "1500", 0.0f, 20000.0f, 100.0f, 0),
            I(kConsequences, "Desmaio", "iSorteioQuantos", "救援抽取：聚落数量上限", "3", 1.0f, 10.0f),
            F(kConsequences, "Desmaio", "fSorteioEscala", "救援抽取：距离尺度（米）", "1000", 0.0f, 10000.0f, 50.0f, 0),
            F(kConsequences, "Desmaio", "fPesoEstalagem", "救援抽取：客栈权重", "2.0", 0.0f, 10.0f, 0.5f, 1),
            F(kConsequences, "Desmaio", "fPesoTemplo", "救援抽取：神庙权重", "1.5", 0.0f, 10.0f, 0.5f, 1), // D347
            T(kConsequences, "Desmaio", "sInterioresResgate", "可救援室内（地点关键词）",
                "LocTypeInn, LocTypeHouse, LocTypeTemple"),
            T(kConsequences, "Desmaio", "sInterioresFora", "排除的室内（关键词）",
                "LocTypePlayerHouse, LocTypeCemetery, LocTypeJail, LocTypeDungeon, LocTypeCastle"),
            T(kConsequences, "Desmaio", "sLugaresFechados", "不可救援的地点（地点>钥匙）",
                "Skyrim.esm|076F3A>Skyrim.esm|01F259, Skyrim.esm|019429>Skyrim.esm|01BDB3, Skyrim.esm|03444E>Skyrim.esm|01BDB3, Skyrim.esm|0130E9>Skyrim.esm|024029, Skyrim.esm|0130E9>Skyrim.esm|013747, Skyrim.esm|0130E9>Skyrim.esm|0A82B9, HearthFires.esm|004D57, HearthFires.esm|00308A>HearthFires.esm|00305E@100, HearthFires.esm|005209>HearthFires.esm|00BE09@100, HearthFires.esm|00520A>HearthFires.esm|010BEE@100"),

            // NPCs.
            I(kNpcs, "NPCs", "iTetoAtores", "同时在场的 NPC 上限", "40", 0.0f, 200.0f),
            I(kNpcs, "NPCs", "iSeguidorBleedout", "随从进入死亡阶段（0-2）", "1", 0.0f, 2.0f),

            // Visual.
            F(kVisual, "Visual", "fTelaForca1", "色调强度，阶段 1", "0.33", 0.0f, 1.0f, 0.01f, 2),
            F(kVisual, "Visual", "fTelaForca2", "色调强度，阶段 2", "0.66", 0.0f, 1.0f, 0.01f, 2),
            F(kVisual, "Visual", "fTelaForca3", "色调强度，阶段 3", "1.0", 0.0f, 1.0f, 0.01f, 2),
            T(kVisual, "Visual", "sTelaFrio", "寒冷色调（插件|FormID）", "Skyrim.esm|0B79F8"),
            T(kVisual, "Visual", "sTelaCalor", "高温色调（插件|FormID）", "Skyrim.esm|0B3466"),
            F(kVisual, "Visual", "fTremorForca", "震动强度", "0.2", 0.0f, 1.0f, 0.05f, 2),
            F(kVisual, "Visual", "fTremorDuracaoSeg", "震动时长（秒）", "1.5", 0.1f, 5.0f, 0.1f, 1),
            F(kVisual, "Visual", "fTremorIntervaloSeg", "震动间隔（秒）", "15", 1.0f, 120.0f, 1.0f, 0),
            I(kVisual, "Visual", "iSomGeloNivel", "冰霜音效起始色调等级（2 = 失温）", "2", 1.0f, 3.0f),
            F(kVisual, "Visual", "fSomGeloVolume", "冰霜音效音量", "0.8", 0.0f, 1.0f, 0.05f, 2),
            T(kVisual, "Visual", "sSomGelo", "冰霜音效（插件|FormID）", "Skyrim.esm|03E5CC"),
            T(kVisual, "Visual", "sDesmaioImod", "昏迷淡出（插件|FormID）", "Skyrim.esm|0F756D"),
            T(kVisual, "Visual", "sBeberIdle", "饮用待机（插件|FormID）", "Skyrim.esm|0D33B0"),
            T(kVisual, "Visual", "sBeberObjeto", "饮用物件（插件|FormID）", "Skyrim.esm|0D36C8"), // D291
            F(kVisual, "Visual", "fBeberCanecaSeg", "幻术杯：停留秒数", "8", 0.0f, 60.0f, 1.0f, 0), // D291
            F(kVisual, "Visual", "fBeberGuardarSeg", "饮用：等待双手放下（秒）", "3", 0.0f, 10.0f, 0.5f, 1), // D311
            F(kVisual, "Visual", "fBeberIdleSeg", "饮用：待机释放时点（秒）", "5.7", 0.5f, 10.0f, 0.05f, 2),   // D311, D345
            F(kVisual, "Visual", "fSinalFrioIntervaloSeg", "受寒动作间隔（秒）", "120", 5.0f, 600.0f, 5.0f, 0),
            F(kVisual, "Visual", "fSinalFrioDepoisLutaSeg", "受寒动作：战斗后延迟（秒）", "30", 0.0f, 300.0f, 5.0f, 0),
            F(kVisual, "Visual", "fSinalFrioPerigoMetros", "受寒动作：敌人半径（米）", "30", 0.0f, 200.0f, 5.0f, 0),
            F(kVisual, "Visual", "fSinalFrioParadoSeg", "受寒动作：静止秒数", "3", 0.0f, 30.0f, 0.5f, 1),
            F(kVisual, "Visual", "fSinalFrioMaosParadoSeg", "暖手：停下后秒数", "6", 5.0f, 10.0f, 0.5f, 1),
            F(kVisual, "Visual", "fSinalFrioCarenciaSeg", "受寒动作：开门、读档或菜单后的宽限（秒）", "10", 0.0f, 120.0f, 1.0f, 0),
            F(kVisual, "Visual", "fSinalFrioGestoSeg", "受寒动作：一步打断的秒数", "15", 0.0f, 60.0f, 1.0f, 0),
            B(kVisual, "Visual", "bSinalCalor", "实验性受热动作（重启游戏后生效）", "0"),
            B(kVisual, "Visual", "bSinalCalorEmMovimento", "移动中擦汗（重启游戏后生效）", "0"),
            F(kVisual, "Visual", "fSinalCalorIntervaloSeg", "受热动作间隔（秒）", "30",
                Apply::kHeatGestureIntervalMin, Apply::kHeatGestureIntervalMax, 1.0f, 0),
            F(kVisual, "Marcadores", "fFrioTermometro", "标记：感到寒冷不高于", "-10", -200.0f, 200.0f, 1.0f, 0),
            F(kVisual, "Marcadores", "fCalorTermometro", "标记：感到炎热不低于", "25", -200.0f, 200.0f, 1.0f, 0),
            F(kVisual, "Marcadores", "fHistereseTermometro", "标记：温度计回差", "3", 0.0f, 50.0f, 0.5f, 1),
            F(kVisual, "Marcadores", "fHistereseCorpo", "标记：体温回差（寒冷解除）", "2", 0.0f, 50.0f, 0.5f, 1),
            F(kVisual, "Marcadores", "fEncharcado", "标记：浸透起始湿度", "0.73", 0.0f, 1.0f, 0.01f, 2),
            F(kVisual, "Marcadores", "fHistereseUmidade", "标记：湿度回差", "0.05", 0.0f, 0.5f, 0.01f, 2),
            T(kVisual, "Visual", "sSinalFrioIdle", "受寒待机动作（插件|FormID）", "Skyrim.esm|019793"),
            T(kVisual, "Visual", "sSinalFrioIdleFogo", "火边受寒待机（插件|FormID）", "Skyrim.esm|0E8642"), // D306

            // Messages.
            T(kMessages, "Visual", "sMensagemMortePiora", "冻死，恶化", "你快要冻死了。立刻取暖。"),
            T(kMessages, "Visual", "sMensagemHipotermiaPiora", "失温，恶化", "失温。你的身体正在寒冷中衰竭。"),
            T(kMessages, "Visual", "sMensagemHipotermiaMelhora", "失温，好转", "你仍然冷得危险。"),
            T(kMessages, "Visual", "sMensagemCongelandoPiora", "冻僵，恶化", "你正在冻僵。"),
            T(kMessages, "Visual", "sMensagemCongelandoMelhora", "冻僵，好转", "最冷的阶段正在过去。"),
            T(kMessages, "Visual", "sMensagemComFrioPiora", "寒冷，恶化", "你感到寒冷。"),
            T(kMessages, "Visual", "sMensagemComFrioMelhora", "寒冷，好转", "你正在回暖，但仍然寒冷。"),
            T(kMessages, "Visual", "sMensagemFrescoPiora", "微凉，恶化", "你感到一丝凉意。"),
            T(kMessages, "Visual", "sMensagemFrescoMelhora", "微凉，好转", "你快要恢复舒适了。"),
            T(kMessages, "Visual", "sMensagemMornoPiora", "舒适，恶化", "你感到舒适。"),
            T(kMessages, "Visual", "sMensagemMornoMelhora", "舒适，好转", "你又恢复了舒适。"),
            T(kMessages, "Visual", "sMensagemQuentePiora", "温暖，恶化", "你感到温暖。"),
            T(kMessages, "Visual", "sMensagemQuenteMelhora", "温暖，好转", "你正在降温，但仍然暖和。"),
            T(kMessages, "Visual", "sMensagemSuperaquecidoPiora", "过热，恶化", "你正在过热。"),
            T(kMessages, "Visual", "sMensagemSuperaquecidoMelhora", "过热，好转", "最热的阶段正在过去。"),
            T(kMessages, "Visual", "sMensagemExaustaoPiora", "中暑衰竭，恶化", "中暑衰竭。你需要降温。"),
            T(kMessages, "Visual", "sMensagemExaustaoMelhora", "中暑衰竭，好转", "你仍然热得危险。"),
            T(kMessages, "Visual", "sMensagemDesmaioPiora", "昏厥，恶化", "你快要被高温击倒了。"),
            // Fase 13 (D254): the three cause messages and their lock.
            T(kMessages, "Causas", "sVento", "成因：寒风刺骨", "寒风穿透了你的衣物。"),
            T(kMessages, "Causas", "sSuor", "成因：出汗", "衣物层数太多，你正在出汗。"),
            T(kMessages, "Causas", "sMolhado", "成因：湿衣结冰", "你的湿衣正在身上结冰。"),
            F(kMessages, "Causas", "fIntervaloSeg", "成因消息：重复前的秒数", "180", 0.0f, 3600.0f, 10.0f, 0),
            F(kMessages, "Causas", "fVentoForte", "成因：强风（原始风力值）", "30", 0.0f, 200.0f, 1.0f, 0),
            F(kMessages, "Causas", "fVedacaoBaixa", "成因：挡风不足的密封度", "0.50", 0.0f, 1.0f, 0.05f, 2),
            F(kMessages, "Causas", "fSuorExtra", "成因：导致出汗的闷热量", "5", 0.0f, 100.0f, 0.5f, 1),
            T(kMessages, "Inicio", "sLivro", "已加入指南书", "《长冬手记》已加入你的背包。"),
            T(kMessages, "Inicio", "sBoasVindas", "欢迎文本", "长冬\n\n从此，寒冷、风与湿意都是旅途的一部分。分层穿衣、保持干燥，在夜色夺走你的体温之前找到屋檐或扎营。天气炎热时，过多的衣物同样会害了你。\n\n背包里的《长冬手记》讲清了整套机制。扎营能力在「能力」菜单中，「解读元素」会告诉你天气正对你做什么。"),
            T(kMessages, "Inicio", "sAvisoFrio", "提示：受寒", "你感到寒冷。保暖衣物、火堆或屋檐都能让你回暖。受寒越久，恢复越慢。「能力」菜单中的「解读元素」会显示是什么在让你变冷。"),
            T(kMessages, "Inicio", "sAvisoDano", "警告：寒冷致伤", "寒冷正在伤害你。到火边或屋檐下，否则你会被击倒。"),
            T(kMessages, "Inicio", "sAvisoMolhado", "提示：淋湿", "你湿了。湿衣会失去大半保暖，在寒冷中还会结冰。到火边或屋檐下烘干。能挡风的外层同样能挡雨。"),
            T(kMessages, "Inicio", "sAvisoAbrigo", "提示：进入遮蔽", "你已避开风雨。在屋檐下，风、雨、雪都够不到你，衣物也开始变干。自己的帐篷在任何扎营处都有同样效果。"),
            T(kMessages, "Inicio", "sAvisoFogueira", "提示：篝火", "你的篝火已点燃。靠近它取暖、烘干。它会燃烧数小时后熄灭。架上锅具可烹制热食热饮，暂时缓解寒冷。"),
            T(kMessages, "Inicio", "sAvisoTenda", "提示：营地", "你的营地已搭好。在其中停留会获得「营地舒适」，持续期间你回暖更快。帐篷旁的火与工作台会增强它。使用「收起营地」或直接激活帐篷即可撤营。"),
            T(kMessages, "Inicio", "sAvisoDesmaio", "提示：昏迷", "你昏迷了。当寒冷或高温超过极限，身体会垮掉，数小时后你会在倒地处或被人带走的地方虚弱醒来。在到那一步之前，请留意体温。"),
            T(kMessages, "Inicio", "sAvisoPericia", "提示：技能专长", "你可以选择一个长冬专长。施放「能力」菜单中的生存技能或露营技能即可打开其技能树。"),
            T(kMessages, "Inicio", "sAvisoCalor", "提示：过于暖和", "你过于暖和了。在雪地里救命的衣服，在火边或阳光下会闷热。脱掉一层、找阴凉处或下水。"),

            // Thermometer.
            F(kThermometer, "Thermometer", "fThermometerUpdateSec", "更新间隔（秒）", "5.0", 1.0f, 60.0f, 0.5f, 1),
            F(kThermometer, "Thermometer", "fThermometerWidgetScale", "组件字号", "2", 1.0f, 6.0f, 1.0f, 0),
            // Fase 13 (D252, D253): the reading's trend and bands.
            F(kThermometer, "Leitura", "fTendenciaSeg", "读数：趋势回溯秒数", "30", 3.0f, 600.0f, 3.0f, 0),
            F(kThermometer, "Leitura", "fTendenciaPasso", "读数：算作趋势的变动量", "2.0", 0.1f, 50.0f, 0.5f, 1),
            F(kThermometer, "Leitura", "fAqueceLeve", "读数：保暖，微暖", "15", 0.0f, 200.0f, 1.0f, 0),
            F(kThermometer, "Leitura", "fAqueceMedio", "读数：保暖，温暖", "35", 0.0f, 200.0f, 1.0f, 0),
            F(kThermometer, "Leitura", "fAqueceMuito", "读数：保暖，很暖", "55", 0.0f, 200.0f, 1.0f, 0),
            F(kThermometer, "Leitura", "fVedaPouco", "读数：挡风，少量", "0.20", 0.0f, 1.0f, 0.05f, 2),
            F(kThermometer, "Leitura", "fVedaMetade", "读数：挡风，约一半", "0.40", 0.0f, 1.0f, 0.05f, 2),
            F(kThermometer, "Leitura", "fVedaMuito", "读数：挡风，大部分", "0.60", 0.0f, 1.0f, 0.05f, 2),

            // Perks (CSF).
            F(kPerks, "CSF", "fPerkTenacidade", "坚韧专长", "6.0", 0.0f, 20.0f, 0.5f, 1),
            F(kPerks, "CSF", "fPerkVedacaoSurv", "密封专长", "0.08", 0.0f, 0.3f, 0.01f, 2),
            F(kPerks, "CSF", "fPerkGoleAquecido", "暖饮：热饮额外暖意", "8.0", 0.0f, 20.0f, 0.5f, 1),
            F(kPerks, "CSF", "fPerkFogueira", "炉火专长", "4.0", 0.0f, 12.0f, 0.5f, 1),
            F(kPerks, "CSF", "fPerkDescanso", "休息专长", "0.06", 0.0f, 0.2f, 0.01f, 2),
            F(kPerks, "CSF", "fPerkAbrigo", "召唤遮蔽", "12.0", 0.0f, 24.0f, 1.0f, 1),
            F(kPerks, "CSF", "fPerkRainwise", "知雨：挡住的雨水占比", "0.15", 0.0f, 1.0f, 0.01f, 2),
            F(kPerks, "CSF", "fPerkTrailCook", "野外炊事：食物额外即时暖意", "0.25", 0.0f, 1.0f, 0.01f, 2),
            F(kPerks, "CSF", "fPerkDryGear", "干燥装备：篝火额外干燥", "0.25", 0.0f, 1.0f, 0.01f, 2),
            F(kPerks, "CSF", "fPerkSeasonedRest", "老练休息：睡眠后额外时长", "0.20", 0.0f, 0.2f, 0.01f, 2),
            // Fase 17 (D294-D297): how the skills rise.
            B(kPerks, "CSF", "bAvisoNivel", "显示技能升级消息", "1"),
            I(kPerks, "CSF", "iNivelInicial", "技能：起始等级", "15", 0.0f, 99.0f),
            I(kPerks, "CSF", "iNivelMaximo", "技能：等级上限", "100", 1.0f, 100.0f),
            I(kPerks, "CSF", "iNiveisPorPonto", "技能：每专长点所需等级", "25", 1.0f, 100.0f),
            F(kPerks, "CSF", "fXpPorNivel", "技能：每级经验", "1.0", 0.1f, 20.0f, 0.1f, 1),
            F(kPerks, "CSF", "fXpPorNivelPasso", "技能：每升一级追加经验", "0.0", 0.0f, 2.0f, 0.01f, 2),
            F(kPerks, "CSF", "fXpFrioPorMinuto", "生存：受寒每分钟经验", "0.5", 0.0f, 10.0f, 0.1f, 1),
            F(kPerks, "CSF", "fXpFrioTetoDia", "生存：每游戏日受寒经验上限", "10.0", 0.0f, 100.0f, 1.0f, 0),
            F(kPerks, "CSF", "fXpMontar", "露营：扎营经验", "3.0", 0.0f, 20.0f, 0.5f, 1),
            F(kPerks, "CSF", "fTravaMontarHoras", "露营：计经验扎营的最小间隔（游戏小时）", "12.0", 0.0f, 72.0f, 1.0f, 0),
            F(kPerks, "CSF", "fXpFogueira", "露营：点火经验", "3.0", 0.0f, 20.0f, 0.5f, 1),
            F(kPerks, "CSF", "fTravaFogueiraHoras", "露营：计经验点火的最小间隔（游戏小时）", "6.0", 0.0f, 72.0f, 1.0f, 0),
            F(kPerks, "CSF", "fXpDormir", "露营：在帐篷过夜的经验", "3.0", 0.0f, 20.0f, 0.5f, 1),
        };

        constexpr std::array kExcluded = {
            ExcludedSetting{ "Debug", "*",
                "diagnostic logging and test-harness hooks (bDumpTick, bScanNearby, bLogCost, "
                "iCustoACadaTiques, iNivel, sMarca, sAcampamento)" },
            ExcludedSetting{ "NPCs", "iSeguidorRefresco", "value 2 is for testing and can leave the nudge on a follower" },
            ExcludedSetting{ "Tique", "fDeltaMaximo", "numerical guard: a stall longer than this counts as this" },
            ExcludedSetting{ "Consequencias", "fPassoMinimo", "write granularity of the penalties, not a balance value" },
            ExcludedSetting{ "Consequencias", "fRefrescoCarga", "size of the speed-refresh nudge, an engine workaround" },
            ExcludedSetting{ "Material", "*", "free-form override table (Name = insulation, sealing, volume)" },
        };

        bool SameName(std::string_view a, std::string_view b)
        {
            if (a.size() != b.size()) {
                return false;
            }
            for (std::size_t i = 0; i < a.size(); ++i) {
                if (std::tolower(static_cast<unsigned char>(a[i])) != std::tolower(static_cast<unsigned char>(b[i]))) {
                    return false;
                }
            }
            return true;
        }
    }

    std::span<const std::string_view> SettingsPages()
    {
        return kPages;
    }

    std::span<const SettingEntry> SettingsCatalog()
    {
        return kEntries;
    }

    std::span<const ExcludedSetting> ExcludedSettings()
    {
        return kExcluded;
    }

    bool IsExcludedSetting(std::string_view section, std::string_view key)
    {
        for (const auto& excluded : kExcluded) {
            if (SameName(excluded.section, section) && (excluded.key == "*" || SameName(excluded.key, key))) {
                return true;
            }
        }
        return false;
    }

    std::string_view PageIntro(std::string_view page)
    {
        for (const auto& intro : kPageIntros) {
            if (SameName(intro.page, page)) {
                return intro.intro;
            }
        }
        return {};
    }

    SettingTier PageTier(std::string_view page)
    {
        for (const auto& entry : kEntries) {
            if (SameName(entry.page, page)) {
                return entry.tier;
            }
        }
        return SettingTier::Advanced;
    }

    std::vector<std::string_view> SettingChoices(const SettingEntry& entry)
    {
        std::vector<std::string_view> out;
        if (entry.kind != SettingKind::Choice || entry.choices.empty()) {
            return out;
        }
        std::string_view rest = entry.choices;
        while (true) {
            const auto bar = rest.find('|');
            out.push_back(rest.substr(0, bar));
            if (bar == std::string_view::npos) {
                break;
            }
            rest.remove_prefix(bar + 1);
        }
        return out;
    }

    std::vector<std::int32_t> PageEntryIndices(std::string_view page)
    {
        std::vector<std::int32_t> out;
        for (std::size_t i = 0; i < kEntries.size(); ++i) {
            if (SameName(kEntries[i].page, page)) {
                out.push_back(static_cast<std::int32_t>(i));
            }
        }
        return out;
    }

    const SettingEntry* FindSetting(std::string_view section, std::string_view key)
    {
        for (const auto& entry : kEntries) {
            if (SameName(entry.section, section) && SameName(entry.key, key)) {
                return &entry;
            }
        }
        return nullptr;
    }
}
