// Airdropy: bedna pomalu padá (padák), po dopadu kouř a stráže, oznámení v chatu a značka na mapě.

class OS_ActiveAirdrop
{
	EntityAI Crate;
	string Name;
	vector Target;          // místo dopadu
	float Height;           // aktuální výška nad zemí
	bool Landed;
	float LandedAt;
}

//! letadlo na cestě k cíli (bedna zatím neexistuje)
class OS_AirdropPlane
{
	string Name;
	vector Target;          // místo dopadu (na zemi)
	vector Start;           // kde letadlo začalo (výška = letová hladina nad cílem)
	float Yaw;              // směr letu ve stupních (0 = sever)
	float StartTime;
	float DropTime;
}

class OS_ServerAirdrops
{
	protected static const string CFG_FILE = "Airdrops.json";

	ref OS_AirdropConfig m_Cfg;
	protected ref array<ref OS_ActiveAirdrop> m_Active = new array<ref OS_ActiveAirdrop>;
	protected ref array<ref OS_AirdropPlane> m_Planes = new array<ref OS_AirdropPlane>;
	protected float m_NextDrop;
	protected float m_Timer;

	void OS_ServerAirdrops()
	{
		OS_AirdropConfig defaults = new OS_AirdropConfig();
		defaults.FillDefaults();
		m_Cfg = defaults;
		string cfgPath = OS_ConfigFile.Prepare(CFG_FILE);
		string cfgErr;
		if (!FileExist(cfgPath))
		{
			OS_ConfigFile.Created(cfgPath, JsonFileLoader<OS_AirdropConfig>.SaveFile(cfgPath, m_Cfg, cfgErr), cfgErr);
		}
		else
		{
			OS_AirdropConfig cfgFresh = new OS_AirdropConfig();
			if (JsonFileLoader<OS_AirdropConfig>.LoadFile(cfgPath, cfgFresh, cfgErr) && cfgFresh)
			{
				m_Cfg = cfgFresh;
				OS_ConfigFile.Loaded(cfgPath);
			}
			else
			{
				OS_ConfigFile.Failed(cfgPath, cfgErr);
			}
		}
		if (!m_Cfg.Locations)
			m_Cfg.Locations = new array<ref OS_AirdropLocation>;
		if (!m_Cfg.LootTables)
			m_Cfg.LootTables = new array<ref OS_AirdropLoot>;
		ScheduleNext();
	}

	protected void ScheduleNext()
	{
		float minutes = Math.Max(1, m_Cfg.IntervalMinutes) * Math.RandomFloatInclusive(0.75, 1.25);
		m_NextDrop = g_Game.GetTickTime() + minutes * 60;
	}

	//! pro mapu klientů
	void FillMap(array<string> names, array<float> xs, array<float> zs)
	{
		if (!m_Cfg.Enabled || !m_Cfg.ShowOnMap)
			return;
		foreach (OS_AirdropPlane plane : m_Planes)
		{
			names.Insert(OS_F("Airdrop: %1", OS_T(plane.Name)));
			xs.Insert(plane.Target[0]);
			zs.Insert(plane.Target[2]);
		}
		foreach (OS_ActiveAirdrop drop : m_Active)
		{
			if (!drop || !drop.Crate)
				continue;
			names.Insert(OS_F("Airdrop: %1", OS_T(drop.Name)));
			xs.Insert(drop.Target[0]);
			zs.Insert(drop.Target[2]);
		}
	}

	protected void RefreshMaps()
	{
		if (OS_Server.Get() && OS_Server.Get().m_PvP)
			OS_Server.Get().m_PvP.BroadcastZones();
	}

	// ------------------------------------------------------------ shození

	//! náhodné místo z Locations
	bool DropRandom()
	{
		if (m_Cfg.Locations.Count() == 0)
		{
			Print(OS_TAG + "AIRDROP: v Airdrops.json nejsou zadna mista (Locations)");
			return false;
		}
		OS_AirdropLocation loc = m_Cfg.Locations.GetRandomElement();
		float angle = Math.RandomFloat(0, Math.PI2);
		float dist = Math.RandomFloat(0, loc.Radius);
		float x = loc.X + Math.Cos(angle) * dist;
		float z = loc.Z + Math.Sin(angle) * dist;
		return DropAt(OS_T(loc.Name), x, z);
	}

