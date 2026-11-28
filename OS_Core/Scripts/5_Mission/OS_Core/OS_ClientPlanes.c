// Letadlo airdropu u klienta: lokální objekt (model z módu, např. C-130 z Expansionu), který letí
// po přímce nad cílem. Server jen pošle start, směr a rychlost - pohyb se počítá tady, takže je plynulý.

class OS_ClientPlane
{
	Object Obj;
	EffectSound Sound;
	vector Start;
	vector Dir;
	float ModelYaw;
	float Speed;
	float BaseAlt;          // letová hladina nad cílem
	float MinAbove;
	float Alt;
	float Time;
	float Total;
	float Rotor;
}

class OS_ClientPlanes
{
	protected static ref array<ref OS_ClientPlane> s_Planes = new array<ref OS_ClientPlane>;

	static void Read(ParamsReadContext ctx)
	{
		string classes;
		string soundSet;
		vector start;
		float modelYaw;
		float yaw;
		float speed;
		float minAbove;
		float elapsed;
		float total;
		if (!ctx.Read(classes) || !ctx.Read(soundSet) || !ctx.Read(start) || !ctx.Read(modelYaw) || !ctx.Read(yaw))
			return;
		if (!ctx.Read(speed) || !ctx.Read(minAbove) || !ctx.Read(elapsed) || !ctx.Read(total))
			return;
		if (elapsed >= total)
			return;

		OS_ClientPlane plane = new OS_ClientPlane();
		plane.Start = start;
		plane.Dir = OS_ServerAirdrops.YawDir(yaw);
		plane.ModelYaw = modelYaw;
		plane.Speed = speed;
		plane.BaseAlt = start[1];
		plane.MinAbove = minAbove;
		plane.Time = elapsed;
		plane.Total = total;

		vector pos = PosAt(plane);
		plane.Alt = TargetAlt(plane, pos);
		pos[1] = plane.Alt;

		array<string> options = new array<string>;
		classes.Split("|", options);
		foreach (string option : options)
		{
			string type = option;
			type.TrimInPlace();
			if (type == "" || !g_Game.ConfigIsExisting("CfgVehicles " + type))
				continue;
			plane.Obj = g_Game.CreateObjectEx(type, pos, ECE_LOCAL | ECE_KEEPHEIGHT | ECE_NOLIFETIME);
			if (plane.Obj)
				break;
		}
		if (!plane.Obj)
		{
			Print(OS_TAG + "AIRDROP: model letadla '" + classes + "' neexistuje (chybi mod?) - leti jen bedna");
			return;
		}
		plane.Obj.SetOrientation(Vector(plane.ModelYaw, 0, 0));

		EntityAI ent = EntityAI.Cast(plane.Obj);
		if (ent && soundSet != "" && g_Game.ConfigIsExisting("CfgSoundSets " + soundSet))
			ent.PlaySoundSetLoop(plane.Sound, soundSet, 3.0, 3.0);

		s_Planes.Insert(plane);
	}

	protected static vector PosAt(OS_ClientPlane plane)
	{
		return plane.Start + plane.Dir * (plane.Speed * plane.Time);
	}

	//! nad cílem přesně letová hladina, nad kopci aspoň MinAbove nad zemí
	protected static float TargetAlt(OS_ClientPlane plane, vector pos)
	{
		vector ahead = pos + plane.Dir * plane.Speed;     // kam doletí za 1 s - stoupá včas
		float ground = Math.Max(g_Game.SurfaceY(pos[0], pos[2]), g_Game.SurfaceY(ahead[0], ahead[2]));
		return Math.Max(plane.BaseAlt, ground + plane.MinAbove);
	}

	static void Update(float dt)
	{
		for (int i = s_Planes.Count() - 1; i >= 0; i--)
		{
			OS_ClientPlane plane = s_Planes[i];
			plane.Time = plane.Time + dt;
			if (!plane.Obj || plane.Time >= plane.Total)
			{
				Remove(plane);
				s_Planes.Remove(i);
				continue;
			}
			vector pos = PosAt(plane);
			float wanted = TargetAlt(plane, pos);
			float change = Math.Clamp(wanted - plane.Alt, -12 * dt, 20 * dt);
			plane.Alt = plane.Alt + change;
			pos[1] = plane.Alt;
			plane.Obj.SetPosition(pos);

			float pitch = 0;
			if (dt > 0)
				pitch = Math.Atan2(change / dt, plane.Speed) * Math.RAD2DEG;
			plane.Obj.SetOrientation(Vector(plane.ModelYaw, pitch, 0));

			plane.Rotor = plane.Rotor + dt * 3;
			if (plane.Rotor >= 1)
				plane.Rotor = plane.Rotor - 1;
			EntityAI ent = EntityAI.Cast(plane.Obj);
			if (ent)
				ent.SetAnimationPhase("rotor", plane.Rotor);
		}
	}

	protected static void Remove(OS_ClientPlane plane)
	{
		EntityAI ent = EntityAI.Cast(plane.Obj);
		if (ent && plane.Sound)
			ent.StopSoundSet(plane.Sound);
		if (plane.Obj)
			g_Game.ObjectDelete(plane.Obj);
		plane.Obj = null;
	}

	static void Clear()
	{
		foreach (OS_ClientPlane plane : s_Planes)
		{
			Remove(plane);
		}
		s_Planes.Clear();
	}
}
