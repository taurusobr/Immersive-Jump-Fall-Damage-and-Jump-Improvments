#include <algorithm>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <random>
#include <sstream>
#include <string>
#include <unordered_map>

namespace Config {
    // 1. Прыжки и стамина
    inline float kBaseJumpHeight = 76.0f;
    inline float kBaseStamina = 100.0f;
    inline float kHeightPer100Stamina = 35.0f;
    inline float kMaxJumpHeight = 250.0f;
    inline float kBaseStaminaCost = 8.0f;
    inline float kWeightStaminaPenalty = 0.15f;

    // 2. Штраф за заполненность инвентаря в % (от 0% до 100% лимита веса)
    inline float kCarryWeightHeightPenaltyMax = 25.0f;
    inline float kCarryWeightStaminaMultMax = 0.50f;

    // 3. Штраф за баннихоп (частые прыжки подряд)
    inline float kBunnyhopWindowSec = 1.8f;
    inline float kBunnyhopStaminaMult = 1.5f;
    inline float kBunnyhopHeightMult = 0.8f;

    // 4. Вес брони (4 слота) и рук
    inline float kArmorWeightPenalty = 0.45f;
    inline float kWeaponWeightPenalty = 0.65f;
    inline float kOccupiedHandPenalty = 6.0f;
    inline float kFreeHandsBonus = 10.0f;

    // 5. Перегруз, перенапряжение и падение
    inline float kOverEncumberedDrainPerSec = 12.0f;
    inline float kBaseFallHeightMin = 600.0f;
    inline float kBaseFallHeightMult = 0.1f;
    inline float kOverEncumberedFallHeightMin = 65.0f;
    inline float kOverEncumberedFallHeightMult = 0.35f;

    // 6. Спотыкание и потеря равновесия при нулевой стамине
    inline float kStumbleBaseChancePerSec = 0.18f;
    inline float kStumbleCooldownSec = 3.5f;
    inline float kKnockdownCooldownSec = 4.0f;
    inline float kKnockdownGetUpDelaySec = 0.15f;       // Время до начала подъема (150 мс)
    inline float kKnockdownMaxSlideDist = 90.0f;        // Макс. дистанция заваливания в сторону импульса (~1.2 м)

    void LoadOrCreateINI() {
        const std::filesystem::path iniPath = "Data/SKSE/Plugins/ImmersiveJump.ini";

        if (!std::filesystem::exists(iniPath)) {
            std::filesystem::create_directories(iniPath.parent_path());
            std::ofstream out(iniPath);
            if (out.is_open()) {
                out << "; Настройки мода Immersive Jump & Fall Damage\n";
                out << "; После изменения цифр перезапустите игру\n\n";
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

                out << "[Equipment]\n";
                out << "fArmorWeightPenalty = " << kArmorWeightPenalty << "\n";
                out << "fWeaponWeightPenalty = " << kWeaponWeightPenalty << "\n";
                out << "fOccupiedHandPenalty = " << kOccupiedHandPenalty << "\n";
                out << "fFreeHandsBonus = " << kFreeHandsBonus << "\n\n";

                out << "[OverEncumbered]\n";
                out << "fOverEncumberedDrainPerSec = " << kOverEncumberedDrainPerSec << "\n";
                out << "fBaseFallHeightMin = " << kBaseFallHeightMin << "\n";
                out << "fBaseFallHeightMult = " << kBaseFallHeightMult << "\n";
                out << "fOverEncumberedFallHeightMin = " << kOverEncumberedFallHeightMin << "\n";
                out << "fOverEncumberedFallHeightMult = " << kOverEncumberedFallHeightMult << "\n\n";

                out << "[ExhaustionAndBalance]\n";
                out << "fStumbleBaseChancePerSec = " << kStumbleBaseChancePerSec << "\n";
                out << "fStumbleCooldownSec = " << kStumbleCooldownSec << "\n";
                out << "fKnockdownCooldownSec = " << kKnockdownCooldownSec << "\n";
                out << "fKnockdownGetUpDelaySec = " << kKnockdownGetUpDelaySec << "\n";
                out << "fKnockdownMaxSlideDist = " << kKnockdownMaxSlideDist << "\n";
            }
            return;
        }

        std::ifstream in(iniPath);
        std::string line;
        while (std::getline(in, line)) {
            if (line.empty() || line[0] == ';' || line[0] == '#' || line[0] == '[') {
                continue;
            }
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
                else if (key == "fOverEncumberedDrainPerSec") kOverEncumberedDrainPerSec = val;
                else if (key == "fBaseFallHeightMin") kBaseFallHeightMin = val;
                else if (key == "fBaseFallHeightMult") kBaseFallHeightMult = val;
                else if (key == "fOverEncumberedFallHeightMin") kOverEncumberedFallHeightMin = val;
                else if (key == "fOverEncumberedFallHeightMult") kOverEncumberedFallHeightMult = val;
                else if (key == "fStumbleBaseChancePerSec") kStumbleBaseChancePerSec = val;
                else if (key == "fStumbleCooldownSec") kStumbleCooldownSec = val;
                else if (key == "fKnockdownCooldownSec") kKnockdownCooldownSec = val;
                else if (key == "fKnockdownGetUpDelaySec") kKnockdownGetUpDelaySec = val;
                else if (key == "fKnockdownMaxSlideDist") kKnockdownMaxSlideDist = val;
            } catch (...) {
            }
        }
    }
}