	bool DropAt(string name, float x, float z)
	{
		vector ground = OS_Util.GroundPos(x, z);
		int gx = Math.Round(x / 100);
		int gz = Math.Round(z / 100);
		if (m_Cfg.UsePlane && m_Cfg.PlaneSpeed > 1)
		{
			LaunchPlane(name, ground);
			if (m_Cfg.AnnounceInChat)
				OS_Util.ChatAll(OS_F("Letadlo s airdropem leti na: %1 (mapa, ctverec %2 / %3). Pozor na straze!", name, gx.ToString(), gz.ToString()));
			RefreshMaps();
			return true;
		}
		if (!SpawnCrate(name, ground))
			return false;
		if (m_Cfg.AnnounceInChat)
			OS_Util.ChatAll(OS_F("AIRDROP pada: %1 (mapa, ctverec %2 / %3). Pozor na straze!", name, gx.ToString(), gz.ToString()));
		return true;
	}

	// ------------------------------------------------------------ letadlo

	protected void LaunchPlane(string name, vector ground)
	{
		OS_AirdropPlane plane = new OS_AirdropPlane();
		plane.Name = name;
		plane.Target = ground;
		plane.Yaw = Math.RandomFloat(0, 360);
		float dist = Math.Max(300, m_Cfg.PlaneDistance);
		vector dir = YawDir(plane.Yaw);
		vector start = ground - dir * dist;
		start[1] = ground[1] + m_Cfg.DropHeight + 4;
		plane.Start = start;
		plane.StartTime = g_Game.GetTickTime();
		plane.DropTime = plane.StartTime + dist / m_Cfg.PlaneSpeed;
		m_Planes.Insert(plane);
		SendPlane(plane, null);
		Print(OS_TAG + "AIRDROP letadlo -> " + name + " " + ground.ToString());
	}

	static vector YawDir(float yaw)
	{
		float rad = yaw * Math.DEG2RAD;
		return Vector(Math.Sin(rad), 0, Math.Cos(rad));
	}

	//! klient si letadlo vytvoří lokálně a posouvá ho sám (plynulé, bez síťového provozu)
	protected void SendPlane(OS_AirdropPlane plane, PlayerIdentity identity)
	{
		float dist = Math.Max(300, m_Cfg.PlaneDistance);
		ScriptRPC rpc = new ScriptRPC();
		rpc.Write(m_Cfg.PlaneClasses);
		rpc.Write(m_Cfg.PlaneSoundSet);
		rpc.Write(plane.Start);
		float modelYaw = plane.Yaw + m_Cfg.PlaneYawOffset;
		float elapsed = g_Game.GetTickTime() - plane.StartTime;
		float total = dist * 2 / m_Cfg.PlaneSpeed;
		rpc.Write(modelYaw);
		rpc.Write(plane.Yaw);
		rpc.Write(m_Cfg.PlaneSpeed);
		rpc.Write(m_Cfg.PlaneMinAboveGround);
		rpc.Write(elapsed);    // už uletěný čas (hráč, který se připojil později)
		rpc.Write(total);      // celková doba letu
		rpc.Send(null, OS_RPC_AIRDROP_PLANE, true, identity);
	}

	//! po připojení hráče - letadla, která jsou právě ve vzduchu
	void SendPlanes(PlayerBase player)
	{
		if (!player || !player.GetIdentity())
			return;
		foreach (OS_AirdropPlane plane : m_Planes)
		{
			SendPlane(plane, player.GetIdentity());
		}
	}

	protected bool SpawnCrate(string name, vector ground)
	{
		vector start = ground + Vector(0, m_Cfg.DropHeight, 0);
		EntityAI container = EntityAI.Cast(g_Game.CreateObjectEx(m_Cfg.ContainerClass, start, ECE_KEEPHEIGHT | ECE_NOLIFETIME));
		if (!container)
		{
			Print(OS_TAG + "AIRDROP: nepodarilo se vytvorit bednu '" + m_Cfg.ContainerClass + "'");
			return false;
		}

		OS_ActiveAirdrop drop = new OS_ActiveAirdrop();
		drop.Crate = container;
		drop.Name = name;
		drop.Target = ground;
		drop.Height = m_Cfg.DropHeight;
		m_Active.Insert(drop);

		FillLoot(container);
		Print(OS_TAG + "AIRDROP " + name + " na " + ground.ToString());
		RefreshMaps();
		return true;
	}

	//! loot z tabulky podle jména ("" = náhodná tabulka) - používají ho i konvoje
	void FillLootFrom(EntityAI container, string tableName)
	{
		OS_AirdropLoot chosen;
		if (tableName != "")
		{
			foreach (OS_AirdropLoot t : m_Cfg.LootTables)
			{
				if (t && t.Name == tableName)
					chosen = t;
			}
		}
		if (!chosen)
			chosen = PickTable();
		FillLootTable(container, chosen);
	}

	protected void FillLoot(EntityAI container)
	{
		FillLootTable(container, PickTable());
	}

