// Stavění na serveru: položení plánu, stavba / vylepšení z materiálu, dveře, rozebrání a uložení
// do $profile:OS_Core/BaseBuildingParts.json (po restartu se stavby znovu postaví).

class OS_BBSaved
{
	string Type;
	vector Position;
	float Yaw;
	int Tier;
	string Owner;
	bool Door;
}

class OS_BBData
{
	ref array<ref OS_BBSaved> Parts = new array<ref OS_BBSaved>;
}

class OS_BBServer
{
	protected static const string CFG_FILE = "BaseBuilding.json";
	protected static const string DATA_FILE = "BaseBuildingParts.json";

	ref OS_BBConfig m_Cfg;
	protected ref array<OS_BB_Base> m_Parts = new array<OS_BB_Base>;
	protected bool m_Loaded;
	protected bool m_Dirty;
	protected float m_SaveTimer;

	void OS_BBServer()
	{
		OS_BBConfig defaults = new OS_BBConfig();
		defaults.FillDefaults();
		m_Cfg = defaults;
		string cfgPath = OS_ConfigFile.Prepare(CFG_FILE);
		string cfgErr;
		if (!FileExist(cfgPath))
		{
			OS_ConfigFile.Created(cfgPath, JsonFileLoader<OS_BBConfig>.SaveFile(cfgPath, m_Cfg, cfgErr), cfgErr);
		}
		else
		{
			OS_BBConfig cfgFresh = new OS_BBConfig();
			if (JsonFileLoader<OS_BBConfig>.LoadFile(cfgPath, cfgFresh, cfgErr) && cfgFresh)
			{
				m_Cfg = cfgFresh;
				OS_ConfigFile.Loaded(cfgPath);
			}
			else
			{
				OS_ConfigFile.Failed(cfgPath, cfgErr);
			}
		}
		if (!m_Cfg.Tiers)
			m_Cfg.Tiers = new array<ref OS_BBTier>;
		DayZGame.Event_OnRPC.Insert(OnRPC);
	}

	void ~OS_BBServer()
	{
		DayZGame.Event_OnRPC.Remove(OnRPC);
	}

	// ------------------------------------------------------------ klient

	void SendConfig(PlayerBase player)
	{
		if (!player || !player.GetIdentity())
			return;
		array<string> names = new array<string>;
		array<string> textures = new array<string>;
		array<string> materials = new array<string>;
		foreach (OS_BBTier tier : m_Cfg.Tiers)
		{
			names.Insert(OS_T(tier.Name));
			textures.Insert(tier.Texture);
			materials.Insert(tier.Rvmat);
		}
		ScriptRPC rpc = new ScriptRPC();
		rpc.Write(names);
		rpc.Write(textures);
		rpc.Write(materials);
		rpc.Write(m_Cfg.PlanTexture);
		rpc.Write(m_Cfg.PlanMaterial);
		rpc.Write(m_Cfg.Tools);
		rpc.Write(m_Cfg.DismantleNeedsTool);
		rpc.Send(null, OS_RPC_BB_CONFIG, true, player.GetIdentity());
	}

	void OnRPC(PlayerIdentity sender, Object target, int rpcType, ParamsReadContext ctx)
	{
		if (rpcType != OS_RPC_BB_PLACE || !sender || !g_Game.IsServer())
			return;
		string kind;
		vector pos;
		float yaw;
		if (!ctx.Read(kind) || !ctx.Read(pos) || !ctx.Read(yaw))
			return;
		PlayerBase player = OS_Util.FindPlayer(sender);
		if (player)
			Place(player, kind, pos, yaw);
	}

	// ------------------------------------------------------------ pravidla

	protected void Tell(PlayerBase player, string text)
	{
		OS_Util.Notify(player, OS_T("Stavba"), text, 5);
	}

	bool IsTool(EntityAI item)
	{
		if (!item)
			return false;
		array<string> tools = new array<string>;
		m_Cfg.Tools.Split("|", tools);
		foreach (string tool : tools)
		{
			string t = tool;
			t.TrimInPlace();
			if (t != "" && item.IsKindOf(t))
				return true;
		}
		return false;
	}

