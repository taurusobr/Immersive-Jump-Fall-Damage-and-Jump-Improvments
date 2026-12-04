#include <SKSE/SKSE.h>
#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <random>
#include <string>
#include <unordered_map>

using AnimEvent = RE::BSAnimationGraphEvent;
using HitEvent = RE::TESHitEvent;
using LoadEvent = RE::TESObjectLoadedEvent;                  
using AnimSink = RE::BSTEventSink<AnimEvent>;
using HitSink = RE::BSTEventSink<HitEvent>;
using LoadSink = RE::BSTEventSink<LoadEvent>;
using AnimSource = RE::BSTEventSource<AnimEvent>;
using HitSource = RE::BSTEventSource<HitEvent>;
using LoadSource = RE::BSTEventSource<LoadEvent>;

namespace Config {
    // 1. Прыжки и стамина
    inline float kBaseJumpHeight = 76.0f;
    inline float kBaseStamina = 100.0f;
    inline float kHeightPer100Stamina = 35.0f;
    inline float kMaxJumpHeight = 250.0f;
    inline float kBaseStaminaCost = 8.0f;
    inline float kWeightStaminaPenalty = 0.15f;

    // 2. Штраф за заполненность инвентаря в %
    inline float kCarryWeightHeightPenaltyMax = 25.0f;
    inline float kCarryWeightStaminaMultMax = 0.50f;

    // 3. Штраф за баннихоп
    inline float kBunnyhopWindowSec = 1.8f;
    inline float kBunnyhopStaminaMult = 1.5f;
    inline float kBunnyhopHeightMult = 0.8f;

    // 4. Вес брони (4 слота), рук и влияние навыков доспехов
    inline float kArmorWeightPenalty = 0.45f;        
    inline float kWeaponWeightPenalty = 0.65f;
    inline float kOccupiedHandPenalty = 6.0f;
    inline float kFreeHandsBonus = 10.0f;
    inline float kLightArmorSkillReductionMax = 0.60f;
    inline float kHeavyArmorSkillReductionMax = 0.45f;

    // 5. Спринт и расход стамины от доспехов
    inline float kSprintGearStaminaDrainPerKg = 0.12f;

    // 6. Перегруз и урон от падения по классам одежды
    inline float kOverEncumberedDrainPerSec = 12.0f;
    inline float kBaseFallHeightMin = 600.0f;
    inline float kClothingFallMult = 0.07f;
    inline float kLightArmorFallMult = 0.10f;
    inline float kHeavyArmorFallMult = 0.16f;
    inline float kOverEncumberedFallHeightMin = 65.0f;
    inline float kOverEncumberedFallHeightMult = 0.35f;

    // 7. Спотыкание, падение, скорость подъема и ИИ прыжков NPC
    inline float kStumbleBaseChancePerSec = 0.18f;
    inline float kStumbleCooldownSec = 3.5f;
    inline float kKnockdownCooldownSec = 4.0f;
    inline float kKnockdownGetUpDelaySec = 0.15f;
    inline float kKnockdownMaxSlideDist = 90.0f;
    inline float kNpcRestCooldownSec = 4.5f;

