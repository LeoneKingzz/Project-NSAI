#include "hook.h"

#undef min
#undef max

namespace hooks
{
	void OnMeleeHitHook::Set_iFrames(RE::Actor* actor)
	{
		actor->SetGraphVariableBool("bIframeActive", true);
		actor->SetGraphVariableBool("bInIframe", true);
	}

	void OnMeleeHitHook::Reset_iFrames(RE::Actor* actor)
	{
		actor->SetGraphVariableBool("bIframeActive", false);
		actor->SetGraphVariableBool("bInIframe", false);
	}

	void OnMeleeHitHook::dispelEffect(RE::MagicItem *spellForm, RE::Actor *a_actor)
	{
		if (const auto targetActor = a_actor->AsMagicTarget(); targetActor)
		{
			if (spellForm && spellForm->effects[0] && spellForm->effects[0]->baseEffect && targetActor->HasMagicEffect(spellForm->effects[0]->baseEffect))
			{
				if (auto activeEffects = targetActor->GetActiveEffectList(); activeEffects)
				{
					for (const auto &effect : *activeEffects)
					{
						if (effect && effect->spell && effect->spell == spellForm)
						{
							effect->Dispel(true);
						}
					}
				}
			}
		}
	}

	bool Has_Magiceffect_Keyword(const RE::Actor *a_actor, const RE::BGSKeyword *a_key)
	{
		static RE::TESConditionItem cond;
		static std::once_flag flag;
		std::call_once(flag, [&]()
					   {
        cond.data.functionData.function = RE::FUNCTION_DATA::FunctionID::kHasMagicEffectKeyword;
        cond.data.flags.opCode          = RE::CONDITION_ITEM_DATA::OpCode::kEqualTo;
		cond.data.object                = RE::CONDITIONITEMOBJECT::kSelf;
        cond.data.comparisonValue.f     = 0.0f; });

		ConditionParam cond_param;
		cond_param.form = const_cast<RE::BGSKeyword *>(a_key->As<RE::BGSKeyword>());
		cond.data.functionData.params[0] = std::bit_cast<void *>(cond_param);

		RE::ConditionCheckParams params(const_cast<RE::TESObjectREFR *>(a_actor->As<RE::TESObjectREFR>()), nullptr);
		return cond(params);
	}

	bool HasBoundWeaponEquipped(const RE::Actor *a_actor, RE::MagicSystem::CastingSource type)
	{
		static RE::TESConditionItem cond;
		static std::once_flag flag;
		std::call_once(flag, [&]()
					   {
        cond.data.functionData.function = RE::FUNCTION_DATA::FunctionID::kHasBoundWeaponEquipped;
        cond.data.flags.opCode          = RE::CONDITION_ITEM_DATA::OpCode::kEqualTo;
        cond.data.object                = RE::CONDITIONITEMOBJECT::kSelf;
        cond.data.comparisonValue.f     = 0.0f; });

		ConditionParam cond_param;
		cond_param.i = static_cast<int32_t>(type);
		cond.data.functionData.params[0] = std::bit_cast<void *>(cond_param);

		RE::ConditionCheckParams params(const_cast<RE::TESObjectREFR *>(a_actor->As<RE::TESObjectREFR>()), nullptr);
		return cond(params);
	}

	bool GetLineOfSight(const RE::Actor *a_actor, const RE::Actor *a_target, float a_comparison_value)
	{
		static RE::TESConditionItem cond;
		static std::once_flag flag;
		std::call_once(flag, [&]()
					   {
        cond.data.functionData.function = RE::FUNCTION_DATA::FunctionID::kGetLineOfSight;
        cond.data.flags.opCode          = RE::CONDITION_ITEM_DATA::OpCode::kEqualTo;
        cond.data.comparisonValue.f     = a_comparison_value; });

		ConditionParam cond_param;
		cond_param.form = const_cast<RE::TESObjectREFR *>(a_target->As<RE::TESObjectREFR>());
		cond.data.functionData.params[0] = std::bit_cast<void *>(cond_param);

		RE::ConditionCheckParams params(const_cast<RE::TESObjectREFR *>(a_actor->As<RE::TESObjectREFR>()),
										const_cast<RE::TESObjectREFR *>(a_target->As<RE::TESObjectREFR>()));
		return cond(params);
	}

	bool GetIsGhost(const RE::Actor *a_actor, float a_comparison_value)
	{
		static RE::TESConditionItem cond;
		static std::once_flag flag;
		std::call_once(flag, [&]()
					   {
        cond.data.functionData.function = RE::FUNCTION_DATA::FunctionID::kGetIsGhost;
        cond.data.flags.opCode          = RE::CONDITION_ITEM_DATA::OpCode::kEqualTo;
		cond.data.object                = RE::CONDITIONITEMOBJECT::kSelf;
        cond.data.comparisonValue.f     = a_comparison_value; });

		RE::ConditionCheckParams params(const_cast<RE::TESObjectREFR *>(a_actor->As<RE::TESObjectREFR>()), nullptr);
		return cond(params);
	}

	// float OnMeleeHitHook::GetActorValuePercent(RE::Actor *a_actor, RE::ActorValue a_value)
	// {
	// 	auto result = 0.0f;
	// 	auto cur_value = a_actor->AsActorValueOwner()->GetActorValue(a_value);
	// 	auto perm_value = a_actor->AsActorValueOwner()->GetPermanentActorValue(a_value);

	// 	if (perm_value != 0.0f)
	// 	{
	// 		result = cur_value / perm_value;
	// 	}
	// 	return result;
	// }

	bool OnMeleeHitHook::isHumanoid(RE::Actor* a_actor)
	{
		auto bodyPartData = a_actor->GetRace() ? a_actor->GetRace()->bodyPartData : nullptr;
		return bodyPartData && bodyPartData->GetFormID() == 0x1d;
	}

	

	void OnMeleeHitHook::UnequipAll(RE::Actor* a_actor)
	{
		uniqueLocker lock(mtx_Inventory);
		auto         itt = _Inventory.find(a_actor);
		if (itt == _Inventory.end()) {
			std::vector<RE::TESBoundObject*> Hen;
			_Inventory.insert({ a_actor, Hen });
		}

		for (auto it = _Inventory.begin(); it != _Inventory.end(); ++it) {
			if (it->first == a_actor) {
				auto inv = a_actor->GetInventory();
				for (auto& [item, data] : inv) {
					const auto& [count, entry] = data;
					if (count > 0 && entry->IsWorn()) {
						RE::ActorEquipManager::GetSingleton()->UnequipObject(a_actor, item);
						it->second.push_back(item);
					}
				}
				break;
			}
			continue;
		}
	}

	void OnMeleeHitHook::Re_EquipAll(RE::Actor* a_actor)
	{
		uniqueLocker lock(mtx_Inventory);
		for (auto it = _Inventory.begin(); it != _Inventory.end(); ++it) {
			if (it->first == a_actor) {
				for (auto item : it->second) {
					RE::ActorEquipManager::GetSingleton()->EquipObject(a_actor, item);
				}
				_Inventory.erase(it);
				break;
			}
			continue;
		}
	}

	bool OnMeleeHitHook::isPowerAttacking(RE::Actor* a_actor)
	{
		auto currentProcess = a_actor->GetActorRuntimeData().currentProcess;
		if (currentProcess) {
			auto highProcess = currentProcess->high;
			if (highProcess) {
				auto attackData = highProcess->attackData;
				if (attackData) {
					auto flags = attackData->data.flags;
					return flags.any(RE::AttackData::AttackFlag::kPowerAttack);
				}
			}
		}
		return false;
	}