	//! majitel plánu, jeho skupina, nebo kdo smí používat base, ve které díl stojí
	bool CanAccess(PlayerBase player, OS_BB_Base part)
	{
		OS_Server server = OS_Server.Get();
		string steamId = OS_Util.SteamId(player);
		if (steamId == "" || !part)
			return false;
		if (part.m_OS_Owner == steamId)
			return true;
		if (server && server.m_Groups && part.m_OS_Owner != "" && server.m_Groups.SameGroup(steamId, part.m_OS_Owner))
			return true;
		if (server && server.m_Bases)
		{
			OS_Base base = server.m_Bases.BaseAt(part.GetPosition());
			if (base && server.m_Bases.CanUse(steamId, base))
				return true;
		}
		return false;
	}

	protected int CountPartsNear(vector pos, float radius)
	{
		int count = 0;
		foreach (OS_BB_Base part : m_Parts)
		{
			if (part && OS_Util.Distance2D(part.GetPosition(), pos[0], pos[2]) <= radius)
				count++;
		}
		return count;
	}

	//! na stejném místě už stojí díl stejné skupiny (zeď na zdi apod.)
	static bool Occupied(vector pos, string group)
	{
		array<Object> objects = new array<Object>;
		g_Game.GetObjectsAtPosition(pos, 0.4, objects, null);
		foreach (Object obj : objects)
		{
			OS_BB_Base part = OS_BB_Base.Cast(obj);
			if (!part)
				continue;
			if (OS_BBKinds.GroupOf(part.OS_Kind()) != group)
				continue;
			if (vector.Distance(part.GetPosition(), pos) < 0.4)
				return true;
		}
		return false;
	}

	// ------------------------------------------------------------ položení plánu

	void Place(PlayerBase player, string kind, vector pos, float yaw)
	{
		if (!m_Cfg.Enabled)
			return;
		string type = OS_BBKinds.ClassOf(kind);
		if (type == "" || !OS_BB_Plan.Cast(player.GetItemInHands()))
			return;
		if (vector.Distance(player.GetPosition(), pos) > m_Cfg.MaxPlaceDistance + 4)
		{
			Tell(player, OS_T("Moc daleko."));
			return;
		}
		if (Occupied(pos, OS_BBKinds.GroupOf(kind)))
		{
			Tell(player, OS_T("Tady uz neco stoji."));
			return;
		}

		OS_Server server = OS_Server.Get();
		if (m_Cfg.RequireOwnBase && server && server.m_Bases)
		{
			OS_Base base = server.m_Bases.BaseAt(pos);
			if (!base || !server.m_Bases.CanUse(OS_Util.SteamId(player), base))
			{
				Tell(player, OS_T("Stavet jde jen ve vlastni base (vlajka a Base menu)."));
				return;
			}
			if (m_Cfg.MaxPartsPerBase > 0 && CountPartsNear(Vector(base.X, 0, base.Z), server.m_Bases.Radius(base)) >= m_Cfg.MaxPartsPerBase)
			{
				Tell(player, OS_F("Base uz ma nejvic dilu (%1).", m_Cfg.MaxPartsPerBase.ToString()));
				return;
			}
		}

		OS_BB_Base part = Spawn(type, pos, yaw, 0, OS_Util.SteamId(player), false);
		if (!part)
		{
			Tell(player, OS_T("Dil se nepodarilo vytvorit (chybi OS_BaseBuilding na serveru?)."));
			return;
		}
		Print(OS_TAG + "STAVBA plan " + kind + " " + pos.ToString() + " - " + OS_Util.PlayerName(player));
	}

	protected OS_BB_Base Spawn(string type, vector pos, float yaw, int tier, string owner, bool door)
	{
		int flags = ECE_SETUP | ECE_UPDATEPATHGRAPH | ECE_CREATEPHYSICS | ECE_NOLIFETIME | ECE_KEEPHEIGHT;
		OS_BB_Base part = OS_BB_Base.Cast(g_Game.CreateObjectEx(type, pos, flags));
		if (!part)
			return null;
		part.SetPosition(pos);
		part.SetOrientation(Vector(yaw, 0, 0));
		part.m_OS_Owner = owner;
		part.OS_SetTier(tier);
		if (door)
			part.OS_SetDoor(true);
		m_Parts.Insert(part);
		m_Dirty = true;
		return part;
	}

