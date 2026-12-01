// Uvítací zpráva, pravidelná oznámení a kill feed.

class OS_ServerMessages
{
	ref OS_MessagesConfig m_Cfg;
	protected float m_BroadcastTimer;
	protected int m_BroadcastIndex;

	void OS_ServerMessages()
	{
		OS_MessagesConfig defaults = new OS_MessagesConfig();
		defaults.FillDefaults();
		m_Cfg = defaults;
		string cfgPath = OS_ConfigFile.Prepare("Messages.json");
		string cfgErr;
		if (!FileExist(cfgPath))
		{
			OS_ConfigFile.Created(cfgPath, JsonFileLoader<OS_MessagesConfig>.SaveFile(cfgPath, m_Cfg, cfgErr), cfgErr);
		}
		else
		{
			OS_MessagesConfig cfgFresh = new OS_MessagesConfig();
			if (JsonFileLoader<OS_MessagesConfig>.LoadFile(cfgPath, cfgFresh, cfgErr) && cfgFresh)
			{
				m_Cfg = cfgFresh;
				OS_ConfigFile.Loaded(cfgPath);
			}
			else
			{
				OS_ConfigFile.Failed(cfgPath, cfgErr);
			}
		}
	}

	void OnConnect(PlayerBase player)
	{
		if (m_Cfg.WelcomeTitle != "" || m_Cfg.WelcomeText != "")
			OS_Util.Notify(player, OS_T(m_Cfg.WelcomeTitle), OS_T(m_Cfg.WelcomeText), m_Cfg.WelcomeSeconds);
	}

	void OnTick(float deltaTime)
	{
		if (m_Cfg.BroadcastIntervalMinutes <= 0 || !m_Cfg.Broadcasts || m_Cfg.Broadcasts.Count() == 0)
			return;

		m_BroadcastTimer += deltaTime;
		if (m_BroadcastTimer < m_Cfg.BroadcastIntervalMinutes * 60)
			return;

		m_BroadcastTimer = 0;
		if (m_BroadcastIndex >= m_Cfg.Broadcasts.Count())
			m_BroadcastIndex = 0;

		OS_Util.ChatAll(OS_T(m_Cfg.Broadcasts[m_BroadcastIndex]));
		m_BroadcastIndex++;
	}

	void OnPlayerKilled(PlayerBase victim, PlayerBase killerPlayer, Object killer)
	{
		if (!m_Cfg.KillFeed)
			return;

		string victimName = OS_Util.PlayerName(victim);
		string msg;

		if (killerPlayer && killerPlayer != victim)
			msg = OS_F("%1 byl zabit hracem %2", victimName, OS_Util.PlayerName(killerPlayer));
		else if (ZombieBase.Cast(killer))
			msg = OS_F("%1 byl zabit zombiky", victimName);
		else
			msg = OS_F("%1 zemrel", victimName);

		OS_Util.ChatAll(msg);
	}
}