	void OnMeleeHitHook::UpdateCombatTarget(RE::Actor* a_actor){
		auto CTarget = a_actor->GetActorRuntimeData().currentCombatTarget.get().get();
		if (!CTarget) {
			auto combatGroup = a_actor->GetCombatGroup();
			if (combatGroup) {
				for (auto it = combatGroup->targets.begin(); it != combatGroup->targets.end(); ++it) {
					if (it->targetHandle && it->targetHandle.get().get()) {
						a_actor->GetActorRuntimeData().currentCombatTarget = it->targetHandle.get().get();
						break;
					}
					continue;
				}
			}
		}
		//a_actor->UpdateCombat();
	}


	bool OnMeleeHitHook::IsCasting(RE::Actor* a_actor)
	{
		bool result = false;

		if ((GetBoolVariable(a_actor, "IsCastingRight")) || (GetBoolVariable(a_actor, "IsCastingLeft")) || (GetBoolVariable(a_actor, "IsCastingDual")))
		{
			result = true;
		}

		return result;
	}

	void OnMeleeHitHook::InterruptAttack(RE::Actor* a_actor){
		a_actor->NotifyAnimationGraph("attackStop");
		a_actor->NotifyAnimationGraph("recoilStop");
		a_actor->NotifyAnimationGraph("bashStop");
		a_actor->NotifyAnimationGraph("blockStop");
		a_actor->NotifyAnimationGraph("staggerStop");
	}

	std::vector<RE::TESForm*> OnMeleeHitHook::GetEquippedForm(RE::Actor* actor)
	{
		std::vector<RE::TESForm*> Hen;

		auto limboform = actor->GetActorRuntimeData().currentProcess;

		if (limboform && limboform->GetEquippedLeftHand()) {
			Hen.push_back(limboform->GetEquippedLeftHand());
		}
		if (limboform && limboform->GetEquippedRightHand()) {
			Hen.push_back(limboform->GetEquippedRightHand());
		}

		return Hen;
	}

	bool OnMeleeHitHook::IsWeaponOut(RE::Actor *actor)
	{
		bool result = false;
		auto form_list = GetEquippedForm(actor);

		if (!form_list.empty()) {
			for (auto form : form_list) {
				if (form) {
					switch (*form->formType) {
					case RE::FormType::Weapon:
						if (const auto equippedWeapon = form->As<RE::TESObjectWEAP>()) {
							switch (equippedWeapon->GetWeaponType()) {
							case RE::WEAPON_TYPE::kOneHandSword:
							case RE::WEAPON_TYPE::kOneHandDagger:
							case RE::WEAPON_TYPE::kOneHandAxe:
							case RE::WEAPON_TYPE::kOneHandMace:
							case RE::WEAPON_TYPE::kTwoHandSword:
							case RE::WEAPON_TYPE::kTwoHandAxe:
							case RE::WEAPON_TYPE::kBow:
							case RE::WEAPON_TYPE::kCrossbow:
								result = true;
								break;
							default:
								break;
							}
						}
						break;
					case RE::FormType::Armor:
						if (auto equippedShield = form->As<RE::TESObjectARMO>()) {
							result = true;
						}
						break;
					default:
						break;
					}
					if (result) {
						break;
					}
				}
				continue;
			}
		}
		return result;
	}

	bool OnMeleeHitHook::IsMeleeOnly(RE::Actor* a_actor)
	{
		using TYPE = RE::CombatInventoryItem::TYPE;

		auto result = false;

		auto combatCtrl = a_actor->GetActorRuntimeData().combatController;
		auto CombatInv = combatCtrl ? combatCtrl->inventory : nullptr;
		if (CombatInv) {
			for (const auto item : CombatInv->equippedItems) {
				if (item.item) {
					switch (item.item->GetType()) {
					case TYPE::kMelee:
						result = true;
						break;
					default:
						break;
					}
				}
				if (result){
					break;
				}
			}
		}

		return result;
	}

	bool OnMeleeHitHook::IsEquipped(RE::Actor *a_actor, RE::TESBoundObject * a_object)
	{
		bool result = false;

		if (auto combatCtrl = a_actor->GetActorRuntimeData().combatController; combatCtrl)
		{
			if (auto CombatInv = combatCtrl->inventory; CombatInv)
			{
				for (auto &invent_item : CombatInv->equippedItems)
				{
					if (invent_item.item && invent_item.item.get() && invent_item.item.get()->item && invent_item.item.get()->item == a_object)
					{
						result = true;

						break;
					}
				}
			}
		}
		return result;
	}

	void OnMeleeHitHook::EquipfromInvent(RE::Actor* a_actor, RE::FormID a_formID)
	{
		auto inv = a_actor->GetInventory();
		for (auto& [item, data] : inv) {
			const auto& [count, entry] = data;
			if (count > 0 && entry->object->formID == a_formID) {
				RE::ActorEquipManager::GetSingleton()->EquipObject(a_actor, entry->object);
				break;
			}
			continue;
		}
	}

	float OnMeleeHitHook::AV_Mod(RE::Actor* a_actor, int actor_value, float input, float mod)
	{
		if (actor_value > 0){
			int k;
			for (k = 0; k <= actor_value; k += 1) {
				input += mod;
			}
		}

		return input;
	}

	bool OnMeleeHitHook::GetBoolVariable(RE::Actor *a_actor, std::string a_string)
	{
		auto result = false;
		a_actor->GetGraphVariableBool(a_string, result);
		return result;
	}

	int OnMeleeHitHook::GetIntVariable(RE::Actor *a_actor, std::string a_string)
	{
		auto result = 0;
		a_actor->GetGraphVariableInt(a_string, result);
		return result;
	}

	float OnMeleeHitHook::GetFloatVariable(RE::Actor *a_actor, std::string a_string)
	{
		auto result = 0.0f;
		a_actor->GetGraphVariableFloat(a_string, result);
		return result;
	}