	// ------------------------------------------------------------ stavba z materiálu

	protected int Needed(OS_BBCost cost, string kind)
	{
		int need = Math.Ceil(cost.Count * m_Cfg.CostFactor(kind));
		if (need < 1)
			need = 1;
		return need;
	}

	protected void CollectItems(PlayerBase player, array<ItemBase> items)
	{
		array<EntityAI> inv = new array<EntityAI>;
		player.GetInventory().EnumerateInventory(InventoryTraversalType.PREORDER, inv);
		foreach (EntityAI e : inv)
		{
			ItemBase ib = ItemBase.Cast(e);
			if (ib && ib != player.GetItemInHands())
				items.Insert(ib);
		}
		array<Object> objects = new array<Object>;
		g_Game.GetObjectsAtPosition(player.GetPosition(), m_Cfg.MaterialSearchRadius, objects, null);
		foreach (Object obj : objects)
		{
			ItemBase ground = ItemBase.Cast(obj);
			if (ground && !ground.GetHierarchyParent() && items.Find(ground) < 0)
				items.Insert(ground);
		}
	}

	protected int Amount(ItemBase item)
	{
		if (item.HasQuantity() && !item.IsLiquidContainer())
			return Math.Round(item.GetQuantity());
		return 1;
	}

	//! take = false jen spočítá, chybějící zapíše do missing
	protected bool Materials(PlayerBase player, OS_BBTier tier, string kind, bool take, out string missing)
	{
		array<ItemBase> items = new array<ItemBase>;
		CollectItems(player, items);
		bool ok = true;
		missing = "";
		foreach (OS_BBCost cost : tier.Costs)
		{
			if (!cost)
				continue;
			int need = Needed(cost, kind);
			int have = 0;
			foreach (ItemBase item : items)
			{
				if (item && item.IsKindOf(cost.Item))
					have += Amount(item);
			}
			if (have < need)
			{
				ok = false;
				if (missing != "")
					missing += ", ";
				missing += (need - have).ToString() + "x " + OS_Util.DisplayNameOf(cost.Item);
				continue;
			}
			if (!take)
				continue;
			int left = need;
			foreach (ItemBase use : items)
			{
				if (left <= 0)
					break;
				if (!use || !use.IsKindOf(cost.Item))
					continue;
				int amount = Amount(use);
				if (amount <= left)
				{
					left -= amount;
					g_Game.ObjectDelete(use);
				}
				else
				{
					use.AddQuantity(-left);
					left = 0;
				}
			}
		}
		return ok;
	}

	void Build(PlayerBase player, OS_BB_Base part)
	{
		if (!m_Cfg.Enabled || !part || !player)
			return;
		if (!CanAccess(player, part))
		{
			Tell(player, OS_T("Tohle neni tvoje stavba."));
			return;
		}
		if (!IsTool(player.GetItemInHands()))
		{
			Tell(player, OS_T("Vezmi do rukou nastroj (kladivo, sekeru...)."));
			return;
		}
		int next = part.OS_GetTier() + 1;
		if (next > m_Cfg.Tiers.Count())
		{
			Tell(player, OS_T("Uz je na nejvyssi urovni."));
			return;
		}
		OS_BBTier tier = m_Cfg.Tiers[next - 1];
		string kind = part.OS_Kind();
		string missing;
		if (!Materials(player, tier, kind, false, missing))
		{
			Tell(player, OS_F("Chybi material: %1", missing));
			return;
		}
		Materials(player, tier, kind, true, missing);
		part.OS_SetTier(next);
		m_Dirty = true;
		Tell(player, OS_F("Postaveno: %1 (%2)", OS_BBKinds.NameOf(kind), OS_T(tier.Name)));
		Print(OS_TAG + "STAVBA " + kind + " -> " + tier.Name + " " + part.GetPosition().ToString() + " - " + OS_Util.PlayerName(player));
	}

