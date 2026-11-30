// Stavební plán v rukou: před hráčem se ukáže plánek dílu (jen u něj), přichytí se k postaveným dílům.
// T = další díl, R = otočit o 90°, Y = položit plán (klávesy jdou změnit v Nastavení -> Ovládání).

class OS_BBPlacer
{
	protected static ref OS_BBPlacer s_Instance;

	protected int m_KindIndex;
	protected float m_Rotation;
	protected Object m_Preview;
	protected string m_PreviewType;
	protected bool m_Valid;
	protected bool m_Snapped;
	protected vector m_Pos;
	protected float m_Yaw;
	protected float m_SendCooldown;
	protected Widget m_Root;
	protected TextWidget m_Title;
	protected TextWidget m_Keys;

	static OS_BBPlacer Get()
	{
		if (!s_Instance)
			s_Instance = new OS_BBPlacer();
		return s_Instance;
	}

	void OS_BBPlacer()
	{
		DayZGame.Event_OnRPC.Insert(OnRPC);
	}

	void ~OS_BBPlacer()
	{
		DayZGame.Event_OnRPC.Remove(OnRPC);
		Stop();
	}

	protected void OnRPC(PlayerIdentity sender, Object target, int rpcType, ParamsReadContext ctx)
	{
		if (rpcType != OS_RPC_BB_CONFIG)
			return;
		OS_BBClient.Read(ctx);
		string tools;
		bool dismantleNeedsTool;
		if (ctx.Read(tools) && ctx.Read(dismantleNeedsTool))
			OS_BBClientTools.Set(tools, dismantleNeedsTool);
	}

	protected string Kind()
	{
		array<string> kinds = OS_BBKinds.All();
		if (m_KindIndex < 0 || m_KindIndex >= kinds.Count())
			m_KindIndex = 0;
		return kinds[m_KindIndex];
	}

	void Update(float dt)
	{
		PlayerBase player = PlayerBase.Cast(g_Game.GetPlayer());
		bool active = player && player.IsAlive() && OS_BB_Plan.Cast(player.GetItemInHands()) && !g_Game.GetUIManager().GetMenu();
		if (!active)
		{
			Stop();
			return;
		}
		if (m_SendCooldown > 0)
			m_SendCooldown -= dt;

		UAInput nextInput = GetUApi().GetInputByName("UAOSBuildNext");
		if (nextInput && nextInput.LocalPress())
		{
			m_KindIndex++;
			if (m_KindIndex >= OS_BBKinds.All().Count())
				m_KindIndex = 0;
		}
		UAInput rotateInput = GetUApi().GetInputByName("UAOSBuildRotate");
		if (rotateInput && rotateInput.LocalPress())
		{
			m_Rotation += 90;
			if (m_Rotation >= 360)
				m_Rotation -= 360;
		}

		string kind = Kind();
		EnsurePreview(OS_BBKinds.ClassOf(kind));
		Compute(player, kind);
		UpdatePreview();
		UpdateHint(kind);

		UAInput placeInput = GetUApi().GetInputByName("UAOSBuildPlace");
		if (placeInput && placeInput.LocalPress() && m_Valid && m_SendCooldown <= 0)
		{
			ScriptRPC rpc = new ScriptRPC();
			rpc.Write(kind);
			rpc.Write(m_Pos);
			rpc.Write(m_Yaw);
			rpc.Send(null, OS_RPC_BB_PLACE, true, null);
			m_SendCooldown = 0.5;
		}
	}

	// ------------------------------------------------------------ výpočet místa

	//! kam se hráč dívá (paprsek z kamery, ignoruje hráče a samotný plánek)
	protected bool Aim(PlayerBase player, out vector hit)
	{
		vector from = g_Game.GetCurrentCameraPosition();
		vector dir = g_Game.GetCurrentCameraDirection();
		vector to = from + dir * 14;
		for (int attempt = 0; attempt < 4; attempt++)
		{
			vector contact;
			vector contactDir;
			int component;
			set<Object> results = new set<Object>;
			if (!DayZPhysics.RaycastRV(from, to, contact, contactDir, component, results, null, player, false, false, ObjIntersectView, 0.05))
				return false;
			bool hitPreview = false;
			if (m_Preview)
			{
				foreach (Object obj : results)
				{
					if (obj == m_Preview)
						hitPreview = true;
				}
			}
			if (!hitPreview)
			{
				hit = contact;
				return true;
			}
			from = contact + dir * 0.05;
		}
		return false;
	}

	protected float AngleDiff(float a, float b)
	{
		float d = Math.AbsFloat(a - b);
		while (d > 360)
			d -= 360;
		if (d > 180)
			d = 360 - d;
		return d;
	}

