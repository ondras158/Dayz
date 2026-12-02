// Klávesy módu: přednostně vlastní akce z Inputs.xml (jdou přenastavit v Nastavení -> Ovládání).
// Když se Inputs.xml nenačte (chyba "Failed to load MODDED inputs"), čte se výchozí klávesa
// přímo z klávesnice, aby ovládání fungovalo vždy.

class OS_Keys
{
	protected static ref map<string, bool> s_WasDown = new map<string, bool>;

	static int DefaultKey(string inputName)
	{
		switch (inputName)
		{
			case "UAOSTraderMenu": return KeyCode.KC_B;
			case "UAOSAdminMenu": return KeyCode.KC_HOME;
			case "UAOSGroupMenu": return KeyCode.KC_J;
			case "UAOSGarageMenu": return KeyCode.KC_K;
			case "UAOSFarmMenu": return KeyCode.KC_U;
			case "UAOSPlaceConfirm": return KeyCode.KC_Y;
			case "UAOSPlaceCancel": return KeyCode.KC_N;
			case "UAOSMap": return KeyCode.KC_M;
			case "UAOSFreecam": return KeyCode.KC_END;
			case "UAOSSkillsMenu": return KeyCode.KC_O;
			case "UAOSHudToggle": return KeyCode.KC_H;
			case "UAOSEmoteMenu": return KeyCode.KC_L;
			case "UAOSEarplugs": return KeyCode.KC_N;
			case "UAOSEarplugsQuieter": return KeyCode.KC_NEXT;
			case "UAOSEarplugsLouder": return KeyCode.KC_PRIOR;
			case "UAOSBuildNext": return KeyCode.KC_T;
			case "UAOSBuildRotate": return KeyCode.KC_R;
			case "UAOSBuildPlace": return KeyCode.KC_Y;
		}
		return -1;
	}

	//! stisk v tomto snímku: přiřazená klávesa z Nastavení NEBO výchozí klávesa
	//! (akce může existovat i bez přiřazené klávesy, když se Inputs.xml nenačte celý)
	static bool Pressed(string inputName)
	{
		bool pressed = false;
		UAInput input = GetUApi().GetInputByName(inputName);
		if (input && input.LocalPress())
			pressed = true;

		int key = DefaultKey(inputName);
		if (key >= 0)
		{
			bool down = KeyState(key) != 0;
			bool was = false;
			s_WasDown.Find(inputName, was);
			s_WasDown.Set(inputName, down);
			if (down && !was)
				pressed = true;
		}
		return pressed;
	}

	//! drží se (0..1)
	static float Value(string inputName)
	{
		UAInput input = GetUApi().GetInputByName(inputName);
		if (input && input.LocalValue() > 0)
			return input.LocalValue();
		int key = DefaultKey(inputName);
		if (key >= 0 && KeyState(key) != 0)
			return 1;
		return 0;
	}
}