	void Dismantle(PlayerBase player, OS_BB_Base part)
	{
		if (!part || !player)
			return;
		if (!CanAccess(player, part))
		{
			Tell(player, OS_T("Tohle neni tvoje stavba."));
			return;
		}
		if (m_Cfg.DismantleNeedsTool && !part.OS_IsPlan() && !IsTool(player.GetItemInHands()))
		{
			Tell(player, OS_T("Vezmi do rukou nastroj (kladivo, sekeru...)."));
			return;
		}
		Print(OS_TAG + "STAVBA rozebrano " + part.GetType() + " " + part.GetPosition().ToString() + " - " + OS_Util.PlayerName(player));
		m_Parts.RemoveItem(part);
		g_Game.ObjectDelete(part);
		m_Dirty = true;
	}

	void ToggleDoor(PlayerBase player, OS_BB_Base part)
	{
		if (!part || !player || !part.OS_HasDoor() || part.OS_IsPlan())
			return;
		if (!CanAccess(player, part))
		{
			Tell(player, OS_T("Zamceno."));
			return;
		}
		part.OS_SetDoor(!part.OS_IsDoorOpen());
		m_Dirty = true;
	}

	// ------------------------------------------------------------ uložení

	protected void Load()
	{
		m_Loaded = true;
		string path = OS_DIR + DATA_FILE;
		if (!FileExist(path))
			return;
		OS_BBData data = new OS_BBData();
		string err;
		if (!JsonFileLoader<OS_BBData>.LoadFile(path, data, err) || !data.Parts)
		{
			Print(OS_TAG + "STAVBA: chyba v " + path + " " + err);
			return;
		}
		int count = 0;
		foreach (OS_BBSaved saved : data.Parts)
		{
			if (!saved || saved.Type == "")
				continue;
			// stejný díl už na místě je (uložila ho hra) - jen ho převezmi
			OS_BB_Base existing = FindExisting(saved.Type, saved.Position);
			if (existing)
			{
				existing.m_OS_Owner = saved.Owner;
				existing.OS_SetTier(saved.Tier);
				existing.OS_SetDoor(saved.Door);
				m_Parts.Insert(existing);
			}
			else
			{
				Spawn(saved.Type, saved.Position, saved.Yaw, saved.Tier, saved.Owner, saved.Door);
			}
			count++;
		}
		m_Dirty = false;
		Print(OS_TAG + "STAVBA: nacteno dilu " + count.ToString());
	}

	protected OS_BB_Base FindExisting(string type, vector pos)
	{
		array<Object> objects = new array<Object>;
		g_Game.GetObjectsAtPosition(pos, 0.3, objects, null);
		foreach (Object obj : objects)
		{
			OS_BB_Base part = OS_BB_Base.Cast(obj);
			if (part && part.GetType() == type && m_Parts.Find(part) < 0)
				return part;
		}
		return null;
	}

	void Save()
	{
		OS_BBData data = new OS_BBData();
		for (int i = m_Parts.Count() - 1; i >= 0; i--)
		{
			OS_BB_Base part = m_Parts[i];
			if (!part)
			{
				m_Parts.Remove(i);
				continue;
			}
			OS_BBSaved saved = new OS_BBSaved();
			saved.Type = part.GetType();
			saved.Position = part.GetPosition();
			saved.Yaw = part.GetOrientation()[0];
			saved.Tier = part.OS_GetTier();
			saved.Owner = part.m_OS_Owner;
			saved.Door = part.OS_IsDoorOpen();
			data.Parts.Insert(saved);
		}
		string err;
		if (!JsonFileLoader<OS_BBData>.SaveFile(OS_DIR + DATA_FILE, data, err))
			Print(OS_TAG + "STAVBA: chyba pri ukladani " + err);
		m_Dirty = false;
	}

	void OnUpdate(float timeslice)
	{
		if (!m_Loaded)
			Load();
		m_SaveTimer += timeslice;
		if (m_SaveTimer < 10)
			return;
		m_SaveTimer = 0;
		if (m_Dirty)
			Save();
	}
}

// napojení na OS_Core server (bez úprav OS_Core)
modded class OS_Server
{
	protected ref OS_BBServer m_BB;

	OS_BBServer BB()
	{
		if (!m_BB)
			m_BB = new OS_BBServer();
		return m_BB;
	}

	override void OnConnect(PlayerBase player)
	{
		super.OnConnect(player);
		BB().SendConfig(player);
	}

	override void OnUpdate(float timeslice)
	{
		super.OnUpdate(timeslice);
		BB().OnUpdate(timeslice);
	}
}