	class OurEventSink :
		public RE::BSTEventSink<RE::TESSwitchRaceCompleteEvent>,
		public RE::BSTEventSink<RE::TESEquipEvent>,
		public RE::BSTEventSink<RE::TESCombatEvent>,
		public RE::BSTEventSink<RE::TESActorLocationChangeEvent>,
		public RE::BSTEventSink<RE::TESSpellCastEvent>,
		public RE::BSTEventSink<RE::TESDeathEvent>,
		public RE::BSTEventSink<SKSE::ModCallbackEvent>
	{
		OurEventSink() = default;
		OurEventSink(const OurEventSink&) = delete;
		OurEventSink(OurEventSink&&) = delete;
		OurEventSink& operator=(const OurEventSink&) = delete;
		OurEventSink& operator=(OurEventSink&&) = delete;

	public:
		static OurEventSink* GetSingleton()
		{
			static OurEventSink singleton;
			return &singleton;
		}

		RE::BSEventNotifyControl ProcessEvent(const RE::TESSwitchRaceCompleteEvent* event, RE::BSTEventSource<RE::TESSwitchRaceCompleteEvent>*)
		{
			auto a_actor = event->subject->As<RE::Actor>();

			if (!a_actor) {
				return RE::BSEventNotifyControl::kContinue;
			}

			return RE::BSEventNotifyControl::kContinue;
		}

		RE::BSEventNotifyControl ProcessEvent(const RE::TESDeathEvent *event, RE::BSTEventSource<RE::TESDeathEvent> *)
		{
			auto a_actor = event->actorDying->As<RE::Actor>();

			if (!a_actor)
			{
				return RE::BSEventNotifyControl::kContinue;
			}

			if (a_actor->IsPlayerRef()){
				
			}else{
				
			}

			return RE::BSEventNotifyControl::kContinue;
		}

		RE::BSEventNotifyControl ProcessEvent(const RE::TESEquipEvent* event, RE::BSTEventSource<RE::TESEquipEvent>*){

			if (!event || !event->actor)
			{
				return RE::BSEventNotifyControl::kContinue;
			}
			auto a_actor = event->actor->As<RE::Actor>();

			if (!a_actor) {
				return RE::BSEventNotifyControl::kContinue;
			}

			if (!(OnMeleeHitHook::GetBoolVariable(a_actor, "od") && OnMeleeHitHook::GetBoolVariable(a_actor, "dum")))
			{
				return RE::BSEventNotifyControl::kContinue;
			}

			auto item = RE::TESForm::LookupByID<RE::TESBoundObject>(event->baseObject);
			if (!item)
			{
				return RE::BSEventNotifyControl::kContinue;
			}
			if (event->equipped)
			{
				if(item->IsMagicItem() && item->Is(RE::FormType::Spell)){

					// if (OnMeleeHitHook::GetBoolVariable(a_actor, "dum"))
					// {
					// 	a_actor->SetGraphVariableBool("dum", false);
					// 	OnMeleeHitHook::GetSingleton()->RegisterforUpdate(a_actor, std::make_tuple(nullptr, std::chrono::steady_clock::now(), 2000ms, "Dum_Update"));
					// }
				}
			}

			return RE::BSEventNotifyControl::kContinue;
		}

		RE::BSEventNotifyControl ProcessEvent(const SKSE::ModCallbackEvent* event, RE::BSTEventSource<SKSE::ModCallbackEvent>*)
		{
			if (!event || event->eventName.empty())
			{
				return RE::BSEventNotifyControl::kContinue;
			}

			if (event->eventName == "CustomYEvent")
			{
				logger::info("Custom Event Recieved");

				// Settings::GetSingleton()->Load();
			}


			return RE::BSEventNotifyControl::kContinue;
		}

		RE::BSEventNotifyControl ProcessEvent(const RE::TESCombatEvent* event, RE::BSTEventSource<RE::TESCombatEvent>*){
			auto a_actor = event->actor->As<RE::Actor>();

			if (!a_actor || a_actor->IsPlayerRef()) {
				return RE::BSEventNotifyControl::kContinue;
			}

			switch (event->newState.get()) {
			case RE::ACTOR_COMBAT_STATE::kCombat:

				a_actor->SetGraphVariableBool("bNSAI_Update", false);
				if (!a_actor->HasKeywordString("NSAI_StanceExclude_All") && OnMeleeHitHook::IsMeleeOnly(a_actor))
				{
					OnMeleeHitHook::GetSingleton()->RandomizeStance(a_actor);
				}
				break;

			case RE::ACTOR_COMBAT_STATE::kSearching:

				a_actor->SetGraphVariableBool("bNSAI_Update", false);
				break;

			case RE::ACTOR_COMBAT_STATE::kNone:
			
				if (!a_actor->HasKeywordString("NSAI_StanceExclude_All"))
				{
					a_actor->SetGraphVariableInt("iNSAI_Stance", 0);
					OnMeleeHitHook::GetSingleton()->UpdateStanceBuffs(a_actor, "Wolf");
				}
				a_actor->SetGraphVariableBool("bNSAI_Update", false);
				break;

			default:
				break;
			}

			return RE::BSEventNotifyControl::kContinue;
		}

		RE::BSEventNotifyControl ProcessEvent(const RE::TESActorLocationChangeEvent* event, RE::BSTEventSource<RE::TESActorLocationChangeEvent>*)
		{
			auto a_actor = event->actor->As<RE::Actor>();

			if (!a_actor || !a_actor->IsPlayerRef()) {
				return RE::BSEventNotifyControl::kContinue;
			}


			return RE::BSEventNotifyControl::kContinue;
		}

		RE::BSEventNotifyControl ProcessEvent(const RE::TESSpellCastEvent* event, RE::BSTEventSource<RE::TESSpellCastEvent>*)
		{
			if (!event || !event->object)
			{
				return RE::BSEventNotifyControl::kContinue;
			}
			auto a_actor = event->object->As<RE::Actor>();

			if (!a_actor)
			{
				return RE::BSEventNotifyControl::kContinue;
			}

			if (!OnMeleeHitHook::GetBoolVariable(a_actor, "dya"))
			{
				return RE::BSEventNotifyControl::kContinue;
			}

			auto eSpell = RE::TESForm::LookupByID(event->spell);

			if (eSpell && eSpell->Is(RE::FormType::Spell)) {
				auto rSpell = eSpell->As<RE::SpellItem>();
				switch (rSpell->GetSpellType()) {
				case RE::MagicSystem::SpellType::kSpell:

					break;

				default:
					break;
				}
			}
			return RE::BSEventNotifyControl::kContinue;
		}
	};

	bool DrinkPotionHook::Thunk(RE::Character *a_actor, RE::AlchemyItem *a_potion, RE::ExtraDataList *a_extralist)
	{
		// if (a_actor)
		// {
		// 	// logger::info("{} is requesting to drink potion", a_actor->GetName());

		// 	if (!(a_actor->Is3DLoaded() && a_actor->GetParentCell() && a_actor->GetParentCell()->cellState && a_actor->GetParentCell()->cellState == RE::TESObjectCELL::CellState::kAttached))
		// 	{
		// 		if (a_potion)
		// 		{
		// 			logger::info("Preventing {} from drinking {} in unloaded cell", a_actor->GetName(), a_potion->GetName());
		// 		}
		// 		else
		// 		{
		// 			logger::info("Preventing {} from drinking a potion in unloaded cell", a_actor->GetName());
		// 		}

		// 		return false;
		// 	}
		// }
		return _func(a_actor, a_potion, a_extralist);
	}

	void DrinkPotionHook::Install()
	{
		logger::info("Sinking drink potion hook for NPC");
		REL::Relocation<uintptr_t> npcPtr{RE::VTABLE_Character[0]};
		DrinkPotionHook::_func = npcPtr.write_vfunc(0x10F, DrinkPotionHook::Thunk);
		logger::info("Sinking complete.");
	}

	float OnMeleeHitHook::get_angle_he_me(RE::Actor *me, RE::Actor *he, RE::BGSAttackData *attackdata){
		auto he_me = PolarAngle(me->GetPosition() - he->GetPosition());
		auto head = PolarAngle(he->GetHeading(false) * 180.0f / PI);
		if (attackdata)
			head = head.add(attackdata->data.attackAngle);
		auto angle = he_me.sub(head).to_normangle();
		return angle;
	}

	RE::BGSAttackData* OnMeleeHitHook::get_attackData(RE::Actor *a){
		if (!a->GetActorRuntimeData().currentProcess || !a->GetActorRuntimeData().currentProcess->high)
			return nullptr;
		return a->GetActorRuntimeData().currentProcess->high->attackData.get();
	}

	void OnMeleeHitHook::getBodyPos(RE::Actor *a_actor, RE::NiPoint3 &pos)
	{
		if (!a_actor->GetActorRuntimeData().race) {
			return;
		}
		RE::BGSBodyPart* bodyPart = a_actor->GetActorRuntimeData().race->bodyPartData->parts[0];
		if (!bodyPart) {
			return;
		}
		auto targetPoint = a_actor->GetNodeByName(bodyPart->targetName.c_str());
		if (!targetPoint) {
			return;
		}

		pos = targetPoint->world.translate;
	}

