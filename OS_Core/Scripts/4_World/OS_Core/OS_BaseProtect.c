// Ochrana base: v cizí base (OS base u vlajky) stavět, pokládat stavební sady a rozebírat smí jen
// majitel a jeho skupina. Platí pro vanilla stavby i pro módy postavené na vanilla stavění
// (BaseBuildingPlus apod.). Ničení stavby při raidu (ActionDestroyPart) zůstává.
// Kontrola běží na serveru - klient akci začne, server ji odmítne a hráč dostane zprávu.

class OS_BaseProtect
{
	protected static ref map<string, float> s_LastMsg = new map<string, float>;

	static bool Allowed(PlayerBase player, vector pos, bool dismantle)
	{
		if (!g_Game.IsServer() || !player || !OS_Server.Get() || !OS_Server.Get().m_Bases)
			return true;
		if (OS_Server.Get().m_Bases.CanBuildAt(player, pos, dismantle))
			return true;
		string steamId = OS_Util.SteamId(player);
		float now = g_Game.GetTickTime();
		float last;
		if (!s_LastMsg.Find(steamId, last) || now - last > 4)
		{
			s_LastMsg.Set(steamId, now);
			OS_Util.Notify(player, OS_T("Base"), OS_T("Tady je cizi base - stavet a rozebirat muze jen jeji skupina."), 4);
		}
		return false;
	}

	static vector TargetPos(PlayerBase player, ActionTarget target)
	{
		if (target && target.GetObject())
			return target.GetObject().GetPosition();
		return player.GetPosition();
	}
}

modded class ActionBuildPart
{
	override bool ActionCondition(PlayerBase player, ActionTarget target, ItemBase item)
	{
		if (!super.ActionCondition(player, target, item))
			return false;
		return OS_BaseProtect.Allowed(player, OS_BaseProtect.TargetPos(player, target), false);
	}
}

modded class ActionBuildPartHandsGeneric
{
	override bool ActionCondition(PlayerBase player, ActionTarget target, ItemBase item)
	{
		if (!super.ActionCondition(player, target, item))
			return false;
		return OS_BaseProtect.Allowed(player, OS_BaseProtect.TargetPos(player, target), false);
	}
}

modded class ActionDismantlePart
{
	override bool ActionCondition(PlayerBase player, ActionTarget target, ItemBase item)
	{
		if (!super.ActionCondition(player, target, item))
			return false;
		return OS_BaseProtect.Allowed(player, OS_BaseProtect.TargetPos(player, target), true);
	}
}

// pokládání stavebních sad (plot, věž, BBP kity...) - místo je u hráče
modded class ActionDeployObject
{
	override bool ActionCondition(PlayerBase player, ActionTarget target, ItemBase item)
	{
		if (!super.ActionCondition(player, target, item))
			return false;
		if (!item || !item.IsBasebuildingKit())
			return true;
		return OS_BaseProtect.Allowed(player, player.GetPosition(), false);
	}
}
