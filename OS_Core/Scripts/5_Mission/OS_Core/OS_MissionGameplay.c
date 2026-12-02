modded class MissionGameplay
{
	override void OnInit()
	{
		super.OnInit();
		OS_Client.Start();
	}

	override void OnMissionFinish()
	{
		if (OS_Client.Get())
			OS_Client.Get().OnMissionFinish();
		super.OnMissionFinish();
	}

	override void OnUpdate(float timeslice)
	{
		super.OnUpdate(timeslice);

		if (OS_Client.Get())
			OS_Client.Get().OnFrame();

		if (OS_Keys.Pressed("UAOSHudToggle") && !g_Game.GetUIManager().GetMenu() && OS_Client.Get())
			OS_Client.Get().GetHud().ToggleHidden();

		// klávesy jen když není otevřené žádné jiné menu (inventář, chat...)
		if (g_Game.GetUIManager().GetMenu() || !g_Game.GetPlayer())
			return;

		if (OS_Keys.Pressed("UAOSTraderMenu"))
			OS_Client.Get().RequestTrader();

		if (OS_Keys.Pressed("UAOSFarmMenu"))
			OS_Client.Get().RequestFarm();

		if (OS_Keys.Pressed("UAOSGarageMenu"))
			OS_Client.Get().RequestPersonalGarage();

		if (OS_Keys.Pressed("UAOSGroupMenu"))
			OS_Client.Get().RequestGroup();

		if (OS_Keys.Pressed("UAOSAdminMenu"))
			OS_Client.Get().RequestAdmin();

		if (OS_Keys.Pressed("UAOSEmoteMenu") && OS_Client.Get())
			OS_Client.Get().OpenEmotes();

		if (OS_Keys.Pressed("UAOSSkillsMenu"))
			OS_Client.SendToServer(OS_RPC_SKILLS_OPEN);

		if (OS_Keys.Pressed("UAOSFreecam") && OS_ClientAdmin.IsAdmin && OS_Client.Get())
			OS_Client.Get().GetFreecam().Toggle();

#ifndef LBmaster_Groups
		// s LBmaster Advanced Groups otevírá mapu na M jeho mód
		if (OS_Keys.Pressed("UAOSMap") && OS_ClientZones.MapWithoutItem)
			OS_OpenMap();
#endif
	}

	//! mapa bez mapy v inventáři (PvP.json: MapWithoutItem)
	protected void OS_OpenMap()
	{
		PlayerBase player = PlayerBase.Cast(g_Game.GetPlayer());
		if (!player || !player.IsAlive() || player.IsUnconscious() || player.IsRestrained())
			return;
		if (g_Game.GetUIManager().IsMenuOpen(MENU_MAP))
			return;

		if (g_Game.GetUIManager().EnterScriptedMenu(MENU_MAP, null))
		{
			MapMenu.s_OS_OpenedByKey = true;
			MapMenu.s_OS_OpenedAt = g_Game.GetTickTime();
			AddActiveInputExcludes({"map"});
			AddActiveInputRestriction(EInputRestrictors.MAP);
		}
	}
}
