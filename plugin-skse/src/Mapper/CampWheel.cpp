#include "Mapper/CampWheel.h"

#include <algorithm>
#include <cmath>
#include <numbers>

namespace Longwinter::Mapper
{
    namespace
    {
        const char* GradeWord(ShelterGrade grade)
        {
            // Fase 12 C (D244): the names of the new list.
            switch (grade) {
            case ShelterGrade::Improvisada:
                return "简易帐篷";
            case ShelterGrade::Basica:
                return "小帐篷";
            case ShelterGrade::Avancada:
                return "中帐篷";
            case ShelterGrade::Especial:
                return "大帐篷";
            default:
                return "帐篷";
            }
        }

        const char* StationWord(StationKind station)
        {
            switch (station) {
            case StationKind::Alchemy:
                return "炼金台";
            case StationKind::Cooking:
                return "锅具";
            case StationKind::Tanning:
                return "制革架";
            case StationKind::Grindstone:
                return "磨石";
            case StationKind::Workbench:
                return "制甲工作台";
            default:
                return "工作台";
            }
        }

    }

    std::string WheelSliceLabel(const WheelSlice& slice)
    {
        if (!slice.entry || slice.option == MountOption::FirewoodFire) {
            return "篝火";
        }
        const auto& entry = *slice.entry;
        std::string label;
        switch (entry.kind) {
        case CampPieceKind::Tent:
            label = std::string(GradeWord(entry.grade)) +
                    (entry.material == ShelterMaterial::Forrada   ? "，衬里"
                     : entry.material == ShelterMaterial::Simples ? "，一次性"
                                                                          : "，打蜡");
            break;
        case CampPieceKind::Station:
            label = std::string(StationWord(entry.station)) + (entry.permanent ? "" : "，一次性");
            break;
        case CampPieceKind::Campfire:
            label = "篝火";
            break;
        default:
            label = entry.editor_id;
            break;
        }
        if (slice.count > 1) {
            label += " x" + std::to_string(slice.count);
        }
        if (slice.option == MountOption::TentOnly) {
            label += "，仅帐篷";
        }
        return label;
    }

    const char* ToString(WheelBlock block)
    {
        switch (block) {
        case WheelBlock::None:
            return "none";
        case WheelBlock::Interior:
            return "interior";
        case WheelBlock::AlreadyCamped:
            return "already_camped";
        case WheelBlock::Firewood:
            return "firewood";
        case WheelBlock::FiresOff:
            return "fires_off";
        case WheelBlock::NeedsFire:
            return "needs_fire";
        case WheelBlock::NeedsTent:
            return "needs_tent";
        case WheelBlock::StationLimit:
            return "station_limit";
        case WheelBlock::StationNotInTent:
            return "station_not_in_tent";
        }
        return "?";
    }

    MountRequest WheelRequest(const MountRequest& group, std::uint32_t kit_local, MountOption option)
    {
        MountRequest request = group;
        request.chosen_kit = kit_local;
        request.option = option;
        return request;
    }

    namespace
    {
        WheelBlock BlockOf(const MountPlan& plan)
        {
            switch (plan.refusal) {
            case MountRefusal::None:
                return WheelBlock::None;
            case MountRefusal::Interior:
                return WheelBlock::Interior;
            case MountRefusal::AlreadyCamped:
                return WheelBlock::AlreadyCamped;
            case MountRefusal::NeedsFire:
                return WheelBlock::NeedsFire;
            case MountRefusal::NeedsTent:
                return WheelBlock::NeedsTent;
            case MountRefusal::StationLimit:
                return WheelBlock::StationLimit;
            case MountRefusal::StationNotInTent:
                return WheelBlock::StationNotInTent;
            case MountRefusal::NothingToMount:
                // Only the fire kit reaches here with a kit carried: short of
                // firewood, or campfires turned off (fogueira_lenha = 0).
                return plan.fire_kit && plan.firewood_needed <= 0 ? WheelBlock::FiresOff : WheelBlock::Firewood;
            }
            return WheelBlock::None;
        }
    }