	float OnMeleeHitHook::get_group_threatRatio(RE::Actor *protagonist, RE::Actor *combat_target)
	{
		float result = 0.0f;
		float MyTeam_total_threat = 0.0f;
		float EnemyTeam_total_threat = 0.0f;

		if (const auto combatGroup = protagonist->GetCombatGroup())
		{
			for (auto &memberData : combatGroup->members)
			{
				if (auto ally = memberData.memberHandle.get(); ally)
				{
					if (auto value = memberData.threatValue; value)
					{
						MyTeam_total_threat += value;
					}
				}
				continue;
			}
		}

		if (const auto combatGroup = combat_target->GetCombatGroup())
		{
			for (auto &memberData : combatGroup->members)
			{
				if (auto ally = memberData.memberHandle.get(); ally)
				{
					if (auto value = memberData.threatValue; value)
					{
						EnemyTeam_total_threat += value;
					}
				}
				continue;
			}
		}

		if (MyTeam_total_threat > 0 && EnemyTeam_total_threat > 0)
		{
			result = MyTeam_total_threat / EnemyTeam_total_threat;
		}

		return result;
	}

	float OnMeleeHitHook::get_personal_survivalRatio(RE::Actor *protagonist, RE::Actor *combat_target)
	{
		float result = 0.0f;
		float MyTeam_total_threat = 0.0f;
		float EnemyTeam_total_threat = 0.0f;
		float personal_threat = 0.0f;

		if (const auto combatGroup = protagonist->GetCombatGroup())
		{
			for (auto &memberData : combatGroup->members)
			{
				if (auto ally = memberData.memberHandle.get(); ally)
				{
					if (auto value = memberData.threatValue; value)
					{
						MyTeam_total_threat += value;
						if (ally.get() == protagonist)
						{
							personal_threat += value;
						}
					}
				}
				continue;
			}
		}

		if (const auto combatGroup = combat_target->GetCombatGroup())
		{
			for (auto &memberData : combatGroup->members)
			{
				if (auto ally = memberData.memberHandle.get(); ally)
				{
					if (auto value = memberData.threatValue; value)
					{
						EnemyTeam_total_threat += value;
					}
				}
				continue;
			}
		}

		if (MyTeam_total_threat > 0 && EnemyTeam_total_threat > 0 && personal_threat > 0)
		{

			auto personal_survival = personal_threat / EnemyTeam_total_threat;
			auto Enemy_groupSurvival = EnemyTeam_total_threat / MyTeam_total_threat;

			result = personal_survival / Enemy_groupSurvival;
		}

		return result;
	}
	float OnMeleeHitHook::get_personal_threatRatio(RE::Actor *protagonist, RE::Actor *combat_target)
	{
		float result = 0.0f;
		float personal_threat = 0.0f;
		float CTarget_threat = 0.0f;

		if (const auto combatGroup = protagonist->GetCombatGroup())
		{
			for (auto &memberData : combatGroup->members)
			{
				if (auto ally = memberData.memberHandle.get(); ally)
				{
					if (ally.get() == protagonist)
					{
						if (auto value = memberData.threatValue; value)
						{
							personal_threat += value;
							break;
						}
					}
				}
				continue;
			}
		}

		if (const auto combatGroup = combat_target->GetCombatGroup())
		{
			for (auto &memberData : combatGroup->members)
			{
				if (auto ally = memberData.memberHandle.get(); ally)
				{
					if (ally.get() == combat_target)
					{
						if (auto value = memberData.threatValue; value)
						{
							CTarget_threat += value;
							break;
						}
					}
				}
				continue;
			}
		}

		if (personal_threat > 0 && CTarget_threat > 0)
		{
			result = personal_threat / CTarget_threat;
		}

		return result;
	}

	float OnMeleeHitHook::confidence_threshold(RE::Actor *a_actor, int confidence, bool inverse)
	{
		float result = 0.0f;

		if (inverse)
		{
			switch (confidence)
			{
			case 0:
				result = 0.1f;
				break;

			case 1:
				result = 0.3f;
				break;

			case 2:
				result = 0.5f;
				break;

			case 3:
				result = 0.7f;
				break;

			case 4:
				result = 0.9f;
				break;

			default:
				break;
			}
		}
		else
		{
			switch (confidence)
			{
			case 0:
				result = 1.25f;
				break;

			case 1:
				result = 1.0f;
				break;

			case 2:
				result = 0.75f;
				break;

			case 3:
				result = 0.5f;
				break;

			case 4:
				result = 0.25f;
				break;

			default:
				break;
			}
		}
		return result;
	}
	

	bool GetshouldHelp(const RE::Actor *p_ally, const RE::Actor *a_actor)
	{
		static RE::TESConditionItem cond;
		static std::once_flag flag;
		std::call_once(flag, [&]()
					   {
        cond.data.functionData.function = RE::FUNCTION_DATA::FunctionID::kGetShouldHelp;
        cond.data.flags.opCode          = RE::CONDITION_ITEM_DATA::OpCode::kEqualTo;
        cond.data.comparisonValue.f     = 1.0f; });

		ConditionParam cond_param;
		cond_param.form = const_cast<RE::TESObjectREFR *>(a_actor->As<RE::TESObjectREFR>());
		cond.data.functionData.params[0] = std::bit_cast<void *>(cond_param);

		RE::ConditionCheckParams params(const_cast<RE::TESObjectREFR *>(p_ally->As<RE::TESObjectREFR>()),
										const_cast<RE::TESObjectREFR *>(a_actor->As<RE::TESObjectREFR>()));
		return cond(params);
	}

	RE::BSEventNotifyControl animEventHandler::HookedProcessEvent(RE::BSAnimationGraphEvent& a_event, RE::BSTEventSource<RE::BSAnimationGraphEvent>* src)
	{
		FnProcessEvent fn = fnHash.at(*(uint64_t*)this);

		if (!a_event.holder) {
			return fn ? (this->*fn)(a_event, src) : RE::BSEventNotifyControl::kContinue;
		}

		RE::Actor* actor = const_cast<RE::TESObjectREFR*>(a_event.holder)->As<RE::Actor>();
		switch (hash(a_event.tag.c_str(), a_event.tag.size())) {
		case "BeginCastLeft"_h:
		    
			break;

		default:
			break;
		}

		return fn ? (this->*fn)(a_event, src) : RE::BSEventNotifyControl::kContinue;
	}

	std::unordered_map<uint64_t, animEventHandler::FnProcessEvent> animEventHandler::fnHash;

	void OnMeleeHitHook::install(){

		auto eventSink = OurEventSink::GetSingleton();

		// ScriptSource
		auto* eventSourceHolder = RE::ScriptEventSourceHolder::GetSingleton();
		// eventSourceHolder->AddEventSink<RE::TESSwitchRaceCompleteEvent>(eventSink);
		//eventSourceHolder->AddEventSink<RE::TESEquipEvent>(eventSink);
		eventSourceHolder->AddEventSink<RE::TESCombatEvent>(eventSink);
		//eventSourceHolder->AddEventSink<RE::TESActorLocationChangeEvent>(eventSink);
		//eventSourceHolder->AddEventSink<RE::TESSpellCastEvent>(eventSink);
		//eventSourceHolder->AddEventSink<RE::TESDeathEvent>(eventSink);
	}


	void OnMeleeHitHook::install_pluginListener(){
		auto eventSink = OurEventSink::GetSingleton();
		SKSE::GetModCallbackEventSource()->AddEventSink(eventSink);
	}

	InputEventHandler* InputEventHandler::GetSingleton()
	{
		static InputEventHandler singleton;
		return std::addressof(singleton);
	}