    void LoadOrCreateINI() {
        const std::filesystem::path iniPath = "Data/SKSE/Plugins/ImmersiveJump.ini";

        if (!std::filesystem::exists(iniPath)) {
            std::filesystem::create_directories(iniPath.parent_path());
            std::ofstream out(iniPath);
            if (out.is_open()) {
                out << "; Настройки мода Immersive Jump & Fall Damage\n\n";
                out << "[Jump]\n";
                out << "fBaseJumpHeight = " << kBaseJumpHeight << "\n";
                out << "fBaseStamina = " << kBaseStamina << "\n";
                out << "fHeightPer100Stamina = " << kHeightPer100Stamina << "\n";
                out << "fMaxJumpHeight = " << kMaxJumpHeight << "\n";
                out << "fBaseStaminaCost = " << kBaseStaminaCost << "\n";
                out << "fWeightStaminaPenalty = " << kWeightStaminaPenalty << "\n\n";

                out << "[InventoryLoad]\n";
                out << "fCarryWeightHeightPenaltyMax = " << kCarryWeightHeightPenaltyMax << "\n";
                out << "fCarryWeightStaminaMultMax = " << kCarryWeightStaminaMultMax << "\n\n";

                out << "[Bunnyhop]\n";
                out << "fBunnyhopWindowSec = " << kBunnyhopWindowSec << "\n";
                out << "fBunnyhopStaminaMult = " << kBunnyhopStaminaMult << "\n";
                out << "fBunnyhopHeightMult = " << kBunnyhopHeightMult << "\n\n";

                out << "[EquipmentAndSkills]\n";
                out << "fArmorWeightPenalty = " << kArmorWeightPenalty << "\n";
                out << "fWeaponWeightPenalty = " << kWeaponWeightPenalty << "\n";
                out << "fOccupiedHandPenalty = " << kOccupiedHandPenalty << "\n";
                out << "fFreeHandsBonus = " << kFreeHandsBonus << "\n";
                out << "fLightArmorSkillReductionMax = " << kLightArmorSkillReductionMax << "\n";
                out << "fHeavyArmorSkillReductionMax = " << kHeavyArmorSkillReductionMax << "\n";
                out << "fSprintGearStaminaDrainPerKg = " << kSprintGearStaminaDrainPerKg << "\n\n";

                out << "[OverEncumberedAndFall]\n";
                out << "fOverEncumberedDrainPerSec = " << kOverEncumberedDrainPerSec << "\n";
                out << "fBaseFallHeightMin = " << kBaseFallHeightMin << "\n";
                out << "fClothingFallMult = " << kClothingFallMult << "\n";
                out << "fLightArmorFallMult = " << kLightArmorFallMult << "\n";
                out << "fHeavyArmorFallMult = " << kHeavyArmorFallMult << "\n";
                out << "fOverEncumberedFallHeightMin = " << kOverEncumberedFallHeightMin << "\n";
                out << "fOverEncumberedFallHeightMult = " << kOverEncumberedFallHeightMult << "\n\n";

                out << "[ExhaustionAndBalance]\n";
                out << "fStumbleBaseChancePerSec = " << kStumbleBaseChancePerSec << "\n";
                out << "fStumbleCooldownSec = " << kStumbleCooldownSec << "\n";
                out << "fKnockdownCooldownSec = " << kKnockdownCooldownSec << "\n";
                out << "fKnockdownGetUpDelaySec = " << kKnockdownGetUpDelaySec << "\n";
                out << "fKnockdownMaxSlideDist = " << kKnockdownMaxSlideDist << "\n";
                out << "fNpcRestCooldownSec = " << kNpcRestCooldownSec << "\n";
            }
            return;
        }

        std::ifstream in(iniPath);
        std::string line;
        while (std::getline(in, line)) {
            if (line.empty() || line[0] == ';' || line[0] == '#' || line[0] == '[') continue;
            auto eqPos = line.find('=');
            if (eqPos == std::string::npos) continue;

            std::string key = line.substr(0, eqPos);
            std::string valStr = line.substr(eqPos + 1);
            key.erase(0, key.find_first_not_of(" \t\r\n"));
            key.erase(key.find_last_not_of(" \t\r\n") + 1);
            valStr.erase(0, valStr.find_first_not_of(" \t\r\n"));
            valStr.erase(valStr.find_last_not_of(" \t\r\n") + 1);

            try {
                float val = std::stof(valStr);
                if (key == "fBaseJumpHeight") kBaseJumpHeight = val;
                else if (key == "fBaseStamina") kBaseStamina = val;
                else if (key == "fHeightPer100Stamina") kHeightPer100Stamina = val;
                else if (key == "fMaxJumpHeight") kMaxJumpHeight = val;
                else if (key == "fBaseStaminaCost") kBaseStaminaCost = val;
                else if (key == "fWeightStaminaPenalty") kWeightStaminaPenalty = val;
                else if (key == "fCarryWeightHeightPenaltyMax") kCarryWeightHeightPenaltyMax = val;
                else if (key == "fCarryWeightStaminaMultMax") kCarryWeightStaminaMultMax = val;
                else if (key == "fBunnyhopWindowSec") kBunnyhopWindowSec = val;
                else if (key == "fBunnyhopStaminaMult") kBunnyhopStaminaMult = val;
                else if (key == "fBunnyhopHeightMult") kBunnyhopHeightMult = val;
                else if (key == "fArmorWeightPenalty") kArmorWeightPenalty = val;
                else if (key == "fWeaponWeightPenalty") kWeaponWeightPenalty = val;
                else if (key == "fOccupiedHandPenalty") kOccupiedHandPenalty = val;
                else if (key == "fFreeHandsBonus") kFreeHandsBonus = val;
                else if (key == "fLightArmorSkillReductionMax") kLightArmorSkillReductionMax = val;
                else if (key == "fHeavyArmorSkillReductionMax") kHeavyArmorSkillReductionMax = val;
                else if (key == "fSprintGearStaminaDrainPerKg") kSprintGearStaminaDrainPerKg = val;
                else if (key == "fOverEncumberedDrainPerSec") kOverEncumberedDrainPerSec = val;
                else if (key == "fBaseFallHeightMin") kBaseFallHeightMin = val;
                else if (key == "fClothingFallMult") kClothingFallMult = val;
                else if (key == "fLightArmorFallMult") kLightArmorFallMult = val;
                else if (key == "fHeavyArmorFallMult") kHeavyArmorFallMult = val;
                else if (key == "fOverEncumberedFallHeightMin") kOverEncumberedFallHeightMin = val;
                else if (key == "fOverEncumberedFallHeightMult") kOverEncumberedFallHeightMult = val;
                else if (key == "fStumbleBaseChancePerSec") kStumbleBaseChancePerSec = val;
                else if (key == "fStumbleCooldownSec") kStumbleCooldownSec = val;
                else if (key == "fKnockdownCooldownSec") kKnockdownCooldownSec = val;
                else if (key == "fKnockdownGetUpDelaySec") kKnockdownGetUpDelaySec = val;
                else if (key == "fKnockdownMaxSlideDist") kKnockdownMaxSlideDist = val;
                else if (key == "fNpcRestCooldownSec") kNpcRestCooldownSec = val;
            } catch (...) {
            }
        }
    }
}

struct ArmorProfile {
    float rawLightWeight = 0.0f;
    float rawHeavyWeight = 0.0f;
    float effectiveWeight = 0.0f;
    bool hasHeavy = false;
    bool hasLight = false;
};

struct KnockdownAnchor {
    float timer;
    RE::NiPoint3 startPos;
    RE::NiPoint3 impulseDir;
};

inline float g_NormalPlayerFallHeight = 600.0f;
inline std::unordered_map<RE::FormID, float> g_ActorCooldowns;
inline std::unordered_map<RE::FormID, float> g_BunnyhopTimers;
inline std::unordered_map<RE::FormID, KnockdownAnchor> g_GetUpAnchors;
inline std::unordered_map<RE::FormID, float> g_GettingUpTimers;
inline std::unordered_map<RE::FormID, float> g_NpcJumpCooldowns;