    std::vector<WheelSlice> BuildWheel(const MountRequest& group, const MapperParams& params)
    {
        std::vector<WheelSlice> slices;
        for (const auto& entry : CampCatalog()) {
            // Conserto rodada 10 C (D348): the campfire kit leaves the wheel;
            // the campfire is built from firewood alone (the slice below).
            if (entry.kind == CampPieceKind::Campfire) {
                continue;
            }
            WheelSlice slice;
            slice.kit_local = entry.kit_local;
            slice.entry = &entry;
            std::vector<int> seen;
            for (const auto& held : group.kits) {
                if (held.kit_local != entry.kit_local || held.count <= 0) {
                    continue;
                }
                slice.count += held.count;
                bool counted = false;
                for (const int h : seen) {
                    counted = counted || h == held.holder;
                }
                if (!counted) {
                    seen.push_back(held.holder);
                }
                slice.player_has = slice.player_has || held.holder == 0;
            }
            if (slice.count <= 0) {
                continue;
            }
            slice.holders = static_cast<int>(seen.size());
            // No scorer: the slice's kit is THE tent (D172), so no material
            // is weighed, and a refusal does not depend on the model.
            const MountPlan plan = PlanMount(WheelRequest(group, entry.kit_local), params);
            slice.block = BlockOf(plan);
            slice.firewood_needed = plan.firewood_needed;
            slice.firewood_carried = plan.firewood_carried;
            slice.fire_kept = plan.fire_kept;
            slice.no_fire = slice.Available() && entry.kind == CampPieceKind::Tent && !plan.campfire && !plan.fire_kept;
            slice.station_limit = plan.station_limit; // D351
            slice.stations_left_out = plan.stations_left_out;
            slices.push_back(slice);
            if (entry.kind == CampPieceKind::Tent) {
                // D328: the same tent kit alone, beside the whole camp.
                WheelSlice alone = slice;
                alone.option = MountOption::TentOnly;
                alone.block = BlockOf(PlanMount(WheelRequest(group, entry.kit_local, MountOption::TentOnly), params));
                alone.no_fire = false;
                alone.fire_kept = false;
                alone.firewood_needed = 0;
                alone.firewood_carried = 0;
                slices.push_back(alone);
            }
        }
        // D327: a campfire from firewood, no kit - offered while campfires
        // are on. D348: only with the build cost carried by the group.
        int carried = 0;
        for (const auto& held : group.firewood) {
            carried += (std::max)(0, held.count);
        }
        if (CampfireBuildFirewood(params) > 0 && carried >= CampfireBuildFirewood(params)) {
            WheelSlice fire;
            fire.option = MountOption::FirewoodFire;
            fire.count = carried;
            std::vector<int> seen;
            for (const auto& held : group.firewood) {
                if (held.count > 0 && std::find(seen.begin(), seen.end(), held.holder) == seen.end()) {
                    seen.push_back(held.holder);
                }
                fire.player_has = fire.player_has || (held.holder == 0 && held.count > 0);
            }
            fire.holders = static_cast<int>(seen.size());
            const MountPlan plan = PlanMount(WheelRequest(group, 0, MountOption::FirewoodFire), params);
            fire.block = BlockOf(plan);
            fire.firewood_needed = plan.firewood_needed;
            fire.firewood_carried = plan.firewood_carried;
            slices.push_back(fire);
        }
        return slices;
    }

    CampfireKitRefund RefundCampfireKits(int kits)
    {
        CampfireKitRefund out;
        if (kits > 0) {
            out.firewood = kits;       // the recipe: one firewood
            out.leather_strips = kits; // and one leather strip per kit
        }
        return out;
    }

