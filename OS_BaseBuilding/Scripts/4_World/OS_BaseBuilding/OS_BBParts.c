// Díly stavby. Úroveň 0 = plán (modrý průhledný), 1.. = materiál podle BaseBuilding.json (dřevo, kámen, kov, beton).
// Vzhled se mění texturou selekce "body"; úroveň a dveře se synchronizují na klienty.

class OS_BB_Plan extends Paper
{
}

class OS_BB_Base extends House
{
	protected int m_OS_Tier;
	protected bool m_OS_DoorOpen;
	string m_OS_Owner;            // jen server: SteamID toho, kdo položil plán

	void OS_BB_Base()
	{
		RegisterNetSyncVariableInt("m_OS_Tier", 0, 31);
		RegisterNetSyncVariableBool("m_OS_DoorOpen");
	}

	override void EEInit()
	{
		super.EEInit();
		if (!g_Game.IsDedicatedServer())
			OS_ApplyLook();
	}

	override void OnVariablesSynchronized()
	{
		super.OnVariablesSynchronized();
		OS_ApplyLook();
	}

	string OS_Kind()
	{
		return OS_BBKinds.KindOf(GetType());
	}

	int OS_GetTier()
	{
		return m_OS_Tier;
	}

	bool OS_IsPlan()
	{
		return m_OS_Tier <= 0;
	}

	void OS_SetTier(int tier)
	{
		m_OS_Tier = tier;
		SetSynchDirty();
		if (!g_Game.IsDedicatedServer())
			OS_ApplyLook();
	}

	bool OS_HasDoor()
	{
		return false;
	}

	bool OS_IsDoorOpen()
	{
		return m_OS_DoorOpen;
	}

	void OS_SetDoor(bool open)
	{
		m_OS_DoorOpen = open;
		OS_ApplyDoor();
		SetSynchDirty();
	}

	protected void OS_ApplyDoor()
	{
		if (!OS_HasDoor())
			return;
		float phase = 0;
		if (m_OS_DoorOpen)
			phase = 1;
		SetAnimationPhase("os_door", phase);
	}

	//! textura podle úrovně (klient)
	void OS_ApplyLook()
	{
		string tex = OS_BBClient.PlanTexture;
		string mat = OS_BBClient.PlanMaterial;
		int index = m_OS_Tier - 1;
		if (index >= 0 && index < OS_BBClient.TierTextures.Count())
		{
			tex = OS_BBClient.TierTextures[index];
			mat = OS_BBClient.TierMaterials[index];
		}
		if (tex != "")
			SetObjectTexture(0, tex);
		if (mat != "")
			SetObjectMaterial(0, mat);
		OS_ApplyDoor();
	}
}

class OS_BB_Foundation extends OS_BB_Base
{
}

class OS_BB_Floor extends OS_BB_Base
{
}

class OS_BB_FloorHatch extends OS_BB_Base
{
}

class OS_BB_Stairs extends OS_BB_Base
{
}

class OS_BB_Wall extends OS_BB_Base
{
}

class OS_BB_WallWindow extends OS_BB_Base
{
}

class OS_BB_WallDoor extends OS_BB_Base
{
	override bool OS_HasDoor()
	{
		return true;
	}
}
