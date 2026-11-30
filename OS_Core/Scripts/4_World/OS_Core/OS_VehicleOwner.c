// Vlastnictví vozidel - napojení OS_VehOwner na jednotlivé druhy vozidel a přístup přes Transport.

class OS_Vehicle
{
	static OS_VehOwner Get(Transport vehicle)
	{
		CarScript carscript = CarScript.Cast(vehicle);
		if (carscript)
			return carscript.m_OS_Owner;
		BoatScript boatscript = BoatScript.Cast(vehicle);
		if (boatscript)
			return boatscript.m_OS_Owner;
		MotorbikeScript motorbikescript = MotorbikeScript.Cast(vehicle);
		if (motorbikescript)
			return motorbikescript.m_OS_Owner;
		HelicopterScript helicopterscript = HelicopterScript.Cast(vehicle);
		if (helicopterscript)
			return helicopterscript.m_OS_Owner;
		return null;
	}

	static bool HasOwner(Transport vehicle)
	{
		OS_VehOwner o = Get(vehicle);
		return o && o.HasOwner();
	}

	static string GetOwnerId(Transport vehicle)
	{
		OS_VehOwner o = Get(vehicle);
		if (!o)
			return "";
		return o.m_OwnerId;
	}

	static int GetGroupId(Transport vehicle)
	{
		OS_VehOwner o = Get(vehicle);
		if (!o)
			return 0;
		return o.m_GroupId;
	}

	static bool IsLocked(Transport vehicle)
	{
		OS_VehOwner o = Get(vehicle);
		return o && o.m_Locked;
	}

	static bool CanAccess(Transport vehicle, string steamId, int playerGroupId)
	{
		OS_VehOwner o = Get(vehicle);
		return o && o.CanAccess(steamId, playerGroupId);
	}

	static void SetOwner(Transport vehicle, string ownerId)
	{
		OS_VehOwner o = Get(vehicle);
		if (o)
			o.SetOwner(ownerId);
	}

	static void SetGroup(Transport vehicle, int groupId)
	{
		OS_VehOwner o = Get(vehicle);
		if (o)
			o.SetGroup(groupId);
	}

	static void SetLocked(Transport vehicle, bool locked)
	{
		OS_VehOwner o = Get(vehicle);
		if (o)
			o.SetLocked(locked);
	}
}

modded class CarScript
{
	ref OS_VehOwner m_OS_Owner;

	void CarScript()
	{
		m_OS_Owner = new OS_VehOwner(this);
		RegisterNetSyncVariableInt("m_OS_Owner.m_OwnerHash");
		RegisterNetSyncVariableInt("m_OS_Owner.m_GroupId");
		RegisterNetSyncVariableBool("m_OS_Owner.m_Locked");
	}

	override bool CanGetIn()
	{
		if (m_OS_Owner.m_Locked)
			return false;
		return super.CanGetIn();
	}

	override bool CanDisplayCargo()
	{
		if (m_OS_Owner.m_Locked)
			return false;
		return super.CanDisplayCargo();
	}

	override bool CanReceiveItemIntoCargo(EntityAI item)
	{
		if (m_OS_Owner.m_Locked)
			return false;
		return super.CanReceiveItemIntoCargo(item);
	}

	override bool CanReleaseCargo(EntityAI cargo)
	{
		if (m_OS_Owner.m_Locked)
			return false;
		return super.CanReleaseCargo(cargo);
	}

	override bool CanReleaseAttachment(EntityAI attachment)
	{
		if (m_OS_Owner.m_Locked)
			return false;
		return super.CanReleaseAttachment(attachment);
	}

	override void OnStoreSave(ParamsWriteContext ctx)
	{
		super.OnStoreSave(ctx);
		m_OS_Owner.Save(ctx);
	}

	override bool OnStoreLoad(ParamsReadContext ctx, int version)
	{
		if (!super.OnStoreLoad(ctx, version))
			return false;
		m_OS_Owner.Load(ctx);
		return true;
	}

	override void AfterStoreLoad()
	{
		super.AfterStoreLoad();
		SetSynchDirty();
	}
}