struct KnockdownAnchor {
    float timer;
    RE::NiPoint3 startPos;
    RE::NiPoint3 impulseDir; // Направление, куда заваливается тело
};

inline float g_NormalPlayerFallHeight = 600.0f;
inline std::unordered_map<RE::FormID, float> g_ActorCooldowns;
inline std::unordered_map<RE::FormID, float> g_BunnyhopTimers;
inline std::unordered_map<RE::FormID, KnockdownAnchor> g_GetUpAnchors;

float GetRandom01() {
    static thread_local std::mt19937 gen(std::random_device{}());
    static thread_local std::uniform_real_distribution<float> dist(0.0f, 1.0f);
    return dist(gen);
}

bool IsHumanoidActor(RE::Actor* a_actor) {
    if (!a_actor) return false;
    if (a_actor->IsPlayerRef()) return true;

    static auto* actorTypeNPC = RE::TESForm::LookupByID<RE::BGSKeyword>(0x00013794);
    return actorTypeNPC && a_actor->HasKeyword(actorTypeNPC);
}

float GetInventoryFillRatio(RE::Actor* a_actor) {
    if (!a_actor) return 0.0f;
    auto* av = a_actor->AsActorValueOwner();
    if (!av) return 0.0f;

    float maxCarry = av->GetActorValue(RE::ActorValue::kCarryWeight);
    if (maxCarry <= 0.0f) return 0.0f;

    float currentWeight = a_actor->GetWeight();
    return std::clamp(currentWeight / maxCarry, 0.0f, 1.0f);
}

float GetMainArmorWeight(RE::Actor* a_actor) {
    using Slot = RE::BGSBipedObjectForm::BipedObjectSlot;
    constexpr auto kTargetSlots = Slot::kHead | Slot::kHair | Slot::kBody | Slot::kHands | Slot::kFeet;

    float armorWeight = 0.0f;
    auto inv = a_actor->GetInventory([](RE::TESBoundObject& a_obj) {
        return a_obj.IsArmor();
    });

    for (const auto& [item, data] : inv) {
        const auto& [count, entry] = data;
        if (count > 0 && entry && entry->IsWorn()) {
            if (auto* biped = item->As<RE::BGSBipedObjectForm>()) {
                if (biped->HasPartOf(kTargetSlots) && !biped->HasPartOf(Slot::kShield)) {
                    armorWeight += item->GetWeight();
                }
            }
        }
    }
    return armorWeight;
}