	RE::BSEventNotifyControl InputEventHandler::ProcessEvent(RE::InputEvent* const* a_event, [[maybe_unused]] RE::BSTEventSource<RE::InputEvent*>* a_eventSource)
	{
		using EventType = RE::INPUT_EVENT_TYPE;
		using DeviceType = RE::INPUT_DEVICE;

		if (!a_event) {
			return RE::BSEventNotifyControl::kContinue;
		}

		for (auto event = *a_event; event; event = event->next) {
			if (event->eventType != EventType::kButton) {
				continue;
			}

			auto button = static_cast<RE::ButtonEvent*>(event);
			if (!button) {
				continue;
			}
			auto key = button->idCode;
			if (!key) {
				continue;
			}

			switch (button->device.get()) {
			case DeviceType::kMouse:
				key += kMouseOffset;
				break;
			case DeviceType::kKeyboard:
				key += kKeyboardOffset;
				break;
			case DeviceType::kGamepad:
				key = GetGamepadIndex((RE::BSWin32GamepadDevice::Key)key);
				break;
			default:
				continue;
			}

			if (static_cast<int32_t>(key) == Settings::GetSingleton()->general.iNeutralStanceKey)
			{
				if (button->IsDown())
				{
					OnMeleeHitHook::GetSingleton()->UpdateStanceBuffs(RE::PlayerCharacter::GetSingleton(), "Wolf");
				}
				break;
			}

			if (static_cast<int32_t>(key) == Settings::GetSingleton()->general.iMidStanceKey)
			{
				if (button->IsDown())
				{
					OnMeleeHitHook::GetSingleton()->UpdateStanceBuffs(RE::PlayerCharacter::GetSingleton(), "Reset");
				}
				break;
			}
		}

		return RE::BSEventNotifyControl::kContinue;
	}

	std::uint32_t InputEventHandler::GetGamepadIndex(RE::BSWin32GamepadDevice::Key a_key)
	{
		using Key = RE::BSWin32GamepadDevice::Key;

		std::uint32_t index;
		switch (a_key) {
		case Key::kUp:
			index = 0;
			break;
		case Key::kDown:
			index = 1;
			break;
		case Key::kLeft:
			index = 2;
			break;
		case Key::kRight:
			index = 3;
			break;
		case Key::kStart:
			index = 4;
			break;
		case Key::kBack:
			index = 5;
			break;
		case Key::kLeftThumb:
			index = 6;
			break;
		case Key::kRightThumb:
			index = 7;
			break;
		case Key::kLeftShoulder:
			index = 8;
			break;
		case Key::kRightShoulder:
			index = 9;
			break;
		case Key::kA:
			index = 10;
			break;
		case Key::kB:
			index = 11;
			break;
		case Key::kX:
			index = 12;
			break;
		case Key::kY:
			index = 13;
			break;
		case Key::kLeftTrigger:
			index = 14;
			break;
		case Key::kRightTrigger:
			index = 15;
			break;
		default:
			index = kInvalid;
			break;
		}

		return index != kInvalid ? index + kGamepadOffset : kInvalid;
	}

	void InputEventHandler::SinkEventHandlers()
	{
		auto deviceManager = RE::BSInputDeviceManager::GetSingleton();
		deviceManager->AddEventSink(InputEventHandler::GetSingleton());
		logger::info("Added input event sink");
	}

	bool OnMeleeHitHook::BindPapyrusFunctions(VM* vm)
	{
		//vm->RegisterFunction("XXXX", "XXXXX", XXXX);
		return true;
	}

	int OnMeleeHitHook::GenerateRandomInt(int value_a, int value_b)
	{
		std::mt19937 generator(rd());
		std::uniform_int_distribution<int> dist(value_a, value_b);
		return dist(generator);
	}

	float OnMeleeHitHook::GenerateRandomFloat(float value_a, float value_b)
	{
		std::mt19937 generator(rd());
		std::uniform_real_distribution<float> dist(value_a, value_b);
		return dist(generator);
	}
	double OnMeleeHitHook::GenerateRandomDouble(double value_a, double value_b)
	{
		std::mt19937 generator(rd());
		std::uniform_real_distribution<double> dist(value_a, value_b);
		return dist(generator);
	}

	void OnMeleeHitHook::RegisterforUpdate(RE::Actor *a_actor, std::tuple<RE::MagicCaster *, std::chrono::steady_clock::time_point, std::chrono::milliseconds, std::string> data)
	{
		auto itt = _Timer.find(a_actor);
		if (itt == _Timer.end())
		{
			std::vector<std::tuple<RE::MagicCaster *, std::chrono::steady_clock::time_point, std::chrono::milliseconds, std::string>> Hen;
			Hen.push_back(data);
			_Timer.insert({a_actor, Hen});
		}
		else
		{
			itt->second.push_back(data);
		}
	}


	void OnMeleeHitHook::register_allied_target(RE::Actor *a_actor, RE::TESObjectREFR *a_ally)
	{
		auto itt = _AlliedTarget.find(a_actor);
		if (itt == _AlliedTarget.end())
		{
			_AlliedTarget.insert({a_actor, a_ally});
		}
		else
		{
			itt->second = a_ally;
		}
	}
	

	RE::TESObjectREFR *OnMeleeHitHook::get_allied_target(RE::Actor *a_actor)
	{
		RE::TESObjectREFR * a_ally = nullptr;
		for (auto it = _AlliedTarget.begin(); it != _AlliedTarget.end(); ++it)
		{
			if (it->first == a_actor)
			{
				if (it->second)
				{
					a_ally = it->second;
				}
				_AlliedTarget.erase(it);
				break;
			}
		}
		return a_ally;
	}

	void OnMeleeHitHook::clear_allied_targets([[maybe_unused]] RE::Actor *a_actor, bool clear_all)
	{
		if(!clear_all){
			auto itt = _AlliedTarget.find(a_actor);
			if (itt != _AlliedTarget.end())
			{
				_AlliedTarget.erase(itt);
			}
		}else{
			for (auto it = _AlliedTarget.begin(); it != _AlliedTarget.end(); ++it)
			{
				if (it->first)
				{
					_AlliedTarget.erase(it);
				}
			}
		}
	}

	void OnMeleeHitHook::Mod_CombatInventory_Claws(RE::Actor *a_actor, RE::CombatController *a_controller)
	{

		if (auto a_invent = a_controller->inventory; a_invent)
		{
			float score = 0;
			bool modded = false;
			int counter = 0;
			float highest_score = 0;
			RE::NiPointer<RE::CombatInventoryItem> highest_position = nullptr;
			RE::NiPointer<RE::CombatInventoryItem> position = nullptr;
			std::vector<RE::NiPointer<RE::CombatInventoryItem>> modded_store;

			for (auto invent_item : *a_invent->inventoryItems)
			{
				if (invent_item && invent_item.get() && invent_item.get()->item && invent_item.get()->itemScore 
				&& invent_item.get()->item->formID && invent_item.get()->item->formID == 0x1F4)
				{
					if (invent_item.get()->itemScore >= 500000)
					{
						if (!modded)
						{
							modded = true;
						}
						if (invent_item.get()->itemScore > highest_score)
						{
							highest_score = invent_item.get()->itemScore;
							highest_position = invent_item;
						}
						counter++;
						modded_store.push_back(invent_item);
					}
					else
					{
						if (invent_item.get()->itemScore > score)
						{
							score = invent_item.get()->itemScore;
							position = invent_item;
						}
					}
				}
			}

			if (modded)
			{
				if (counter > 1)
				{
					for (auto &a_modded_store : modded_store)
					{
						if (a_modded_store && a_modded_store.get() && highest_position && highest_position.get())
						{
							if (a_modded_store == highest_position)
							{
								continue;
							}
							else
							{
								a_modded_store.get()->itemScore -= 500000;
							}
						}
					}
				}
				else
				{
					return;
				}
			}
			else if (position && position.get() && score > 0)
			{
				if (!GetBoolVariable(a_actor, "bRBL_IsModdedClaws"))
				{
					a_actor->SetGraphVariableBool("bRBL_IsModdedClaws", true);
				}
				position.get()->itemScore += 500000;
			}
		}
	}

