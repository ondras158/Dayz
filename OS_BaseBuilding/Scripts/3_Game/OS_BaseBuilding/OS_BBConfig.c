// Stavění: nastavení $profile:OS_Core/BaseBuilding.json, druhy dílů a přichytávání.

const int OS_RPC_BB_CONFIG = 784512150;   // server -> klient: materiály (názvy, textury)
const int OS_RPC_BB_PLACE  = 784512151;   // klient -> server: položit plán dílu

const float OS_BB_CELL = 4.0;    // buňka 4 x 4 m
const float OS_BB_WALL_H = 3.0;  // výška zdi
const float OS_BB_FLOOR = 0.2;   // tloušťka podlahy

class OS_BBCost
{
	string Item;        // classname (i předek, např. "WoodenPlank")
	int Count;

	void OS_BBCost(string item = "", int count = 1)
	{
		Item = item;
		Count = count;
	}
}

class OS_BBTier
{
	string Name;
	string Texture;                  // textura dílu (cesta .paa nebo #(argb,8,8,3)color(r,g,b,1,co))
	string Rvmat;                    // .rvmat ("" = výchozí)
	ref array<ref OS_BBCost> Costs = new array<ref OS_BBCost>;   // cena za zeď 4 x 3 m

	void OS_BBTier(string name = "", string texture = "", string material = "")
	{
		Name = name;
		Texture = texture;
		Rvmat = material;
	}

	OS_BBTier Cost(string item, int count)
	{
		Costs.Insert(new OS_BBCost(item, count));
		return this;
	}
}

class OS_BBConfig
{
	bool Enabled = true;
	bool RequireOwnBase = true;        // stavět jde jen ve vlastní base (OS base u vlajky) nebo base skupiny
	int MaxPartsPerBase = 400;         // 0 = bez omezení
	float MaxPlaceDistance = 12;       // jak daleko od hráče jde plán položit (m)
	float MaterialSearchRadius = 3;    // materiál se bere z inventáře a ze země v tomto okruhu
	string Tools = "Hammer|Hatchet|Pickaxe|SledgeHammer|Shovel|FirefighterAxe|WoodAxe";   // čím se staví
	bool DismantleNeedsTool = true;
	string PlanTexture = "#(argb,8,8,3)color(0.55,0.75,1,0.6,ca)";
	string PlanMaterial = "";
	ref array<ref OS_BBTier> Tiers = new array<ref OS_BBTier>;
	// násobek ceny podle dílu (zeď = 1)
	float CostFoundation = 2;
	float CostFloor = 1;
	float CostStairs = 1;
	float CostWall = 1;

	void FillDefaults()
	{
		OS_BBTier wood = new OS_BBTier("Drevo", "#(argb,8,8,3)color(0.42,0.28,0.17,1,co)");
		wood.Cost("WoodenPlank", 6);
		wood.Cost("Nail", 12);
		Tiers.Insert(wood);

		OS_BBTier stone = new OS_BBTier("Kamen", "#(argb,8,8,3)color(0.55,0.27,0.2,1,co)");
		stone.Cost("Stone", 6);
		stone.Cost("WoodenPlank", 2);
		Tiers.Insert(stone);

		OS_BBTier metal = new OS_BBTier("Kov", "#(argb,8,8,3)color(0.45,0.47,0.5,1,co)");
		metal.Cost("MetalPlate", 3);
		metal.Cost("Nail", 10);
		Tiers.Insert(metal);

		OS_BBTier concrete = new OS_BBTier("Beton", "#(argb,8,8,3)color(0.72,0.72,0.7,1,co)");
		concrete.Cost("Stone", 10);
		concrete.Cost("MetalWire", 2);
		concrete.Cost("MetalPlate", 1);
		Tiers.Insert(concrete);
	}

	float CostFactor(string kind)
	{
		if (kind == "foundation")
			return CostFoundation;
		if (kind == "floor" || kind == "floor_hatch")
			return CostFloor;
		if (kind == "stairs")
			return CostStairs;
		return CostWall;
	}
}

//! přichycení: kam jde díl daného druhu vůči už postavenému dílu
class OS_BBSocket
{
	string Group;     // "foundation", "floor", "wall", "stairs"
	vector Local;     // poloha v souřadnicích rodiče
	float Yaw;        // otočení vůči rodiči (stupně)

	void OS_BBSocket(string group, vector local, float yaw)
	{
		Group = group;
		Local = local;
		Yaw = yaw;
	}
}

class OS_BBKinds
{
	protected static ref array<string> s_Kinds;
	protected static ref map<string, ref array<ref OS_BBSocket>> s_Sockets;

	//! pořadí při přepínání klávesou T
	static array<string> All()
	{
		if (!s_Kinds)
		{
			s_Kinds = new array<string>;
			s_Kinds.Insert("foundation");
			s_Kinds.Insert("wall");
			s_Kinds.Insert("wall_door");
			s_Kinds.Insert("wall_window");
			s_Kinds.Insert("floor");
			s_Kinds.Insert("floor_hatch");
			s_Kinds.Insert("stairs");
		}
		return s_Kinds;
	}