	protected void FillLootTable(EntityAI container, OS_AirdropLoot table)
	{
		if (!table)
			return;
		foreach (OS_AirdropItem entry : table.Items)
		{
			if (!entry || Math.RandomFloat01() > entry.Chance)
				continue;
			array<string> options = new array<string>;
			entry.Items.Split("|", options);
			if (options.Count() == 0)
				continue;
			for (int i = 0; i < Math.Max(1, entry.Count); i++)
			{
				string type = options.GetRandomElement();
				type.TrimInPlace();
				EntityAI item = container.GetInventory().CreateInInventory(type);
				if (!item)
					continue;
				foreach (string attachment : entry.AttachItems)
				{
					item.GetInventory().CreateAttachment(attachment);
				}
			}
		}
	}

	protected OS_AirdropLoot PickTable()
	{
		int total = 0;
		foreach (OS_AirdropLoot t : m_Cfg.LootTables)
		{
			if (t)
				total += Math.Max(0, t.Weight);
		}
		if (total <= 0)
			return null;
		int roll = Math.RandomInt(0, total);
		foreach (OS_AirdropLoot table : m_Cfg.LootTables)
		{
			if (!table)
				continue;
			roll -= Math.Max(0, table.Weight);
			if (roll < 0)
				return table;
		}
		return null;
	}

	protected void OnLanded(OS_ActiveAirdrop drop)
	{
		drop.Landed = true;
		drop.LandedAt = g_Game.GetTickTime();
		drop.Crate.SetPosition(drop.Target);
		drop.Crate.PlaceOnSurface();

		if (m_Cfg.SmokeClass != "")
		{
			Grenade_Base smoke = Grenade_Base.Cast(g_Game.CreateObjectEx(m_Cfg.SmokeClass, drop.Target + Vector(1.5, 0, 1.5), ECE_PLACE_ON_SURFACE));
			if (smoke)
				smoke.ActivateImmediate();
		}

		if (m_Cfg.GuardCount > 0)
			SpawnGuards(drop.Target, m_Cfg.GuardCount);

		if (m_Cfg.AnnounceInChat)
			OS_Util.ChatAll(OS_F("AIRDROP pristal: %1", drop.Name));
	}

	//! stráže u dopadu - vojenští nakažení (doplněk OS_Core_ExpansionAI je nahradí vojáky Expansion AI)
	void SpawnGuards(vector pos, int count)
	{
		array<string> guards = new array<string>;
		m_Cfg.GuardClasses.Split("|", guards);
		for (int i = 0; i < count && guards.Count() > 0; i++)
		{
			float angle = Math.RandomFloat(0, Math.PI2);
			float dist = Math.RandomFloat(8, 25);
			vector guardPos = OS_Util.GroundPos(pos[0] + Math.Cos(angle) * dist, pos[2] + Math.Sin(angle) * dist);
			string guardType = guards.GetRandomElement();
			guardType.TrimInPlace();
			g_Game.CreateObjectEx(guardType, guardPos, ECE_PLACE_ON_SURFACE | ECE_INITAI);
		}
	}

	// ------------------------------------------------------------ běh

	void OnUpdate(float timeslice, int playersOnline)
	{
		// letadla: nad cílem shodí bednu
		for (int p = m_Planes.Count() - 1; p >= 0; p--)
		{
			OS_AirdropPlane plane = m_Planes[p];
			if (g_Game.GetTickTime() < plane.DropTime)
				continue;
			m_Planes.Remove(p);
			if (SpawnCrate(plane.Name, plane.Target) && m_Cfg.AnnounceInChat)
				OS_Util.ChatAll(OS_F("Letadlo shodilo airdrop: %1", plane.Name));
		}

		// pád bedny plynule (každý snímek serveru)
		for (int i = m_Active.Count() - 1; i >= 0; i--)
		{
			OS_ActiveAirdrop drop = m_Active[i];
			if (!drop || !drop.Crate)
			{
				m_Active.Remove(i);
				RefreshMaps();
				continue;
			}
			if (!drop.Landed)
			{
				drop.Height = drop.Height - m_Cfg.FallSpeed * timeslice;
				if (drop.Height <= 0.3)
				{
					OnLanded(drop);
				}
				else
				{
					drop.Crate.SetPosition(drop.Target + Vector(0, drop.Height, 0));
					drop.Crate.SetOrientation(Vector(drop.Height * 3, 0, 0));
				}
				continue;
			}
			if (g_Game.GetTickTime() - drop.LandedAt > m_Cfg.LifetimeMinutes * 60)
			{
				g_Game.ObjectDelete(drop.Crate);
				m_Active.Remove(i);
				RefreshMaps();
			}
		}

		if (!m_Cfg.Enabled)
			return;
		m_Timer += timeslice;
		if (m_Timer < 5)
			return;
		m_Timer = 0;
		if (g_Game.GetTickTime() < m_NextDrop)
			return;
		ScheduleNext();
		if (playersOnline >= m_Cfg.MinPlayers)
			DropRandom();
	}
}