	void OnMeleeHitHook::Mod_CombatInventory_Claws_Reset(RE::Actor *a_actor, RE::CombatController *a_controller)
	{

		if (auto a_invent = a_controller->inventory; a_invent)
		{
			for (auto invent_item : *a_invent->inventoryItems)
			{
				if (invent_item && invent_item.get() && invent_item.get()->item && invent_item.get()->itemScore && invent_item.get()->item->formID 
				&& invent_item.get()->item->formID == 0x1F4)
				{
					if (invent_item.get()->itemScore >= 500000)
					{
						invent_item.get()->itemScore -= 500000;
					}
				}
			}
			a_actor->SetGraphVariableBool("bRBL_IsModdedClaws", false);
		}
	}

	float OnMeleeHitHook::get_offence_chance(RE::Actor *a_actor, float combat_threat_value, RE::Actor *target)
	{
		float score = 0.0f;

		if (a_actor->GetActorRuntimeData().combatController)
		{
			RE::TESCombatStyle *style = a_actor->GetActorRuntimeData().combatController->combatStyle;
			if (style)
			{
				if (combat_threat_value > 0 && style->generalData.offensiveMult > 0)
				{
					score += (style->generalData.offensiveMult) / (1 / combat_threat_value);

					if (!IsMeleeOnly(target) && !target->IsAttacking() && a_actor->GetPosition().GetDistance(target->GetPosition()) <= 512.0f)
					{
						score += style->generalData.offensiveMult;
					}
					if (!GetLOS(target, a_actor) && a_actor->GetPosition().GetDistance(target->GetPosition()) <= 512.0f)
					{
						score += style->generalData.groupOffensiveMult;
					}
					if (GetBoolVariable(target, "Isblocking") && GetStaminaPercentage(target) <= 0.15)
					{
						score += style->generalData.offensiveMult;
					}
					if (GetBoolVariable(target, "IsStaggering") || GetBoolVariable(target, "IsRecoiling") 
					|| target->AsActorState()->GetKnockState() != RE::KNOCK_STATE_ENUM::kNormal)
					{
						score += style->generalData.groupOffensiveMult;
					}
				}
			}
		}

		return score;
	}

	float OnMeleeHitHook::get_defence_chance(RE::Actor *a_actor, float combat_threat_value, RE::Actor *target)
	{
		float score = 0.0f;

		if (a_actor->GetActorRuntimeData().combatController)
		{
			RE::TESCombatStyle *style = a_actor->GetActorRuntimeData().combatController->combatStyle;
			if (style)
			{
				if (combat_threat_value > 0 && style->generalData.defensiveMult > 0)
				{
					score += style->generalData.defensiveMult / combat_threat_value;

					if (GetHealthPercentage(a_actor) <= 0.65 && GetStaminaPercentage(a_actor) >= 0.65)
					{
						score += style->generalData.defensiveMult;
					}

					if (target->IsAttacking() || GetBoolVariable(target, "IsBashing"))
					{
						score += style->generalData.defensiveMult;
					}

					if (GetLOS(target, a_actor) && target->AsActorState()->IsSprinting())
					{
						score += style->generalData.defensiveMult;
					}

					if (GetBoolVariable(a_actor, "IsStaggering") || GetBoolVariable(a_actor, "IsRecoiling") 
					|| a_actor->AsActorState()->GetKnockState() != RE::KNOCK_STATE_ENUM::kNormal)
					{
						score += style->generalData.defensiveMult;
					}
				}
			}
		}
		// score += a_actor->AsActorValueOwner()->GetActorValue(RE::ActorValue::kBlock) / 100.0f;

		return score;
	}

	float OnMeleeHitHook::get_skirmish_chance(RE::Actor *a_actor, float combat_threat_value, RE::Actor *target)
	{
		float score = 0.0f;

		if (a_actor->GetActorRuntimeData().combatController)
		{
			RE::TESCombatStyle *style = a_actor->GetActorRuntimeData().combatController->combatStyle;
			if (style)
			{
				if (combat_threat_value > 0 && style->closeRangeData.circleMult > 0)
				{
					score += (style->closeRangeData.circleMult + style->longRangeData.strafeMult + style->generalData.avoidThreatChance) / combat_threat_value;
                    
					if (GetStaminaPercentage(a_actor) < 0.5 && GetHealthPercentage(a_actor) > 0.65)
					{
						score += style->closeRangeData.fallbackMult;
					}
					if (IsCasting(target) || GetBoolVariable(target, "IsShouting"))
					{
						score += style->closeRangeData.circleMult;
					}
					if (a_actor->GetPosition().GetDistance(target->GetPosition()) > 512.0f && GetStaminaPercentage(target) <= 0.20)
					{
						score += style->closeRangeData.flankDistanceMult;
					}
					if (GetStaminaPercentage(a_actor) <= 0.2 && GetLOS(target, a_actor))
					{
						score += style->closeRangeData.circleMult;
					}
				}
			}
		}
		// score += a_actor->AsActorValueOwner()->GetActorValue(RE::ActorValue::kBlock) / 100.0f;

		return score;
	}

	void OnMeleeHitHook::RandomizeStance(RE::Actor *a_actor){

		auto i = GetSingleton()->GenerateRandomInt(0, 3);

		switch (i)
		{
		case 0:
			a_actor->SetGraphVariableInt("iNSAI_Stance", 0);
			GetSingleton()->UpdateStanceBuffs(a_actor, "Wolf");
			break;

		case 1:
			if (!a_actor->HasKeywordString("NSAI_StanceExclude_Cat"))
			{
				a_actor->SetGraphVariableInt("iNSAI_Stance", 1);
				UpdateStanceBuffs(a_actor, "Cat");
			}
			break;

		case 2:
			if (!a_actor->HasKeywordString("NSAI_StanceExclude_Stag"))
			{
				a_actor->SetGraphVariableInt("iNSAI_Stance", 2);
				UpdateStanceBuffs(a_actor, "Stag");
			}
			break;

		case 3:
			if (!a_actor->HasKeywordString("NSAI_StanceExclude_Bear"))
			{
				a_actor->SetGraphVariableInt("iNSAI_Stance", 3);
				UpdateStanceBuffs(a_actor, "Bear");
			}
			break;
		}
	}

	void OnMeleeHitHook::UpdateStanceBuffs(RE::Actor *a_actor, std::string e_id)
	{
		const auto H = RE::TESDataHandler::GetSingleton();
		const auto BearStance = H->LookupForm<RE::SpellItem>(0x800, "StancesNG.esp");
		const auto StagStance = H->LookupForm<RE::SpellItem>(0x801, "StancesNG.esp");
		const auto CatStance = H->LookupForm<RE::SpellItem>(0x802, "StancesNG.esp");
		const auto WolfStance = H->LookupForm<RE::SpellItem>(0x813, "NPCStanceAI.esp");

		if(BearStance && StagStance && CatStance && WolfStance)
		{
			switch (hash(e_id.c_str(), e_id.size()))
			{
			case "Bear"_h:
				if (!a_actor->HasSpell(BearStance))
				{
					a_actor->AddSpell(BearStance);
				}
				a_actor->RemoveSpell(StagStance);
				a_actor->RemoveSpell(CatStance);
				a_actor->RemoveSpell(WolfStance);
				break;

			case "Stag"_h:
				if (!a_actor->HasSpell(StagStance))
				{
					a_actor->AddSpell(StagStance);
				}
				a_actor->RemoveSpell(BearStance);
				a_actor->RemoveSpell(CatStance);
				a_actor->RemoveSpell(WolfStance);
				break;

			case "Cat"_h:
				if (!a_actor->HasSpell(CatStance))
				{
					a_actor->AddSpell(CatStance);
				}
				a_actor->RemoveSpell(BearStance);
				a_actor->RemoveSpell(StagStance);
				a_actor->RemoveSpell(WolfStance);
				break;

			case "Wolf"_h:
				if (!a_actor->HasSpell(WolfStance))
				{
					a_actor->AddSpell(WolfStance);
				}
				if (a_actor != RE::PlayerCharacter::GetSingleton())
				{
					a_actor->RemoveSpell(BearStance);
					a_actor->RemoveSpell(StagStance);
					a_actor->RemoveSpell(CatStance);
				}
				break;

			case "Reset"_h:
				if (a_actor->HasSpell(WolfStance))
				{
					a_actor->RemoveSpell(WolfStance);
				}
				break;
			}
		}
	}