void GetHandsEquipmentInfo(RE::Actor* a_actor, float& outWeight, int& outOccupiedHands) {
    outWeight = 0.0f;
    outOccupiedHands = 0;

    RE::TESForm* rightHand = a_actor->GetEquippedObject(false);
    RE::TESForm* leftHand = a_actor->GetEquippedObject(true);

    if (rightHand) {
        outOccupiedHands++;
        if (auto* weightForm = rightHand->As<RE::TESWeightForm>()) {
            outWeight += weightForm->GetWeight();
        }
}
if (leftHand) {
outOccupiedHands++;
if (leftHand != rightHand) {
if (auto* weightForm = leftHand->AsRE::TESWeightForm()) {
outWeight += weightForm->GetWeight();
}
}
}
}
float GetTargetBalanceSkill(RE::Actor* a_actor) {
auto* av = a_actor->AsActorValueOwner();
if (!av) return 15.0f;
float light = av->GetActorValue(RE::ActorValue::kLightArmor);
float heavy = av->GetActorValue(RE::ActorValue::kHeavyArmor);
return std::max(light, heavy);
}
// Направленное сбивание с ног: тело заваливается по вектору импульса на короткую дистанцию и сразу встает
void KnockdownDirectional(RE::Actor* a_target, RE::Actor* a_sourceActor, const RE::NiPoint3& a_dir, float a_pushForce = 0.8f) {
if (!a_target || a_target->IsDead()) return;
if (auto* vm = RE::BSScript::Internal::VirtualMachine::GetSingleton()) {
auto policy = vm->GetObjectHandlePolicy();
if (policy) {
auto handle = policy->GetHandleForObject(RE::Actor::FORMTYPE, a_target);
if (handle != policy->EmptyHandle()) {
RE::BSTSmartPointerRE::BSScript::Object obj;
if (vm->FindBoundObject(handle, "Actor", obj)) {
RE::NiPoint3 startPos = a_target->GetPosition();
// Если атакующий известен — PushActorAway толкнет строго от него в сторону удара
RE::Actor* pusher = a_sourceActor ? a_sourceActor : a_target;
float force = a_sourceActor ? a_pushForce : 0.0f;
auto args = RE::MakeFunctionArguments(std::move(a_target), force);
RE::BSTSmartPointerRE::BSScript::IStackCallbackFunctor callback;
auto pusherHandle = policy->GetHandleForObject(RE::Actor::FORMTYPE, pusher);
RE::BSTSmartPointerRE::BSScript::Object pusherObj;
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
if (g_ActorCooldowns[formID] > 0.0f) {
g_ActorCooldowns[formID] -= a_delta;
}
if (g_BunnyhopTimers[formID] > 0.0f) {
g_BunnyhopTimers[formID] -= a_delta;
}
// Контролируем направленное падение: разрешаем завалиться в сторону импульса, но не дальше MaxSlideDist
auto anchorIt = g_GetUpAnchors.find(formID);
if (anchorIt != g_GetUpAnchors.end()) {
anchorIt->second.timer -= a_delta;
RE::NiPoint3 currentPos = a_actor->GetPosition();
RE::NiPoint3 offset = currentPos - anchorIt->second.startPos;
float dist = offset.Length();
if (dist > Config::kKnockdownMaxSlideDist && dist > 0.001f) {
// Мягко ограничиваем дальность падения, сохраняя направление заваливания
RE::NiPoint3 clampedPos = anchorIt->second.startPos + (offset / dist) * Config::kKnockdownMaxSlideDist;
clampedPos.z = currentPos.z; // Не ломаем высоту относительно пола
a_actor->SetPosition(clampedPos, true);
}
if (anchorIt->second.timer <= 0.0f) {
if (a_actor->IsInRagdollState()) {
a_actor->SetKnockState(RE::KNOCK_STATE_ENUM::kGetUp);
}
g_GetUpAnchors.erase(anchorIt);
}
}
if (a_actor->IsOnMount() || a_actor->AsActorState()->IsSwimming()) {
return;
}
if (a_actor->IsPlayerRef() && a_actor->IsGodMode()) {
return;
}
auto* avOwner = a_actor->AsActorValueOwner();
auto* state = a_actor->AsActorState();
if (!avOwner || !state) return;
float currentStamina = avOwner->GetActorValue(RE::ActorValue::kStamina);
bool isRunningOrSprinting = state->IsRunning() || state->IsSprinting();
// Спотыкание по направлению собственного движения при беге с 0 стамины
if (currentStamina <= 1.0f && isRunningOrSprinting && a_actor->IsMoving()) {
if (g_ActorCooldowns[formID] <= 0.0f) {
float balanceSkill = GetTargetBalanceSkill(a_actor);
float skillFactor = std::clamp(1.0f - (balanceSkill / 160.0f), 0.35f, 1.0f);
float chanceThisFrame = Config::kStumbleBaseChancePerSec * skillFactor * a_delta;
if (GetRandom01() < chanceThisFrame) {
// Направляем спотыкание вперед по ходу движения (staggerDirection = 0.0f)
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
fallHeightMult->data.f = Config::kBaseFallHeightMult;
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
a_this->AsActorState()->SetRunning(false);
}
}
}
}
UpdateActorTimersAndExhaustion(a_this, a_delta);
}
static inline REL::Relocation<decltype(Update)> func;
static void Install() {
REL::Relocationstd::uintptr_t vtbl{ RE::VTABLE_PlayerCharacter[0] };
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
REL::Relocationstd::uintptr_t vtbl{ RE::VTABLE_Character[0] };
func = vtbl.write_vfunc(0xAD, Update);
}
};
class CombatHitEventHandler : public RE::BSTEventSinkRE::TESHitEvent {
public:
static CombatHitEventHandler* GetSingleton() {
static CombatHitEventHandler singleton;
return &singleton;
}
RE::BSEventNotifyControl ProcessEvent(
const RE::TESHitEvent* a_event,
RE::BSTEventSourceRE::TESHitEvent*) override
{
if (!a_event || !a_event->target || !a_event->cause) {
return RE::BSEventNotifyControl::kContinue;
}
auto* target = a_event->target->AsRE::Actor();
auto* attacker = a_event->cause->AsRE::Actor();
if (!target || !attacker || !IsHumanoidActor(target)) {
return RE::BSEventNotifyControl::kContinue;
}
if (target->IsDead() || target->IsOnMount() || (target->IsPlayerRef() && target->IsGodMode())) {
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
bool isBlocked = a_event->flags.any(RE::TESHitEvent::Flag::kHitBlocked);
bool isBash = a_event->flags.any(RE::TESHitEvent::Flag::kBashAttack);
bool isPowerAttack = a_event->flags.any(RE::TESHitEvent::Flag::kPowerAttack);
float forceScore = 0.0f;
float pushImpulse = 0.8f;
if (isBash) {
float shieldWeight = 5.0f;
if (auto* leftObj = attacker->GetEquippedObject(true)) {
if (auto* wf = leftObj->AsRE::TESWeightForm()) shieldWeight = wf->GetWeight();
} else if (auto* rightObj = attacker->GetEquippedObject(false)) {
if (auto* wf = rightObj->AsRE::TESWeightForm()) shieldWeight = wf->GetWeight();
}
float blockSkill = attackerAV->GetActorValue(RE::ActorValue::kBlock);
forceScore = (shieldWeight * 0.025f) + (blockSkill * 0.004f) + 0.25f;
pushImpulse = 1.1f;
} else if (auto* sourceForm = RE::TESForm::LookupByID(a_event->source)) {
if (auto* weapon = sourceForm->AsRE::TESObjectWEAP()) {
float weaponWeight = weapon->GetWeight();
if (weapon->IsBow() || weapon->IsCrossbow()) {
// Попадание стрелы или арбалетного болта в выдохшегося врага
float marksmanSkill = attackerAV->GetActorValue(RE::ActorValue::kArchery);
forceScore = (weaponWeight * 0.018f) + (marksmanSkill * 0.0035f);
if (weapon->IsCrossbow()) forceScore += 0.12f; // Арбалет бьет жестче
pushImpulse = 0.75f;
} else if (weapon->IsWeapon()) {
// Ближний бой
float meleeSkill = (weapon->IsTwoHandedAxe() || weapon->IsTwoHandedSword())
? attackerAV->GetActorValue(RE::ActorValue::kTwoHanded)
: attackerAV->GetActorValue(RE::ActorValue::kOneHanded);
forceScore = (weaponWeight * 0.025f) + (meleeSkill * 0.004f);
pushImpulse = std::clamp(0.6f + (weaponWeight * 0.02f), 0.6f, 1.3f);
} else {
return RE::BSEventNotifyControl::kContinue;
}
} else if (auto* spell = sourceForm->AsRE::SpellItem()) {
// Попадание заклинания (учитываем только враждебные заклинания с уроном/импульсом)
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
float targetBalanceSkill = GetTargetBalanceSkill(target);
float resistance = targetBalanceSkill * 0.0045f;
float knockdownChance = std::clamp(forceScore - resistance, 0.05f, 0.85f);
// Вектор направления от источника атаки к цели
RE::NiPoint3 dir = target->GetPosition() - attacker->GetPosition();
dir.z = 0.0f;
if (dir.Length() > 0.001f) {
dir.Unitize();
}
auto targetID = target->GetFormID();
float roll = GetRandom01();
if (roll < knockdownChance && g_ActorCooldowns[targetID] <= 0.0f) {
// Падение по направлению удара/стрелы/заклинания на короткую дистанцию
KnockdownDirectional(target, attacker, dir, pushImpulse);
g_ActorCooldowns[targetID] = Config::kKnockdownCooldownSec;
} else if (roll < knockdownChance * 1.6f) {
// Пошатывание в сторону удара
target->NotifyAnimationGraph("staggerStart");
}
return RE::BSEventNotifyControl::kContinue;
}
};
class JumpEventHandler : public RE::BSTEventSinkRE::BSAnimationGraphEvent {
public:
static JumpEventHandler* GetSingleton() {
static JumpEventHandler singleton;
return &singleton;
}
RE::BSEventNotifyControl ProcessEvent(
const RE::BSAnimationGraphEvent* a_event,
RE::BSTEventSourceRE::BSAnimationGraphEvent*) override
{
if (!a_event || !a_event->holder) {
return RE::BSEventNotifyControl::kContinue;
}
if (auto* actor = a_event->holder->AsRE::Actor()) {
if (!IsHumanoidActor(actor) || actor->IsDead() || actor->IsOnMount()) {
return RE::BSEventNotifyControl::kContinue;
}
if (a_event->tag == "JumpUp") {
HandleActorJump(actor);
} else if (a_event->tag == "JumpDown") {
g_BunnyhopTimers[actor->GetFormID()] = Config::kBunnyhopWindowSec;
}
}
return RE::BSEventNotifyControl::kContinue;
}
private:
void HandleActorJump(RE::Actor* a_actor) {
if (a_actor->IsPlayerRef() && a_actor->IsGodMode()) {
return;
}
auto* avOwner = a_actor->AsActorValueOwner();
auto* gmst = RE::GameSettingCollection::GetSingleton();
auto* jumpHeightSetting = gmst ? gmst->GetSetting("fJumpHeightMin") : nullptr;
if (!avOwner || !jumpHeightSetting) {
return;
}
if (a_actor->IsOverEncumbered()) {
jumpHeightSetting->data.f = 0.0f;
return;
}
auto formID = a_actor->GetFormID();
bool isBunnyhop = g_BunnyhopTimers[formID] > 0.0f;
float invFillRatio = GetInventoryFillRatio(a_actor);
float armorWeight = GetMainArmorWeight(a_actor);
float handsWeight = 0.0f;
int occupiedHands = 0;
GetHandsEquipmentInfo(a_actor, handsWeight, occupiedHands);
float totalGearWeight = armorWeight + handsWeight;
float staminaCost = Config::kBaseStaminaCost + (totalGearWeight * Config::kWeightStaminaPenalty);
staminaCost *= (1.0f + (invFillRatio * Config::kCarryWeightStaminaMultMax));
if (isBunnyhop) {
staminaCost *= Config::kBunnyhopStaminaMult;
}
float currentStamina = avOwner->GetActorValue(RE::ActorValue::kStamina);
float targetHeight = Config::kBaseJumpHeight;
if (currentStamina >= staminaCost) {
avOwner->RestoreActorValue(RE::ACTOR_VALUE_MODIFIER::kDamage, RE::ActorValue::kStamina, -staminaCost);
float maxStamina = avOwner->GetPermanentActorValue(RE::ActorValue::kStamina);
float bonusStamina = std::max(0.0f, maxStamina - Config::kBaseStamina);
float heightBonus = (bonusStamina / 100.0f) * Config::kHeightPer100Stamina;
float handsModifier = (occupiedHands == 0)
? Config::kFreeHandsBonus
: -(occupiedHands * Config::kOccupiedHandPenalty);
float weightPenalty = (armorWeight * Config::kArmorWeightPenalty) +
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
class ActorLoadEventHandler : public RE::BSTEventSinkRE::TESObjectLoadedEvent {
public:
static ActorLoadEventHandler* GetSingleton() {
static ActorLoadEventHandler singleton;
return &singleton;
}
RE::BSEventNotifyControl ProcessEvent(
const RE::TESObjectLoadedEvent* a_event,
RE::BSTEventSourceRE::TESObjectLoadedEvent*) override
{
if (!a_event || !a_event->loaded) {
return RE::BSEventNotifyControl::kContinue;
}
if (auto* actor = RE::TESForm::LookupByIDRE::Actor(a_event->formID)) {
if (IsHumanoidActor(actor)) {
actor->AddAnimationGraphEventSink(JumpEventHandler::GetSingleton());
}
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
if (auto* player = RE::PlayerCharacter::GetSingleton()) {
player->AddAnimationGraphEventSink(JumpEventHandler::GetSingleton());
}
}
}
SKSEPluginLoad(const SKSE::LoadInterface* a_skse) {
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