	protected void Compute(PlayerBase player, string kind)
	{
		m_Valid = false;
		m_Snapped = false;
		vector hit;
		if (!Aim(player, hit))
		{
			vector forward = g_Game.GetCurrentCameraDirection();
			hit = player.GetPosition() + forward * 6;
			hit[1] = g_Game.SurfaceY(hit[0], hit[2]);
		}
		float wantedYaw = player.GetOrientation()[0] + m_Rotation;
		string group = OS_BBKinds.GroupOf(kind);

		// přichycení k nejbližšímu volnému místu u postavených dílů
		array<Object> objects = new array<Object>;
		g_Game.GetObjectsAtPosition(hit, 10, objects, null);
		float best = 3.0;
		foreach (Object obj : objects)
		{
			OS_BB_Base parent = OS_BB_Base.Cast(obj);
			if (!parent || parent == m_Preview)
				continue;
			array<ref OS_BBSocket> sockets = OS_BBKinds.Sockets(OS_BBKinds.GroupOf(parent.OS_Kind()));
			if (!sockets)
				continue;
			float parentYaw = parent.GetOrientation()[0];
			foreach (OS_BBSocket socket : sockets)
			{
				if (socket.Group != group)
					continue;
				vector world = parent.ModelToWorld(socket.Local);
				float yaw = parentYaw + socket.Yaw;
				float score = vector.Distance(world, hit) + AngleDiff(yaw, wantedYaw) / 180.0;
				if (score >= best)
					continue;
				if (OS_BBServer.Occupied(world, group))
					continue;
				best = score;
				m_Pos = world;
				m_Yaw = yaw;
				m_Snapped = true;
			}
		}
		if (m_Snapped)
		{
			m_Valid = true;
			return;
		}

		// volně: jen základ, nohy dosáhnou na zem
		m_Pos = hit;
		m_Yaw = wantedYaw;
		if (!OS_BBKinds.CanStandAlone(kind))
			return;
		float half = OS_BB_CELL / 2;
		float rad = m_Yaw * Math.DEG2RAD;
		vector fwd = Vector(Math.Sin(rad), 0, Math.Cos(rad));
		vector right = Vector(fwd[2], 0, -fwd[0]);
		float top = -10000;
		float low = 10000;
		for (int i = 0; i < 4; i++)
		{
			float sx = 1;
			float sz = 1;
			if (i == 1 || i == 2)
				sx = -1;
			if (i >= 2)
				sz = -1;
			vector corner = hit + right * (half * sx) + fwd * (half * sz);
			float y = g_Game.SurfaceY(corner[0], corner[2]);
			top = Math.Max(top, y);
			low = Math.Min(low, y);
		}
		m_Pos[1] = top + 0.3;
		// nohy základu sahají 2 m pod horní plochu
		m_Valid = (top - low) < 1.6 && vector.Distance(player.GetPosition(), m_Pos) < 12;
	}

	// ------------------------------------------------------------ plánek a nápověda

	protected void EnsurePreview(string type)
	{
		if (m_Preview && m_PreviewType == type)
			return;
		if (m_Preview)
			g_Game.ObjectDelete(m_Preview);
		m_Preview = g_Game.CreateObjectEx(type, g_Game.GetPlayer().GetPosition() + Vector(0, -50, 0), ECE_LOCAL | ECE_KEEPHEIGHT);
		m_PreviewType = type;
	}

	protected void UpdatePreview()
	{
		if (!m_Preview)
			return;
		m_Preview.SetPosition(m_Pos);
		m_Preview.SetOrientation(Vector(m_Yaw, 0, 0));
		string tex = OS_BBClient.PlanTexture;
		if (!m_Valid)
			tex = "#(argb,8,8,3)color(1,0.25,0.2,0.5,ca)";
		m_Preview.SetObjectTexture(0, tex);
		if (OS_BBClient.PlanMaterial != "")
			m_Preview.SetObjectMaterial(0, OS_BBClient.PlanMaterial);
	}

	protected void UpdateHint(string kind)
	{
		if (!m_Root)
		{
			m_Root = g_Game.GetWorkspace().CreateWidgets("OS_BaseBuilding/GUI/layouts/bb_hint.layout");
			if (!m_Root)
				return;
			m_Title = TextWidget.Cast(m_Root.FindAnyWidget("Title"));
			m_Keys = TextWidget.Cast(m_Root.FindAnyWidget("Keys"));
		}
		m_Root.Show(true);
		string state = OS_T("nelze polozit");
		if (m_Valid && m_Snapped)
			state = OS_T("prichyceno");
		else if (m_Valid)
			state = OS_T("volne");
		if (m_Title)
			m_Title.SetText(OS_F("Plan: %1  (%2)", OS_BBKinds.NameOf(kind), state));
		if (m_Keys)
			m_Keys.SetText(OS_T("T = dalsi dil   R = otocit   Y = polozit plan   F + kladivo = postavit"));
	}

	void Stop()
	{
		if (m_Preview)
			g_Game.ObjectDelete(m_Preview);
		m_Preview = null;
		m_PreviewType = "";
		if (m_Root)
			m_Root.Show(false);
	}

	void Destroy()
	{
		Stop();
		if (m_Root)
			m_Root.Unlink();
		m_Root = null;
	}
}

modded class MissionGameplay
{
	override void OnInit()
	{
		super.OnInit();
		OS_BBPlacer.Get();
	}

	override void OnUpdate(float timeslice)
	{
		super.OnUpdate(timeslice);
		OS_BBPlacer.Get().Update(timeslice);
	}

	override void OnMissionFinish()
	{
		OS_BBPlacer.Get().Destroy();
		super.OnMissionFinish();
	}
}