	static string ClassOf(string kind)
	{
		switch (kind)
		{
			case "foundation": return "OS_BB_Foundation";
			case "floor": return "OS_BB_Floor";
			case "floor_hatch": return "OS_BB_FloorHatch";
			case "stairs": return "OS_BB_Stairs";
			case "wall": return "OS_BB_Wall";
			case "wall_door": return "OS_BB_WallDoor";
			case "wall_window": return "OS_BB_WallWindow";
		}
		return "";
	}

	static string KindOf(string className)
	{
		array<string> allKinds = All();
		foreach (string kind : allKinds)
		{
			if (ClassOf(kind) == className)
				return kind;
		}
		return "";
	}

	static string GroupOf(string kind)
	{
		if (kind == "wall" || kind == "wall_door" || kind == "wall_window")
			return "wall";
		if (kind == "floor" || kind == "floor_hatch")
			return "floor";
		return kind;
	}

	static string NameOf(string kind)
	{
		switch (kind)
		{
			case "foundation": return OS_T("Zaklad");
			case "floor": return OS_T("Podlaha / strop");
			case "floor_hatch": return OS_T("Podlaha s otvorem na schody");
			case "stairs": return OS_T("Schody");
			case "wall": return OS_T("Zed");
			case "wall_door": return OS_T("Zed s dvermi");
			case "wall_window": return OS_T("Zed s oknem");
		}
		return kind;
	}

	//! volně (bez přichycení) jde položit jen základ
	static bool CanStandAlone(string kind)
	{
		return kind == "foundation";
	}

	protected static void Add(string parentGroup, string group, vector local, float yaw)
	{
		array<ref OS_BBSocket> list = s_Sockets.Get(parentGroup);
		if (!list)
		{
			list = new array<ref OS_BBSocket>;
			s_Sockets.Set(parentGroup, list);
		}
		list.Insert(new OS_BBSocket(group, local, yaw));
	}

	//! přípojná místa dílů skupiny parentGroup
	static array<ref OS_BBSocket> Sockets(string parentGroup)
	{
		if (!s_Sockets)
		{
			s_Sockets = new map<string, ref array<ref OS_BBSocket>>;
			float c = OS_BB_CELL;
			float h = c / 2;
			float up = OS_BB_WALL_H + OS_BB_FLOOR;
			// základ a podlaha: počátek = střed horní plochy
			array<string> flats = {"foundation", "floor"};
			foreach (string flat : flats)
			{
				if (flat == "foundation")
				{
					Add(flat, "foundation", Vector(c, 0, 0), 0);
					Add(flat, "foundation", Vector(-c, 0, 0), 0);
					Add(flat, "foundation", Vector(0, 0, c), 0);
					Add(flat, "foundation", Vector(0, 0, -c), 0);
				}
				else
				{
					Add(flat, "floor", Vector(c, 0, 0), 0);
					Add(flat, "floor", Vector(-c, 0, 0), 0);
					Add(flat, "floor", Vector(0, 0, c), 0);
					Add(flat, "floor", Vector(0, 0, -c), 0);
				}
				Add(flat, "wall", Vector(0, 0, h), 0);
				Add(flat, "wall", Vector(0, 0, -h), 180);
				Add(flat, "wall", Vector(h, 0, 0), 90);
				Add(flat, "wall", Vector(-h, 0, 0), 270);
				Add(flat, "stairs", Vector(0, 0, 0), 0);
				Add(flat, "stairs", Vector(0, 0, 0), 90);
				Add(flat, "stairs", Vector(0, 0, 0), 180);
				Add(flat, "stairs", Vector(0, 0, 0), 270);
				Add(flat, "floor", Vector(0, up, 0), 0);
			}
			// zeď: počátek = střed spodní hrany, osa x podél zdi
			Add("wall", "wall", Vector(0, up, 0), 0);
			Add("wall", "wall", Vector(c, 0, 0), 0);
			Add("wall", "wall", Vector(-c, 0, 0), 0);
			Add("wall", "floor", Vector(0, up, h), 0);
			Add("wall", "floor", Vector(0, up, -h), 0);
		}
		return s_Sockets.Get(parentGroup);
	}
}

//! materiály u klienta (názvy pro akce, textury pro vzhled)
class OS_BBClient
{
	static ref array<string> TierNames = new array<string>;
	static ref array<string> TierTextures = new array<string>;
	static ref array<string> TierMaterials = new array<string>;
	static string PlanTexture = "#(argb,8,8,3)color(0.55,0.75,1,0.6,ca)";
	static string PlanMaterial = "";
	static bool Received;

	static void Read(ParamsReadContext ctx)
	{
		array<string> names = new array<string>;
		array<string> textures = new array<string>;
		array<string> materials = new array<string>;
		string planTex;
		string planMat;
		if (!ctx.Read(names) || !ctx.Read(textures) || !ctx.Read(materials) || !ctx.Read(planTex) || !ctx.Read(planMat))
			return;
		TierNames = names;
		TierTextures = textures;
		TierMaterials = materials;
		PlanTexture = planTex;
		PlanMaterial = planMat;
		Received = true;
	}
}