	bool OnMeleeHitHook::AssessStanceAI(RE::Actor *a_actor, std::string e_id)
	{
		bool result = false;

		switch (hash(e_id.c_str(), e_id.size()))
		{
		case "Bear"_h:
			
			break;

		case "Stag"_h:
			
			break;

		case "Cat"_h:
			
			break;

		case "Wolf"_h:
			
			break;
		}

		return result;
	}

	RE::Actor *OnMeleeHitHook::GetCombatTarget(RE::Actor *a_actor)
	{
		if (auto t_handle = a_actor->GetActorRuntimeData().currentCombatTarget; t_handle)
		{
			if (auto t_ptr = t_handle.get(); t_ptr)
			{
				return t_ptr.get();
			}
		}

		return nullptr;
	}

	void OnMeleeHitHook::Update(RE::Actor* a_actor, [[maybe_unused]] float a_delta)
	{
		if (a_actor->GetActorRuntimeData().currentProcess && a_actor->GetActorRuntimeData().currentProcess->InHighProcess() && a_actor->Is3DLoaded()){

			if(a_actor->IsInCombat() && isHumanoid(a_actor) && IsMeleeOnly(a_actor)){

				if (!GetBoolVariable(a_actor, "bNSAI_Update"))
				{
					if (const auto CTarget = GetCombatTarget(a_actor); CTarget)
					{
						const auto personal_threat = get_personal_threatRatio(a_actor, CTarget);
						const auto group_threat = get_group_threatRatio(a_actor, CTarget);
						const auto personal_survival = get_personal_survivalRatio(a_actor, CTarget);

						if (personal_threat > 0 && group_threat > 0 && personal_survival > 0)
						{
							if (!a_actor->HasKeywordString("NSAI_StanceExclude_All"))
							{
								auto tactic = std::min({personal_threat, group_threat, personal_survival});

								if (tactic == personal_threat)
								{
									const auto offence_tendency = get_offence_chance(a_actor, personal_threat, CTarget);
									const auto defence_tendency = get_defence_chance(a_actor, personal_threat, CTarget);
									const auto skirmish_tendency = get_skirmish_chance(a_actor, personal_threat, CTarget);

									auto decision = std::max({offence_tendency, defence_tendency, skirmish_tendency});

									if (decision == offence_tendency)
									{
										if (!a_actor->HasKeywordString("NSAI_StanceExclude_Bear"))
										{
											a_actor->SetGraphVariableInt("iNSAI_Stance", 3);
											UpdateStanceBuffs(a_actor, "Bear");
										}
										else
										{
											a_actor->SetGraphVariableInt("iNSAI_Stance", 0);
											UpdateStanceBuffs(a_actor, "Wolf");
										}
									}
									else if (decision == defence_tendency)
									{

										if (!a_actor->HasKeywordString("NSAI_StanceExclude_Stag"))
										{
											a_actor->SetGraphVariableInt("iNSAI_Stance", 2);
											UpdateStanceBuffs(a_actor, "Stag");
										}
										else
										{
											a_actor->SetGraphVariableInt("iNSAI_Stance", 0);
											UpdateStanceBuffs(a_actor, "Wolf");
										}

									}else{

										if (!a_actor->HasKeywordString("NSAI_StanceExclude_Cat"))
										{
											a_actor->SetGraphVariableInt("iNSAI_Stance", 1);
											UpdateStanceBuffs(a_actor, "Cat");
										}
										else
										{
											a_actor->SetGraphVariableInt("iNSAI_Stance", 0);
											UpdateStanceBuffs(a_actor, "Wolf");
										}
									}
								}
								else if (tactic == group_threat)
								{
									const auto offence_tendency = get_offence_chance(a_actor, group_threat, CTarget);
									const auto defence_tendency = get_defence_chance(a_actor, group_threat, CTarget);
									const auto skirmish_tendency = get_skirmish_chance(a_actor, group_threat, CTarget);

									auto decision = std::max({offence_tendency, defence_tendency, skirmish_tendency});

									if (decision == offence_tendency)
									{
										a_actor->SetGraphVariableInt("iNSAI_Stance", 0);
										UpdateStanceBuffs(a_actor, "Wolf");
									}
									else if (decision == defence_tendency)
									{

										if (!a_actor->HasKeywordString("NSAI_StanceExclude_Stag"))
										{
											a_actor->SetGraphVariableInt("iNSAI_Stance", 2);
											UpdateStanceBuffs(a_actor, "Stag");
										}
										else
										{
											a_actor->SetGraphVariableInt("iNSAI_Stance", 0);
											UpdateStanceBuffs(a_actor, "Wolf");
										}

									}else{

										if (!a_actor->HasKeywordString("NSAI_StanceExclude_Cat"))
										{
											a_actor->SetGraphVariableInt("iNSAI_Stance", 1);
											UpdateStanceBuffs(a_actor, "Cat");
										}
									}
								}
								else if (tactic == personal_survival)
								{
									const auto offence_tendency = get_offence_chance(a_actor, personal_threat, CTarget);
									const auto defence_tendency = get_defence_chance(a_actor, personal_threat, CTarget);
									const auto skirmish_tendency = get_skirmish_chance(a_actor, personal_threat, CTarget);

									auto decision = std::max({offence_tendency, defence_tendency, skirmish_tendency});

									if (decision == offence_tendency)
									{
										if (!a_actor->HasKeywordString("NSAI_StanceExclude_Bear"))
										{
											a_actor->SetGraphVariableInt("iNSAI_Stance", 3);
											UpdateStanceBuffs(a_actor, "Bear");
										}
										else
										{
											a_actor->SetGraphVariableInt("iNSAI_Stance", 0);
											UpdateStanceBuffs(a_actor, "Wolf");
										}
									}
									else if (decision == defence_tendency)
									{

										if (!a_actor->HasKeywordString("NSAI_StanceExclude_Stag"))
										{
											a_actor->SetGraphVariableInt("iNSAI_Stance", 2);
											UpdateStanceBuffs(a_actor, "Stag");
										}
										else
										{
											a_actor->SetGraphVariableInt("iNSAI_Stance", 0);
											UpdateStanceBuffs(a_actor, "Wolf");
										}
									}
									else
									{

										if (!a_actor->HasKeywordString("NSAI_StanceExclude_Cat"))
										{
											a_actor->SetGraphVariableInt("iNSAI_Stance", 1);
											UpdateStanceBuffs(a_actor, "Cat");
										}
										else
										{
											a_actor->SetGraphVariableInt("iNSAI_Stance", 0);
											UpdateStanceBuffs(a_actor, "Wolf");
										}
									}
								}
								
								a_actor->SetGraphVariableBool("bNSAI_Update", true);
								GetSingleton()->RegisterforUpdate(a_actor, std::make_tuple(nullptr, std::chrono::steady_clock::now(), 3000ms, "NSAI_Stance_Update"));
							}
						}
					}
				}else
				{
					GetSingleton()->Process_Updates(a_actor, std::chrono::steady_clock::now());
				}
			}	
		}
	}