float GetRandom01() {
    static thread_local std::mt19937 gen(std::random_device{}());
    static thread_local std::uniform_real_distribution<float> dist(0.0f, 1.0f);
return dist(gen);
}
bool IsActorGodMode(RE::Actor* a_actor) {
if (!a_actor || !a_actor->IsPlayerRef()) return false;
auto* player = RE::PlayerCharacter::GetSingleton();
return player && player->IsGodMode();
}
bool IsHumanoidActor(RE::Actor* a_actor) {
if (!a_actor) return false;
if (a_actor->IsPlayerRef()) return true;
auto* form = RE::TESForm::LookupByID(0x00013794);
auto* actorTypeNPC = form ? form->As<RE::BGSKeyword>() : nullptr;
return actorTypeNPC && a_actor->HasKeyword(actorTypeNPC);
}
float GetInventoryFillRatio(RE::Actor* a_actor) {
if (!a_actor) return 0.0f;
auto* av = a_actor->AsActorValueOwner();
if (!av) return 0.0f;
float maxCarry = av->GetActorValue(RE::ActorValue::kCarryWeight);
if (maxCarry <= 0.0f) return 0.0f;
return std::clamp(av->GetActorValue(RE::ActorValue::kInventoryWeight) / maxCarry, 0.0f, 1.0f);
}
ArmorProfile GetMainArmorProfile(RE::Actor* a_actor) {
using Slot = RE::BGSBipedObjectForm::BipedObjectSlot;
constexpr std::uint32_t kTargetSlots = static_cast<std::uint32_t>(Slot::kHead) | static_cast<std::uint32_t>(Slot::kHair) | static_cast<std::uint32_t>(Slot::kBody) | static_cast<std::uint32_t>(Slot::kHands) | static_cast<std::uint32_t>(Slot::kFeet);
ArmorProfile profile;
auto inv = a_actor->GetInventory([](RE::TESBoundObject& a_obj) {
return a_obj.IsArmor();
});
for (const auto& [item, data] : inv) {
const auto& [count, entry] = data;
if (count > 0 && entry && entry->IsWorn()) {
if (auto* biped = item->As<RE::BGSBipedObjectForm>()) {
const auto mask = static_cast<std::uint32_t>(biped->GetSlotMask()); if ((mask & kTargetSlots) != 0 && (mask & static_cast<std::uint32_t>(Slot::kShield)) == 0) {
auto* wf = item->As<RE::TESWeightForm>(); float w = wf ? wf->weight : 0.0f;
if (biped->IsHeavyArmor()) {
profile.rawHeavyWeight += w;
profile.hasHeavy = true;
} else if (biped->IsLightArmor()) {
profile.rawLightWeight += w;
profile.hasLight = true;
}
}
}
}
}
float lightSkill = 15.0f;
float heavySkill = 15.0f;
if (auto* av = a_actor->AsActorValueOwner()) {
lightSkill = std::clamp(av->GetActorValue(RE::ActorValue::kLightArmor), 0.0f, 100.0f);
heavySkill = std::clamp(av->GetActorValue(RE::ActorValue::kHeavyArmor), 0.0f, 100.0f);
}
float lightMult = 1.0f - ((lightSkill / 100.0f) * Config::kLightArmorSkillReductionMax);
float heavyMult = 1.0f - ((heavySkill / 100.0f) * Config::kHeavyArmorSkillReductionMax);
profile.effectiveWeight = (profile.rawLightWeight * lightMult) + (profile.rawHeavyWeight * heavyMult);
return profile;
}
void GetHandsEquipmentInfo(RE::Actor* a_actor, float& outWeight, int& outOccupiedHands) {
outWeight = 0.0f;
outOccupiedHands = 0;
RE::TESForm* rightHand = a_actor->GetEquippedObject(false);
RE::TESForm* leftHand = a_actor->GetEquippedObject(true);
if (rightHand) {
outOccupiedHands++;
if (auto* weightForm = rightHand->As<RE::TESWeightForm>()) {
outWeight += weightForm->weight;
}
}
if (leftHand) {
outOccupiedHands++;
if (leftHand != rightHand) {
if (auto* weightForm = leftHand->As<RE::TESWeightForm>()) {
outWeight += weightForm->weight;
}
}
}
}
// Влияние оружия/лука/щита в руках на равновесие (учитывает вес оружия и навык владения, включая Marksman/kArchery из Ordinator)
float GetHandsBalanceModifier(RE::Actor* a_actor) {
auto* av = a_actor->AsActorValueOwner();
if (!av) return 0.0f;
RE::TESForm* rightHand = a_actor->GetEquippedObject(false);
RE::TESForm* leftHand = a_actor->GetEquippedObject(true);
if (!rightHand && !leftHand) {
return -0.08f; // Пустые руки — отличный баланс
}
float totalMod = 0.0f;
auto evalWeapon = [&](RE::TESObjectWEAP* weap) {
if (!weap) return;
float w = weap->weight;
if (weap->IsBow()) {
// Лук (Marksman / kArchery): легкий и маневренный, навык стрельбы дополнительно улучшает баланс
float marksman = std::clamp(av->GetActorValue(RE::ActorValue::kArchery), 0.0f, 100.0f);
totalMod += -0.05f + (w * 0.002f) - (marksman / 100.0f) * 0.08f;
} else if (weap->IsCrossbow()) {
// Арбалет тяжелее лука
float marksman = std::clamp(av->GetActorValue(RE::ActorValue::kArchery), 0.0f, 100.0f);
totalMod += 0.04f + (w * 0.004f) - (marksman / 100.0f) * 0.10f;
} else if (weap->IsTwoHandedAxe() || weap->IsTwoHandedSword()) {
// Тяжелое двуручное оружие: высокий шанс потерять равновесие при усталости, снижается навыком Двуручного оружия
float twoHanded = std::clamp(av->GetActorValue(RE::ActorValue::kTwoHanded), 0.0f, 100.0f);
float basePenalty = 0.10f + (w * 0.006f);
totalMod += basePenalty * (1.0f - (twoHanded / 100.0f) * 0.85f) - (twoHanded / 100.0f) * 0.05f;
} else if (weap->IsWeapon()) {
// Одноручное оружие: легкое дает меньше штрафа, тяжелая булава — больше; снижается навыком Одноручного оружия
float oneHanded = std::clamp(av->GetActorValue(RE::ActorValue::kOneHanded), 0.0f, 100.0f);
float basePenalty = (w * 0.005f) - 0.03f; // Для легкого кинжала (2 кг) сразу отрицательный (бонус!)
totalMod += basePenalty * (1.0f - (oneHanded / 100.0f) * 0.80f) - (oneHanded / 100.0f) * 0.05f;
}
};
if (rightHand) {
if (auto* weap = rightHand->As<RE::TESObjectWEAP>()) {
evalWeapon(weap);
}
}
if (leftHand && leftHand != rightHand) {
if (auto* weap = leftHand->As<RE::TESObjectWEAP>()) {
evalWeapon(weap);
} else if (auto* armor = leftHand->As<RE::TESObjectARMO>()) {
// Щит в левой руке: тяжелый щит сбивает инерцию у новичка, но навык Блокирования превращает его в опору
float blockSkill = std::clamp(av->GetActorValue(RE::ActorValue::kBlock), 0.0f, 100.0f);
auto* wf = armor->As<RE::TESWeightForm>(); float w = wf ? wf->weight : 0.0f;
totalMod += (w * 0.005f) * (1.0f - (blockSkill / 100.0f) * 0.90f) - (blockSkill / 100.0f) * 0.06f;
}
}
return std::clamp(totalMod, -0.20f, 0.30f);
}
float GetTargetBalanceSkill(RE::Actor* a_actor, const ArmorProfile& a_profile) {
auto* av = a_actor->AsActorValueOwner();
if (!av) return 15.0f;
if (a_profile.hasHeavy) return av->GetActorValue(RE::ActorValue::kHeavyArmor);
if (a_profile.hasLight) return av->GetActorValue(RE::ActorValue::kLightArmor);
return std::max(av->GetActorValue(RE::ActorValue::kLightArmor), av->GetActorValue(RE::ActorValue::kHeavyArmor));
}
float GetUpSpeedMultiplier(RE::Actor* a_actor) {
ArmorProfile prof = GetMainArmorProfile(a_actor);
auto* av = a_actor->AsActorValueOwner();
if (prof.hasHeavy) {
float skill = av ? std::clamp(av->GetActorValue(RE::ActorValue::kHeavyArmor), 0.0f, 100.0f) : 15.0f;
return 0.60f + (skill / 100.0f) * 0.25f;
}
if (prof.hasLight) {
float skill = av ? std::clamp(av->GetActorValue(RE::ActorValue::kLightArmor), 0.0f, 100.0f) : 15.0f;
return 0.85f + (skill / 100.0f) * 0.15f;
}
return 1.10f;
}
void KnockdownDirectional(RE::Actor* a_target, RE::Actor* a_sourceActor, const RE::NiPoint3& a_dir, float a_pushForce = 0.8f) {
if (!a_target || a_target->IsDead()) return;
if (auto* vm = RE::BSScript::Internal::VirtualMachine::GetSingleton()) {
auto policy = vm->GetObjectHandlePolicy();
if (policy) {
auto handle = policy->GetHandleForObject(RE::Actor::FORMTYPE, a_target);
if (handle != policy->EmptyHandle()) {
RE::BSTSmartPointer<RE::BSScript::Object> obj;
if (vm->FindBoundObject(handle, "Actor", obj)) {
RE::NiPoint3 startPos = a_target->GetPosition();
RE::Actor* pusher = a_sourceActor ? a_sourceActor : a_target;
float force = a_sourceActor ? a_pushForce : 0.0f;
auto args = RE::MakeFunctionArguments(std::move(a_target), std::move(force));
RE::BSTSmartPointer<RE::BSScript::IStackCallbackFunctor> callback;
auto pusherHandle = policy->GetHandleForObject(RE::Actor::FORMTYPE, pusher);
RE::BSTSmartPointer<RE::BSScript::Object> pusherObj;
if (pusherHandle != policy->EmptyHandle() && vm->FindBoundObject(pusherHandle, "Actor", pusherObj)) {
vm->DispatchMethodCall(pusherObj, "PushActorAway", args, callback);
} else {
vm->DispatchMethodCall(obj, "PushActorAway", args, callback);
}
g_GetUpAnchors[a_target->GetFormID()] = { Config::kKnockdownGetUpDelaySec, startPos, a_dir };
}
}
}
}
}
void UpdateActorTimersAndExhaustion(RE::Actor* a_actor, float a_delta) {
if (!a_actor || a_actor->IsDead()) return;
auto formID = a_actor->GetFormID();
if (g_ActorCooldowns[formID] > 0.0f) g_ActorCooldowns[formID] -= a_delta;
if (g_BunnyhopTimers[formID] > 0.0f) g_BunnyhopTimers[formID] -= a_delta;
if (g_NpcJumpCooldowns[formID] > 0.0f) g_NpcJumpCooldowns[formID] -= a_delta;
auto anchorIt = g_GetUpAnchors.find(formID);
if (anchorIt != g_GetUpAnchors.end()) {
anchorIt->second.timer -= a_delta;
RE::NiPoint3 currentPos = a_actor->GetPosition();
RE::NiPoint3 offset = currentPos - anchorIt->second.startPos;
float dist = offset.Length();
if (dist > Config::kKnockdownMaxSlideDist && dist > 0.001f) {
RE::NiPoint3 clampedPos = anchorIt->second.startPos + (offset / dist) * Config::kKnockdownMaxSlideDist;
clampedPos.z = currentPos.z;
a_actor->SetPosition(clampedPos, true);
}
if (anchorIt->second.timer <= 0.0f) {
if (a_actor->IsInRagdollState()) {
a_actor->AsActorState()->actorState1.knockState = RE::KNOCK_STATE_ENUM::kGetUp;
float getUpSpeed = GetUpSpeedMultiplier(a_actor);
a_actor->SetGraphVariableFloat("SpeedSampled", getUpSpeed);
g_GettingUpTimers[formID] = 1.6f;
}
g_GetUpAnchors.erase(anchorIt);
}
}
auto getUpIt = g_GettingUpTimers.find(formID);
if (getUpIt != g_GettingUpTimers.end()) {
getUpIt->second -= a_delta;
if (getUpIt->second <= 0.0f && !a_actor->IsInRagdollState()) {
a_actor->SetGraphVariableFloat("SpeedSampled", 1.0f);
g_GettingUpTimers.erase(getUpIt);
}
}
if (a_actor->IsOnMount() || a_actor->AsActorState()->IsSwimming() || IsActorGodMode(a_actor)) {
return;
}
auto* avOwner = a_actor->AsActorValueOwner();
auto* state = a_actor->AsActorState();
if (!avOwner || !state) return;
if (state->IsSprinting() && a_actor->IsMoving()) {
ArmorProfile prof = GetMainArmorProfile(a_actor);
float handsW = 0.0f;
int occHands = 0;
GetHandsEquipmentInfo(a_actor, handsW, occHands);
float totalEffWeight = prof.effectiveWeight + handsW;
if (totalEffWeight > 0.0f) {
float extraDrain = totalEffWeight * Config::kSprintGearStaminaDrainPerKg * a_delta;
avOwner->RestoreActorValue(RE::ACTOR_VALUE_MODIFIER::kDamage, RE::ActorValue::kStamina, -extraDrain);
}
}
float currentStamina = avOwner->GetActorValue(RE::ActorValue::kStamina);
bool isRunningOrSprinting = a_actor->IsRunning() || state->IsSprinting();
// Спотыкание при беге на нулевой стамине (учитывает и броню, и тяжесть/тип оружия в руках)
if (currentStamina <= 1.0f && isRunningOrSprinting && a_actor->IsMoving()) {
if (g_ActorCooldowns[formID] <= 0.0f) {
ArmorProfile prof = GetMainArmorProfile(a_actor);
float balanceSkill = GetTargetBalanceSkill(a_actor, prof);
float armorPenaltyMult = prof.hasHeavy ? 1.35f : (prof.hasLight ? 1.0f : 0.65f);
float skillFactor = std::clamp(1.0f - (balanceSkill / 150.0f), 0.30f, 1.0f);
float weaponMult = std::clamp(1.0f + GetHandsBalanceModifier(a_actor) * 1.5f, 0.65f, 1.45f);
float chanceThisFrame = Config::kStumbleBaseChancePerSec * armorPenaltyMult * skillFactor * weaponMult * a_delta;
if (GetRandom01() < chanceThisFrame) {
a_actor->SetGraphVariableFloat("staggerDirection", 0.0f);
a_actor->SetGraphVariableFloat("staggerMagnitude", 0.6f);
a_actor->NotifyAnimationGraph("staggerStart");
g_ActorCooldowns[formID] = Config::kStumbleCooldownSec;
}
}
}
}
struct PlayerUpdateHook {
static void Update(RE::PlayerCharacter* a_this, float a_delta) {
func(a_this, a_delta);
if (!a_this || a_this->IsDead() || a_this->IsGodMode()) {
return;
}
bool overEncumbered = a_this->IsOverEncumbered();
if (auto* controls = RE::PlayerControls::GetSingleton()) {
if (controls->jumpHandler) {
bool allowJump = !overEncumbered;
if (controls->jumpHandler->IsInputEventHandlingEnabled() != allowJump) {
controls->jumpHandler->SetInputEventHandlingEnabled(allowJump);
}
}
}
if (auto* gmst = RE::GameSettingCollection::GetSingleton()) {
auto* fallHeightMin = gmst->GetSetting("fJumpFallHeightMin");
auto* fallHeightMult = gmst->GetSetting("fJumpFallHeightMult");
if (fallHeightMin && fallHeightMult) {
if (overEncumbered) {
fallHeightMin->data.f = Config::kOverEncumberedFallHeightMin;
fallHeightMult->data.f = Config::kOverEncumberedFallHeightMult;
} else {
fallHeightMin->data.f = g_NormalPlayerFallHeight;
ArmorProfile prof = GetMainArmorProfile(a_this);
if (prof.hasHeavy) {
fallHeightMult->data.f = Config::kHeavyArmorFallMult;
} else if (prof.hasLight) {
fallHeightMult->data.f = Config::kLightArmorFallMult;
} else {
fallHeightMult->data.f = Config::kClothingFallMult;
}
}
}
}
if (overEncumbered && !a_this->IsOnMount() && !a_this->AsActorState()->IsSwimming()) {
if (auto* avOwner = a_this->AsActorValueOwner()) {
float currentStamina = avOwner->GetActorValue(RE::ActorValue::kStamina);
if (a_this->IsMoving()) {
if (currentStamina > 0.0f) {
float drain = Config::kOverEncumberedDrainPerSec * a_delta;
avOwner->RestoreActorValue(RE::ACTOR_VALUE_MODIFIER::kDamage, RE::ActorValue::kStamina, -drain);
} else {
a_this->AsActorState()->actorState1.running = 0;
}
}
}
}
UpdateActorTimersAndExhaustion(a_this, a_delta);
}
static inline REL::Relocation<decltype(Update)> func;
static void Install() {
REL::Relocation<std::uintptr_t> vtbl{ RE::VTABLE_PlayerCharacter[0] };
func = vtbl.write_vfunc(0xAD, Update);
}
};
struct CharacterUpdateHook {
static void Update(RE::Character* a_this, float a_delta) {
func(a_this, a_delta);
if (a_this && !a_this->IsPlayerRef() && IsHumanoidActor(a_this)) {
UpdateActorTimersAndExhaustion(a_this, a_delta);
}
}
static inline REL::Relocation<decltype(Update)> func;
static void Install() {
REL::Relocation<std::uintptr_t> vtbl{ RE::VTABLE_Character[0] };
func = vtbl.write_vfunc(0xAD, Update);
}
};
class CombatHitEventHandler : public HitSink {
public:
static CombatHitEventHandler* GetSingleton() {
static CombatHitEventHandler singleton;
return &singleton;
}
RE::BSEventNotifyControl ProcessEvent(const HitEvent* a_event, HitSource*) override {
if (!a_event || !a_event->target || !a_event->cause) {
return RE::BSEventNotifyControl::kContinue;
}
auto* target = a_event->target->As<RE::Actor>();
auto* attacker = a_event->cause->As<RE::Actor>();
if (!target || !attacker || !IsHumanoidActor(target)) {
return RE::BSEventNotifyControl::kContinue;
}
if (target->IsDead() || target->IsOnMount() || IsActorGodMode(target)) {
return RE::BSEventNotifyControl::kContinue;
}
auto* targetAV = target->AsActorValueOwner();
auto* attackerAV = attacker->AsActorValueOwner();
if (!targetAV || !attackerAV) {
return RE::BSEventNotifyControl::kContinue;
}
float targetStamina = targetAV->GetActorValue(RE::ActorValue::kStamina);
if (targetStamina > 2.0f) {
return RE::BSEventNotifyControl::kContinue;
}
bool isBlocked = a_event->flags.any(HitEvent::Flag::kHitBlocked);
bool isBash = a_event->flags.any(HitEvent::Flag::kBashAttack);
bool isPowerAttack = a_event->flags.any(HitEvent::Flag::kPowerAttack);
float forceScore = 0.0f;
float pushImpulse = 0.8f;
if (isBash) {
float shieldWeight = 5.0f;
if (auto* leftObj = attacker->GetEquippedObject(true)) {
if (auto* wf = leftObj->As<RE::TESWeightForm>()) shieldWeight = wf->weight;
} else if (auto* rightObj = attacker->GetEquippedObject(false)) {
if (auto* wf = rightObj->As<RE::TESWeightForm>()) shieldWeight = wf->weight;
}
float blockSkill = attackerAV->GetActorValue(RE::ActorValue::kBlock);
forceScore = (shieldWeight * 0.025f) + (blockSkill * 0.004f) + 0.25f;
pushImpulse = 1.1f;
} else if (auto* sourceForm = RE::TESForm::LookupByID(a_event->source)) {
if (auto* weapon = sourceForm->As<RE::TESObjectWEAP>()) {
float weaponWeight = weapon->weight;
if (weapon->IsBow() || weapon->IsCrossbow()) {
// Marksman (kArchery) — работает и с ванилью, и с Ordinator
float marksmanSkill = attackerAV->GetActorValue(RE::ActorValue::kArchery);
forceScore = (weaponWeight * 0.018f) + (marksmanSkill * 0.0035f);
if (weapon->IsCrossbow()) forceScore += 0.12f;
pushImpulse = 0.75f;
} else if (weapon->IsWeapon()) {
float meleeSkill = (weapon->IsTwoHandedAxe() || weapon->IsTwoHandedSword())
? attackerAV->GetActorValue(RE::ActorValue::kTwoHanded)
: attackerAV->GetActorValue(RE::ActorValue::kOneHanded);
forceScore = (weaponWeight * 0.025f) + (meleeSkill * 0.004f);
pushImpulse = std::clamp(0.6f + (weaponWeight * 0.02f), 0.6f, 1.3f);
} else {
return RE::BSEventNotifyControl::kContinue;
}
} else if (auto* spell = sourceForm->As<RE::SpellItem>()) {
if (!spell->IsHostile()) {
return RE::BSEventNotifyControl::kContinue;
}
float destSkill = attackerAV->GetActorValue(RE::ActorValue::kDestruction);
forceScore = 0.15f + (destSkill * 0.0035f);
pushImpulse = 0.95f;
} else {
return RE::BSEventNotifyControl::kContinue;
}
}
if (isPowerAttack) {
forceScore += 0.20f;
pushImpulse += 0.25f;
}
if (isBlocked) {
forceScore *= 0.35f;
pushImpulse *= 0.5f;
}
ArmorProfile targetProf = GetMainArmorProfile(target);
float targetBalanceSkill = std::clamp(GetTargetBalanceSkill(target, targetProf), 0.0f, 100.0f);
// Влияние оружия/лука/щита в руках самой цели на ее устойчивость при 0 стамины
float targetWeaponMod = GetHandsBalanceModifier(target);
float armorBalanceMod = 0.0f;
float staggerThresholdMult = 1.55f;
if (targetProf.hasHeavy) {
if (targetBalanceSkill < 35.0f) {
armorBalanceMod = 0.18f;
} else {
armorBalanceMod = -((targetBalanceSkill - 35.0f) / 65.0f) * 0.55f;
staggerThresholdMult = std::max(1.05f, 1.55f - ((targetBalanceSkill - 35.0f) / 65.0f) * 0.50f);
}
} else if (targetProf.hasLight) {
armorBalanceMod = -(targetBalanceSkill / 100.0f) * 0.25f;
} else {
armorBalanceMod = -0.08f;
}
float resistance = targetBalanceSkill * 0.0045f;
float minFloor = (targetProf.hasHeavy && targetBalanceSkill >= 75.0f) ? 0.01f : 0.05f;
float knockdownChance = std::clamp(forceScore + armorBalanceMod + targetWeaponMod - resistance, minFloor, 0.90f);
RE::NiPoint3 dir = target->GetPosition() - attacker->GetPosition();
dir.z = 0.0f;
if (dir.Length() > 0.001f) dir.Unitize();
auto targetID = target->GetFormID();
float roll = GetRandom01();
if (roll < knockdownChance && g_ActorCooldowns[targetID] <= 0.0f) {
KnockdownDirectional(target, attacker, dir, pushImpulse);
g_ActorCooldowns[targetID] = Config::kKnockdownCooldownSec;
} else if (roll < knockdownChance * staggerThresholdMult) {
target->NotifyAnimationGraph("staggerStart");
}
return RE::BSEventNotifyControl::kContinue;
}
};
class JumpEventHandler : public AnimSink {
public:
static JumpEventHandler* GetSingleton() {
static JumpEventHandler singleton;
return &singleton;
}
RE::BSEventNotifyControl ProcessEvent(const AnimEvent* a_event, AnimSource*) override {
if (!a_event || !a_event->holder) {
return RE::BSEventNotifyControl::kContinue;
}
auto* actor = const_cast<RE::TESObjectREFR*>(a_event->holder)->As<RE::Actor>();
if (!actor || !IsHumanoidActor(actor) || actor->IsDead() || actor->IsOnMount()) {
return RE::BSEventNotifyControl::kContinue;
}
if (a_event->tag == "JumpUp") {
HandleActorJump(actor);
} else if (a_event->tag == "JumpDown") {
g_BunnyhopTimers[actor->GetFormID()] = Config::kBunnyhopWindowSec;
HandleActorLanding(actor);
}
return RE::BSEventNotifyControl::kContinue;
}
private:
void HandleActorLanding(RE::Actor* a_actor) {
if (IsActorGodMode(a_actor)) return;
auto* avOwner = a_actor->AsActorValueOwner();
if (!avOwner) return;
float currentStamina = avOwner->GetActorValue(RE::ActorValue::kStamina);
if (currentStamina > 2.0f) return;
auto formID = a_actor->GetFormID();
if (g_ActorCooldowns[formID] > 0.0f) return;
ArmorProfile prof = GetMainArmorProfile(a_actor);
float skill = GetTargetBalanceSkill(a_actor, prof);
float weaponMod = GetHandsBalanceModifier(a_actor);
float failChance = 0.05f;
if (prof.hasHeavy) {
failChance = std::clamp(0.75f - (skill / 100.0f) * 0.60f + weaponMod, 0.10f, 0.85f);
} else if (prof.hasLight) {
failChance = std::clamp(0.25f - (skill / 100.0f) * 0.20f + weaponMod, 0.03f, 0.45f);
} else {
failChance = std::clamp(0.05f + weaponMod, 0.02f, 0.25f);
}
float roll = GetRandom01();
if (roll < failChance) {
float angleZ = a_actor->GetAngleZ();
RE::NiPoint3 forwardDir(std::sin(angleZ), std::cos(angleZ), 0.0f);
if (prof.hasHeavy && skill < 50.0f && GetRandom01() < 0.55f) {
KnockdownDirectional(a_actor, nullptr, forwardDir, 0.0f);
g_ActorCooldowns[formID] = Config::kKnockdownCooldownSec;
} else {
a_actor->SetGraphVariableFloat("staggerDirection", 0.0f);
a_actor->SetGraphVariableFloat("staggerMagnitude", 0.7f);
a_actor->NotifyAnimationGraph("staggerStart");
g_ActorCooldowns[formID] = Config::kStumbleCooldownSec;
}
}
}
void HandleActorJump(RE::Actor* a_actor) {
if (IsActorGodMode(a_actor)) return;
auto* avOwner = a_actor->AsActorValueOwner();
auto* gmst = RE::GameSettingCollection::GetSingleton();
auto* jumpHeightSetting = gmst ? gmst->GetSetting("fJumpHeightMin") : nullptr;
if (!avOwner || !jumpHeightSetting) return;
if (a_actor->IsOverEncumbered()) {
jumpHeightSetting->data.f = 0.0f;
return;
}
auto formID = a_actor->GetFormID();
if (!a_actor->IsPlayerRef() && g_NpcJumpCooldowns[formID] > 0.0f) {
jumpHeightSetting->data.f = 0.0f;
return;
}
bool isBunnyhop = g_BunnyhopTimers[formID] > 0.0f;
float invFillRatio = GetInventoryFillRatio(a_actor);
ArmorProfile armorProf = GetMainArmorProfile(a_actor);
float handsWeight = 0.0f;
int occupiedHands = 0;
GetHandsEquipmentInfo(a_actor, handsWeight, occupiedHands);
float totalEffGearWeight = armorProf.effectiveWeight + handsWeight;
float staminaCost = Config::kBaseStaminaCost + (totalEffGearWeight * Config::kWeightStaminaPenalty);
staminaCost *= (1.0f + (invFillRatio * Config::kCarryWeightStaminaMultMax));
if (isBunnyhop) {
staminaCost *= Config::kBunnyhopStaminaMult;
}
float currentStamina = avOwner->GetActorValue(RE::ActorValue::kStamina);
if (!a_actor->IsPlayerRef() && (currentStamina - staminaCost) <= 2.0f) {
jumpHeightSetting->data.f = 0.0f;
g_NpcJumpCooldowns[formID] = Config::kNpcRestCooldownSec;
return;
}
float targetHeight = Config::kBaseJumpHeight;
if (currentStamina >= staminaCost) {
avOwner->RestoreActorValue(RE::ACTOR_VALUE_MODIFIER::kDamage, RE::ActorValue::kStamina, -staminaCost);
float maxStamina = avOwner->GetPermanentActorValue(RE::ActorValue::kStamina);
float bonusStamina = std::max(0.0f, maxStamina - Config::kBaseStamina);
float heightBonus = (bonusStamina / 100.0f) * Config::kHeightPer100Stamina;
float handsModifier = (occupiedHands == 0)
? Config::kFreeHandsBonus
: -(occupiedHands * Config::kOccupiedHandPenalty);
float weightPenalty = (armorProf.effectiveWeight * Config::kArmorWeightPenalty) +
(handsWeight * Config::kWeaponWeightPenalty);
float carryPenalty = invFillRatio * Config::kCarryWeightHeightPenaltyMax;
targetHeight = Config::kBaseJumpHeight + heightBonus + handsModifier - weightPenalty - carryPenalty;
if (isBunnyhop) {
targetHeight *= Config::kBunnyhopHeightMult;
}
targetHeight = std::clamp(targetHeight, 40.0f, Config::kMaxJumpHeight);
} else {
if (currentStamina > 0.0f) {
avOwner->RestoreActorValue(RE::ACTOR_VALUE_MODIFIER::kDamage, RE::ActorValue::kStamina, -currentStamina);
}
targetHeight = Config::kBaseJumpHeight * 0.65f;
}
jumpHeightSetting->data.f = targetHeight;
if (a_actor->IsPlayerRef()) {
float heightRatio = std::max(1.0f, targetHeight / Config::kBaseJumpHeight);
g_NormalPlayerFallHeight = Config::kBaseFallHeightMin * heightRatio;
}
}
};
class ActorLoadEventHandler : public LoadSink {
public:
static ActorLoadEventHandler* GetSingleton() {
static ActorLoadEventHandler singleton;
return &singleton;
}
RE::BSEventNotifyControl ProcessEvent(const LoadEvent* a_event, LoadSource*) override {
if (!a_event || !a_event->loaded) {
return RE::BSEventNotifyControl::kContinue;
}
auto* form = RE::TESForm::LookupByID(a_event->formID);
auto* actor = form ? form->As<RE::Actor>() : nullptr;
if (actor && IsHumanoidActor(actor)) {
actor->AddAnimationGraphEventSink(JumpEventHandler::GetSingleton());
}
return RE::BSEventNotifyControl::kContinue;
}
};
void MessageHandler(SKSE::MessagingInterface::Message* a_msg) {
if (a_msg->type == SKSE::MessagingInterface::kDataLoaded) {
if (auto* eventSourceHolder = RE::ScriptEventSourceHolder::GetSingleton()) {
eventSourceHolder->AddEventSink(ActorLoadEventHandler::GetSingleton());
eventSourceHolder->AddEventSink(CombatHitEventHandler::GetSingleton());
}
} else if (a_msg->type == SKSE::MessagingInterface::kPostLoadGame ||
a_msg->type == SKSE::MessagingInterface::kNewGame)
{
g_ActorCooldowns.clear();
g_BunnyhopTimers.clear();
g_GetUpAnchors.clear();
g_GettingUpTimers.clear();
g_NpcJumpCooldowns.clear();
if (auto* player = RE::PlayerCharacter::GetSingleton()) {
player->AddAnimationGraphEventSink(JumpEventHandler::GetSingleton());
}
}
}
SKSEPluginInfo(.Version = { 1, 0, 0, 0 }, .Name = "ImmersiveJump", .Author = "taurusobr", .RuntimeCompatibility = SKSE::PluginDeclaration::RuntimeCompatibility::AddressLibrary) SKSEPluginLoad(const SKSE::LoadInterface* a_skse) {
SKSE::Init(a_skse);
Config::LoadOrCreateINI();
g_NormalPlayerFallHeight = Config::kBaseFallHeightMin;
PlayerUpdateHook::Install();
CharacterUpdateHook::Install();
if (auto* messaging = SKSE::GetMessagingInterface()) {
messaging->RegisterListener(MessageHandler);
}
return true;
}