    std::string WheelReason(const WheelSlice& slice)
    {
        const auto wood = [](int n) {
            return std::to_string(n) + " 根木柴";
        };
        switch (slice.block) {
        case WheelBlock::Interior:
            return "不能在室内扎营";
        case WheelBlock::AlreadyCamped:
            return "此处已扎营";
        case WheelBlock::Firewood:
            return "需要 " + wood(slice.firewood_needed) + "（现有 " + std::to_string(slice.firewood_carried) + " 根）";
        case WheelBlock::FiresOff:
            return "篝火已关闭";
        case WheelBlock::NeedsFire:
            return "需要附近的篝火";
        case WheelBlock::NeedsTent:
            return "需要附近已搭好的帐篷";
        case WheelBlock::StationLimit:
            return slice.station_limit > 0 ? "附近帐篷已放不下工作台" : "简易帐篷放不下工作台"; // D351
        case WheelBlock::StationNotInTent:
            return "小帐篷放不下这台工作台"; // D351
        case WheelBlock::None:
            break;
        }
        if (slice.option == MountOption::TentOnly) {
            return "仅帐篷：无火、无工作台"; // D328
        }
        if (slice.option == MountOption::FirewoodFire) {
            return "需 " + wood(slice.firewood_needed) + " 搭建，建成时为未点燃"; // D327
        }
        if (slice.fire_kept) {
            return "使用你附近的篝火"; // D328
        }
        if (slice.no_fire && slice.firewood_needed > 0) {
            return "没有火：需要 " + wood(slice.firewood_needed);
        }
        if (slice.stations_left_out > 0) {
            // D351: the kits this tent has no room for stay in the pack.
            return slice.station_limit <= 0 ? std::string("这顶帐篷放不下工作台")
                                            : "还能放 " + std::to_string(slice.station_limit) + " 个工作台";
        }
        return {};
    }

    const char* ToString(WheelPower power)
    {
        switch (power) {
        case WheelPower::PackUp: return "pack_up";
        case WheelPower::ReadElements: return "read_elements";
        case WheelPower::SurvivalSkill: return "survival_skill";
        case WheelPower::CampingSkill: return "camping_skill";
        }
        return "?";
    }

    const char* WheelPowerLabel(WheelPower power)
    {
        switch (power) {
        case WheelPower::PackUp: return "收起营地";
        case WheelPower::ReadElements: return "解读元素";
        case WheelPower::SurvivalSkill: return "生存技能";
        case WheelPower::CampingSkill: return "露营技能";
        }
        return "";
    }

    WheelPower WheelPowerOf(int place)
    {
        constexpr WheelPower kRing[kWheelPowers] = { WheelPower::PackUp, WheelPower::ReadElements, WheelPower::SurvivalSkill,
            WheelPower::CampingSkill };
        const int p = ((place % kWheelPowers) + kWheelPowers) % kWheelPowers;
        return kRing[p];
    }

    int WheelPowerAt(float dx, float dy, float inner_radius, float outer_radius)
    {
        return WheelSliceAt(dx, dy, kWheelPowers, inner_radius, outer_radius);
    }

    float WheelSliceAngle(int index, int slices)
    {
        if (slices <= 0) {
            return 0.0f;
        }
        const float step = 2.0f * std::numbers::pi_v<float> / static_cast<float>(slices);
        return step * static_cast<float>(index);
    }

    int WheelSliceAt(float dx, float dy, int slices, float inner_radius, float outer_radius)
    {
        if (slices <= 0 || !std::isfinite(dx) || !std::isfinite(dy)) {
            return -1;
        }
        const float r = std::sqrt(dx * dx + dy * dy);
        if (r < inner_radius || r > outer_radius) {
            return -1;
        }
        if (slices == 1) {
            return 0;
        }
        constexpr float kTwoPi = 2.0f * std::numbers::pi_v<float>;
        // From the top, clockwise, with y down on screen.
        float a = std::atan2(dx, -dy);
        if (a < 0.0f) {
            a += kTwoPi;
        }
        const float step = kTwoPi / static_cast<float>(slices);
        const int index = static_cast<int>(std::floor((a + step * 0.5f) / step)) % slices;
        return index;
    }
}