modded class BoatScript
{
	ref OS_VehOwner m_OS_Owner;

	void BoatScript()
	{
		m_OS_Owner = new OS_VehOwner(this);
		RegisterNetSyncVariableInt("m_OS_Owner.m_OwnerHash");
		RegisterNetSyncVariableInt("m_OS_Owner.m_GroupId");
		RegisterNetSyncVariableBool("m_OS_Owner.m_Locked");
	}

	override bool CanGetIn()
	{
		if (m_OS_Owner.m_Locked)
			return false;
		return super.CanGetIn();
	}

	override bool CanDisplayCargo()
	{
		if (m_OS_Owner.m_Locked)
			return false;
		return super.CanDisplayCargo();
	}

	override bool CanReceiveItemIntoCargo(EntityAI item)
	{
		if (m_OS_Owner.m_Locked)
			return false;
		return super.CanReceiveItemIntoCargo(item);
	}

	override bool CanReleaseCargo(EntityAI cargo)
	{
		if (m_OS_Owner.m_Locked)
			return false;
		return super.CanReleaseCargo(cargo);
	}

	override bool CanReleaseAttachment(EntityAI attachment)
	{
		if (m_OS_Owner.m_Locked)
			return false;
		return super.CanReleaseAttachment(attachment);
	}

	override void OnStoreSave(ParamsWriteContext ctx)
	{
		super.OnStoreSave(ctx);
		m_OS_Owner.Save(ctx);
	}

	override bool OnStoreLoad(ParamsReadContext ctx, int version)
	{
		if (!super.OnStoreLoad(ctx, version))
			return false;
		m_OS_Owner.Load(ctx);
		return true;
	}

	override void AfterStoreLoad()
	{
		super.AfterStoreLoad();
		SetSynchDirty();
	}
}

modded class MotorbikeScript
{
	ref OS_VehOwner m_OS_Owner;

	void MotorbikeScript()
	{
		m_OS_Owner = new OS_VehOwner(this);
		RegisterNetSyncVariableInt("m_OS_Owner.m_OwnerHash");
		RegisterNetSyncVariableInt("m_OS_Owner.m_GroupId");
		RegisterNetSyncVariableBool("m_OS_Owner.m_Locked");
	}

	override bool CanGetIn()
	{
		if (m_OS_Owner.m_Locked)
			return false;
		return super.CanGetIn();
	}

	override bool CanDisplayCargo()
	{
		if (m_OS_Owner.m_Locked)
			return false;
		return super.CanDisplayCargo();
	}

	override bool CanReceiveItemIntoCargo(EntityAI item)
	{
		if (m_OS_Owner.m_Locked)
			return false;
		return super.CanReceiveItemIntoCargo(item);
	}

	override bool CanReleaseCargo(EntityAI cargo)
	{
		if (m_OS_Owner.m_Locked)
			return false;
		return super.CanReleaseCargo(cargo);
	}

	override bool CanReleaseAttachment(EntityAI attachment)
	{
		if (m_OS_Owner.m_Locked)
			return false;
		return super.CanReleaseAttachment(attachment);
	}

	override void OnStoreSave(ParamsWriteContext ctx)
	{
		super.OnStoreSave(ctx);
		m_OS_Owner.Save(ctx);
	}

	override bool OnStoreLoad(ParamsReadContext ctx, int version)
	{
		if (!super.OnStoreLoad(ctx, version))
			return false;
		m_OS_Owner.Load(ctx);
		return true;
	}

	override void AfterStoreLoad()
	{
		super.AfterStoreLoad();
		SetSynchDirty();
	}
}

modded class HelicopterScript
{
	ref OS_VehOwner m_OS_Owner;

	void HelicopterScript()
	{
		m_OS_Owner = new OS_VehOwner(this);
		RegisterNetSyncVariableInt("m_OS_Owner.m_OwnerHash");
		RegisterNetSyncVariableInt("m_OS_Owner.m_GroupId");
		RegisterNetSyncVariableBool("m_OS_Owner.m_Locked");
	}

	override bool CanGetIn()
	{
		if (m_OS_Owner.m_Locked)
			return false;
		return super.CanGetIn();
	}

	override bool CanDisplayCargo()
	{
		if (m_OS_Owner.m_Locked)
			return false;
		return super.CanDisplayCargo();
	}

	override bool CanReceiveItemIntoCargo(EntityAI item)
	{
		if (m_OS_Owner.m_Locked)
			return false;
		return super.CanReceiveItemIntoCargo(item);
	}

	override bool CanReleaseCargo(EntityAI cargo)
	{
		if (m_OS_Owner.m_Locked)
			return false;
		return super.CanReleaseCargo(cargo);
	}

	override bool CanReleaseAttachment(EntityAI attachment)
	{
		if (m_OS_Owner.m_Locked)
			return false;
		return super.CanReleaseAttachment(attachment);
	}

	override void OnStoreSave(ParamsWriteContext ctx)
	{
		super.OnStoreSave(ctx);
		m_OS_Owner.Save(ctx);
	}

	override bool OnStoreLoad(ParamsReadContext ctx, int version)
	{
		if (!super.OnStoreLoad(ctx, version))
			return false;
		m_OS_Owner.Load(ctx);
		return true;
	}

	override void AfterStoreLoad()
	{
		super.AfterStoreLoad();
		SetSynchDirty();
	}
}
