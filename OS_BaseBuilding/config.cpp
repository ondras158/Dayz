// OS_BaseBuilding - stavění domů z dílů (základ, podlaha, zeď, dveře, okno, schody) ve 4 materiálech.
// Vyžaduje OS_Core. Modely v data/ generuje tools/gen_basebuilding.py (při balení se zbinarizují).
class CfgPatches
{
	class OS_BaseBuilding
	{
		units[] = {"OS_BB_Plan", "OS_BB_Foundation", "OS_BB_Floor", "OS_BB_FloorHatch", "OS_BB_Stairs", "OS_BB_Wall", "OS_BB_WallDoor", "OS_BB_WallWindow"};
		weapons[] = {};
		requiredVersion = 0.1;
		requiredAddons[] = {"OS_Core", "DZ_Data", "DZ_Gear_Consumables"};
	};
};

class CfgMods
{
	class OS_BaseBuilding
	{
		dir = "OS_BaseBuilding";
		name = "OS Base Building";
		author = "ondras158";
		type = "mod";
		inputs = "OS_BaseBuilding/Scripts/Inputs.xml";
		dependencies[] = {"Game", "World", "Mission"};

		class defs
		{
			class gameScriptModule
			{
				value = "";
				files[] = {"OS_BaseBuilding/Scripts/3_Game"};
			};
			class worldScriptModule
			{
				value = "";
				files[] = {"OS_BaseBuilding/Scripts/4_World"};
			};
			class missionScriptModule
			{
				value = "";
				files[] = {"OS_BaseBuilding/Scripts/5_Mission"};
			};
		};
	};
};

class CfgVehicles
{
	class Paper;
	class House;

	// Stavební plán: vezmi ho do rukou a před tebou se ukáže plánek dílu
	class OS_BB_Plan : Paper
	{
		scope = 2;
		displayName = "Stavebni plan";
		descriptionShort = "Vezmi do rukou: T = dalsi dil, R = otocit, Y = polozit plan. Postav ho kladivem nebo sekerou (F).";
	};

	class OS_BB_Base : House
	{
		scope = 0;
		forceFarBubble = "true";
		hiddenSelections[] = {"body"};
		hiddenSelectionsTextures[] = {"#(argb,8,8,3)color(0.55,0.75,1,0.6,ca)"};
	};
	class OS_BB_Foundation : OS_BB_Base
	{
		scope = 1;
		displayName = "Zaklad";
		model = "\OS_BaseBuilding\data\os_bb_foundation.p3d";
	};
	class OS_BB_Floor : OS_BB_Base
	{
		scope = 1;
		displayName = "Podlaha / strop";
		model = "\OS_BaseBuilding\data\os_bb_floor.p3d";
	};
	class OS_BB_FloorHatch : OS_BB_Base
	{
		scope = 1;
		displayName = "Podlaha s otvorem na schody";
		model = "\OS_BaseBuilding\data\os_bb_floor_hatch.p3d";
	};
	class OS_BB_Stairs : OS_BB_Base
	{
		scope = 1;
		displayName = "Schody";
		model = "\OS_BaseBuilding\data\os_bb_stairs.p3d";
	};
	class OS_BB_Wall : OS_BB_Base
	{
		scope = 1;
		displayName = "Zed";
		model = "\OS_BaseBuilding\data\os_bb_wall.p3d";
	};
	class OS_BB_WallWindow : OS_BB_Base
	{
		scope = 1;
		displayName = "Zed s oknem";
		model = "\OS_BaseBuilding\data\os_bb_wall_window.p3d";
	};
	class OS_BB_WallDoor : OS_BB_Base
	{
		scope = 1;
		displayName = "Zed s dvermi";
		model = "\OS_BaseBuilding\data\os_bb_wall_door.p3d";
		class AnimationSources
		{
			class os_door
			{
				source = "user";
				animPeriod = 1;
				initPhase = 0;
			};
		};
	};
};
