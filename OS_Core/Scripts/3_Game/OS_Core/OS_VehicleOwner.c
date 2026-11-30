// Vlastnictví vozidel (auta, lodě, motorky, helikoptéry) podle Steam ID + sdílení se skupinou. Bez klíčů.
// Data drží OS_VehOwner uvnitř vozidla (modded CarScript / BoatScript / MotorbikeScript / HelicopterScript
// ve 4_World - třídu Transport už nová verze DayZ upravovat nedovolí).
// Zamčené vozidlo: nejde nastoupit, otevřít dveře, sahat do nákladu ani sundávat díly.

class OS_Hash
{
	static int Id(string steamId)
	{
		if (steamId == "")
			return 0;
		int h = steamId.Hash();
		if (h == 0)
			h = 1;
		return h;
	}
}

class OS_VehOwner
{
	static const int STORE_MAGIC = 784512778;

	EntityAI m_Entity;
	string m_OwnerId;   // Steam64 ID majitele (jen server)
	int m_OwnerHash;    // otisk ID majitele - synchronizuje se klientům
	int m_GroupId;      // skupina, se kterou je vozidlo sdílené (0 = žádná)
	bool m_Locked;

	void OS_VehOwner(EntityAI entity)
	{
		m_Entity = entity;
	}

	protected void Sync()
	{
		if (m_Entity)
			m_Entity.SetSynchDirty();
	}

	bool HasOwner()
	{
		return m_OwnerHash != 0;
	}

	//! majitel nebo člen skupiny vozidla (server i klient)
	bool CanAccess(string steamId, int playerGroupId)
	{
		if (!HasOwner())
			return false;
		if (OS_Hash.Id(steamId) == m_OwnerHash)
			return true;
		return m_GroupId != 0 && m_GroupId == playerGroupId;
	}

	//! server: nový majitel (koupě, přepsání v servisu). Sdílení se skupinou se ruší.
	void SetOwner(string ownerId)
	{
		m_OwnerId = ownerId;
		m_OwnerHash = OS_Hash.Id(ownerId);
		m_GroupId = 0;
		if (ownerId == "")
			m_Locked = false;
		Sync();
	}

	void SetGroup(int groupId)
	{
		m_GroupId = groupId;
		Sync();
	}

	void SetLocked(bool locked)
	{
		if (!HasOwner())
			locked = false;
		m_Locked = locked;
		Sync();
	}

	void Save(ParamsWriteContext ctx)
	{
		ctx.Write(STORE_MAGIC);
		ctx.Write(m_OwnerId);
		ctx.Write(m_GroupId);
		ctx.Write(m_Locked);
	}

	//! vozidla uložená před instalací módu tato data nemají
	void Load(ParamsReadContext ctx)
	{
		int magic;
		if (!ctx.Read(magic) || magic != STORE_MAGIC)
			return;
		string ownerId;
		int groupId;
		bool locked;
		if (ctx.Read(ownerId) && ctx.Read(groupId) && ctx.Read(locked))
		{
			m_OwnerId = ownerId;
			m_OwnerHash = OS_Hash.Id(ownerId);
			m_GroupId = groupId;
			m_Locked = locked;
		}
	}
}