	void OnMeleeHitHook::Process_Updates(RE::Actor *a_actor, std::chrono::steady_clock::time_point time_now)
	{
		if (!a_actor)
		{
			return;
		}

		const auto &it = _Timer.find(a_actor);

		if (it != _Timer.end())
		{
			if (!it->second.empty())
			{
				for (auto data : it->second)
				{
					RE::MagicCaster *caster = nullptr;
					std::chrono::steady_clock::time_point time_initial;
					std::chrono::milliseconds time_required;
					std::string function;
					std::tie(caster, time_initial, time_required, function) = data;

					if (duration_cast<std::chrono::milliseconds>(time_now - time_initial).count() >= time_required.count())
					{
						auto H = RE::TESDataHandler::GetSingleton();
						switch (hash(function.c_str(), function.size()))
						{
						case "NSAI_Stance_Update"_h:
							a_actor->SetGraphVariableBool("bNSAI_Update", false);
							break;

						default:
							break;
						}
						std::vector<std::tuple<RE::MagicCaster *, std::chrono::steady_clock::time_point, std::chrono::milliseconds, std::string>>::iterator position = std::find(it->second.begin(), it->second.end(), data);
						if (position != it->second.end())
						{
							it->second.erase(position);
						}
					}
				}
			}
			else
			{
				_Timer.erase(it);
			}
		}
	}

	// void OnMeleeHitHook::init()
	// {
	// 	_precision_API = reinterpret_cast<PRECISION_API::IVPrecision1*>(PRECISION_API::RequestPluginAPI());
	// 	if (_precision_API) {
	// 		_precision_API->AddPostHitCallback(SKSE::GetPluginHandle(), PrecisionWeaponsCallback_Post);
	// 		logger::info("Enabled compatibility with Precision");
	// 	}
	// }

	// void OnMeleeHitHook::PrecisionWeaponsCallback_Post(const PRECISION_API::PrecisionHitData& a_precisionHitData, const RE::HitData& a_hitdata)
	// {
	// 	if (!a_precisionHitData.target || !a_precisionHitData.target->Is(RE::FormType::ActorCharacter)) {
	// 		return;
	// 	}
	// 	return;
	// }

	void Settings::Load(){
		constexpr auto path = "Data\\SKSE\\Plugins\\NPCStanceAI.ini";

		CSimpleIniA ini;
		ini.SetUnicode();

		ini.LoadFile(path);

		general.Load(ini);

		// include_spells_mods.Load(ini);
		// include_spells_keywords.Load(ini);
		// exclude_spells_mods.Load(ini);
		// exclude_spells_keywords.Load(ini);

		ini.SaveFile(path);
	}

	

	void Settings::General_Settings::Load(CSimpleIniA &a_ini)
	{
		static const char *section = "General_Settings";

		auto DS = GetSingleton();

		DS->general.fNSAI_IncludePlayer_Var = static_cast<float>(a_ini.GetDoubleValue(section, "fNSAI_IncludePlayer_Var", DS->general.fNSAI_IncludePlayer_Var));

		DS->general.iNeutralStanceKey = static_cast<int>(a_ini.GetLongValue(section, "iNeutralStanceKey", DS->general.iNeutralStanceKey));

		DS->general.iMidStanceKey = static_cast<int>(a_ini.GetLongValue(section, "iMidStanceKey", DS->general.iMidStanceKey));

		a_ini.SetDoubleValue(section, "fNSAI_IncludePlayer_Var", DS->general.fNSAI_IncludePlayer_Var, ";If set to 1, the player will also use this mod's stances and gain their benefits/drawbacks.");

		a_ini.SetLongValue(section, "iNeutralStanceKey", DS->general.iNeutralStanceKey, ";Sync this button/key to the Neutral Stance Key in StanceNG so the VFX are played.");

		a_ini.SetLongValue(section, "iMidStanceKey", DS->general.iMidStanceKey, ";Sync this button/key to the Mid Stance Key, with bUseCycling enabled in StanceNG, so the Neutral VFX status is updated.");

		if (const auto NSAI_IncludePlayer_Var = skyrim_cast<RE::TESGlobal *>(RE::TESDataHandler::GetSingleton()->LookupForm(0x810, "NPCStanceAI.esp")); NSAI_IncludePlayer_Var)
		{
			NSAI_IncludePlayer_Var->value = DS->general.fNSAI_IncludePlayer_Var;
		}
	}

	void Settings::Include_AllSpells_withKeywords::Load(CSimpleIniA &a_ini)
	{
		static const char *section = "Include_AllSpells_withKeywords";

		auto DS = GetSingleton();

		DS->include_spells_keywords.inc_keywords_joined = a_ini.GetValue(section, "inc_keywords", DS->include_spells_keywords.inc_keywords_joined.c_str());

		std::istringstream f(DS->include_spells_keywords.inc_keywords_joined);
		std::string s;
		while (getline(f, s, '|'))
		{
			DS->include_spells_keywords.inc_keywords.push_back(s);
		}

		a_ini.SetValue(section, "inc_keywords", DS->include_spells_keywords.inc_keywords_joined.c_str(), ";Enter keywords for which all associated spells are included. Seperate keywords with | ");
	}

	void Settings::Include_AllSpells_inMods::Load(CSimpleIniA& a_ini){
		static const char* section = "Include_AllSpells_inMods";

		auto DS = GetSingleton();

		DS->include_spells_mods.inc_mods_joined = a_ini.GetValue(section, "inc_mods", DS->include_spells_mods.inc_mods_joined.c_str());

		std::istringstream f(DS->include_spells_mods.inc_mods_joined);
		std::string  s;
		while (getline(f, s, '|')) {
			DS->include_spells_mods.inc_mods.push_back(s);
		}

		a_ini.SetValue(section, "inc_mods", DS->include_spells_mods.inc_mods_joined.c_str(), ";Enter Mod Names of which all spells within are included. Seperate names with | ");
		//
	}

	void Settings::Exclude_AllSpells_withKeywords::Load(CSimpleIniA& a_ini)
	{
		static const char* section = "Exclude_AllSpells_withKeywords";

		auto DS = GetSingleton();

		DS->exclude_spells_keywords.exc_keywords_joined = a_ini.GetValue(section, "exc_keywords", DS->exclude_spells_keywords.exc_keywords_joined.c_str());

		std::istringstream f(DS->exclude_spells_keywords.exc_keywords_joined);
		std::string  s;
		while (getline(f, s, '|')) {
			DS->exclude_spells_keywords.exc_keywords.push_back(s);
		}

		a_ini.SetValue(section, "exc_keywords", DS->exclude_spells_keywords.exc_keywords_joined.c_str(), ";Enter keywords for which all associated spells are excluded. Seperate keywords with | ");
	}

	void Settings::Exclude_AllSpells_inMods::Load(CSimpleIniA &a_ini)
	{
		static const char *section = "Exclude_AllSpells_inMods";

		auto DS = GetSingleton();

		DS->exclude_spells_mods.exc_mods_joined = a_ini.GetValue(section, "exc_mods", DS->exclude_spells_mods.exc_mods_joined.c_str());

		std::istringstream f(DS->exclude_spells_mods.exc_mods_joined);
		std::string s;
		while (getline(f, s, '|'))
		{
			DS->exclude_spells_mods.exc_mods.push_back(s);
		}

		a_ini.SetValue(section, "exc_mods", DS->exclude_spells_mods.exc_mods_joined.c_str(), ";Enter Mod Names of which all spells within are excluded. Seperate names with | ");
		//
	}


}
