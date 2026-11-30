// Akce u dílů stavby (klávesa F při pohledu na díl).

//! nastavení pro akce u klienta (nástroje) - posílá server spolu s materiály
class OS_BBClientTools
{
	static ref array<string> Tools = new array<string>;
	static bool DismantleNeedsTool = true;

	static void Set(string tools, bool dismantleNeedsTool)
	{
		Tools.Clear();
		array<string> parts = new array<string>;
		tools.Split("|", parts);
		foreach (string part : parts)
		{
			string t = part;
			t.TrimInPlace();
			if (t != "")
				Tools.Insert(t);
		}
		DismantleNeedsTool = dismantleNeedsTool;
	}

	static bool IsTool(EntityAI item)
	{
		if (!item)
			return false;
		if (Tools.Count() == 0)
			return item.IsKindOf("Hammer") || item.IsKindOf("Hatchet");
		foreach (string t : Tools)
		{
			if (item.IsKindOf(t))
				return true;
		}
		return false;
	}
}

class OS_BBActionUtil
{
	static OS_BB_Base Part(ActionTarget target)
	{
		if (!target)
			return null;
		OS_BB_Base part = OS_BB_Base.Cast(target.GetObject());
		if (!part)
			part = OS_BB_Base.Cast(target.GetParent());
		return part;
	}

	static OS_BBServer Server()
	{
		if (!OS_Server.Get())
			return null;
		return OS_Server.Get().BB();
	}

	static int TierCount()
	{
		if (OS_BBClient.TierNames.Count() > 0)
			return OS_BBClient.TierNames.Count();
		return 4;
	}

	static string TierName(int tier)
	{
		int index = tier - 1;
		if (index >= 0 && index < OS_BBClient.TierNames.Count())
			return OS_BBClient.TierNames[index];
		return tier.ToString();
	}
}

// ---------------------------------------------------------------- postavit / vylepšit

class ActionOSBBBuild : ActionInteractBase
{
	protected string m_OSText;

	void ActionOSBBBuild()
	{
		m_CommandUID = DayZPlayerConstants.CMD_ACTIONMOD_INTERACTONCE;
		m_StanceMask = DayZPlayerConstants.STANCEMASK_ERECT | DayZPlayerConstants.STANCEMASK_CROUCH;
		m_Text = "Postavit";
	}

	override string GetText()
	{
		if (m_OSText != "")
			return m_OSText;
		return OS_T("Postavit");
	}

	override void CreateConditionComponents()
	{
		m_ConditionItem = new CCINone;
		m_ConditionTarget = new CCTCursor;
	}

	override bool ActionCondition(PlayerBase player, ActionTarget target, ItemBase item)
	{
		OS_BB_Base part = OS_BBActionUtil.Part(target);
		if (!part || !OS_BBClientTools.IsTool(player.GetItemInHands()))
			return false;
		int next = part.OS_GetTier() + 1;
		if (next > OS_BBActionUtil.TierCount())
			return false;
		if (part.OS_IsPlan())
			m_OSText = OS_F("Postavit: %1", OS_BBActionUtil.TierName(next));
		else
			m_OSText = OS_F("Vylepsit na: %1", OS_BBActionUtil.TierName(next));
		return IsInReach(player, target, UAMaxDistances.DEFAULT);
	}

	override void OnExecuteServer(ActionData action_data)
	{
		OS_BBServer server = OS_BBActionUtil.Server();
		if (server)
			server.Build(action_data.m_Player, OS_BBActionUtil.Part(action_data.m_Target));
	}
}

// ---------------------------------------------------------------- dveře

class ActionOSBBDoor : ActionInteractBase
{
	protected string m_OSText;

	void ActionOSBBDoor()
	{
		m_CommandUID = DayZPlayerConstants.CMD_ACTIONMOD_OPENDOORFW;
		m_StanceMask = DayZPlayerConstants.STANCEMASK_ERECT | DayZPlayerConstants.STANCEMASK_CROUCH;
		m_Text = "Otevrit dvere";
	}

	override string GetText()
	{
		if (m_OSText != "")
			return m_OSText;
		return OS_T("Otevrit dvere");
	}

	override void CreateConditionComponents()
	{
		m_ConditionItem = new CCINone;
		m_ConditionTarget = new CCTCursor;
	}

	override bool ActionCondition(PlayerBase player, ActionTarget target, ItemBase item)
	{
		OS_BB_Base part = OS_BBActionUtil.Part(target);
		if (!part || !part.OS_HasDoor() || part.OS_IsPlan())
			return false;
		if (part.OS_IsDoorOpen())
			m_OSText = OS_T("Zavrit dvere");
		else
			m_OSText = OS_T("Otevrit dvere");
		return IsInReach(player, target, UAMaxDistances.DEFAULT);
	}

	override void OnExecuteServer(ActionData action_data)
	{
		OS_BBServer server = OS_BBActionUtil.Server();
		if (server)
			server.ToggleDoor(action_data.m_Player, OS_BBActionUtil.Part(action_data.m_Target));
	}
}

// ---------------------------------------------------------------- rozebrat

class ActionOSBBDismantle : ActionInteractBase
{
	void ActionOSBBDismantle()
	{
		m_CommandUID = DayZPlayerConstants.CMD_ACTIONMOD_INTERACTONCE;
		m_StanceMask = DayZPlayerConstants.STANCEMASK_ERECT | DayZPlayerConstants.STANCEMASK_CROUCH;
		m_Text = "Rozebrat";
	}

	override string GetText()
	{
		return OS_T("Rozebrat");
	}

	override void CreateConditionComponents()
	{
		m_ConditionItem = new CCINone;
		m_ConditionTarget = new CCTCursor;
	}

	override bool ActionCondition(PlayerBase player, ActionTarget target, ItemBase item)
	{
		OS_BB_Base part = OS_BBActionUtil.Part(target);
		if (!part)
			return false;
		// plán jde zrušit se stavebním plánem v ruce, postavený díl nástrojem
		EntityAI hands = player.GetItemInHands();
		if (part.OS_IsPlan())
		{
			if (!OS_BB_Plan.Cast(hands) && !OS_BBClientTools.IsTool(hands))
				return false;
		}
		else if (OS_BBClientTools.DismantleNeedsTool && !OS_BBClientTools.IsTool(hands))
		{
			return false;
		}
		return IsInReach(player, target, UAMaxDistances.DEFAULT);
	}

	override void OnExecuteServer(ActionData action_data)
	{
		OS_BBServer server = OS_BBActionUtil.Server();
		if (server)
			server.Dismantle(action_data.m_Player, OS_BBActionUtil.Part(action_data.m_Target));
	}
}

modded class ActionConstructor
{
	override void RegisterActions(TTypenameArray actions)
	{
		super.RegisterActions(actions);
		actions.Insert(ActionOSBBBuild);
		actions.Insert(ActionOSBBDoor);
		actions.Insert(ActionOSBBDismantle);
	}
}

modded class PlayerBase
{
	override void SetActions(out TInputActionMap InputActionMap)
	{
		super.SetActions(InputActionMap);
		AddAction(ActionOSBBBuild, InputActionMap);
		AddAction(ActionOSBBDoor, InputActionMap);
		AddAction(ActionOSBBDismantle, InputActionMap);
	}
}
