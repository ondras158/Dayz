// Špunty do uší (jen klient): N = zapnout / vypnout, Page Down / Page Up = tišší / hlasitější
// (po 10 % od 100 % do 5 %). Klávesy jdou změnit v Nastavení -> Ovládání -> OS Core.
// Úroveň se pamatuje v profilu hráče. Když jsou špunty zapnuté, vpravo nahoře je malá značka.

class OS_EarplugsData
{
	int Level = 30;          // hlasitost se špunty v %
}

class OS_Earplugs
{
	protected static const string FILE = "$profile:OS_Core_Earplugs.json";

	protected ref OS_EarplugsData m_Data = new OS_EarplugsData();
	protected bool m_On;
	protected float m_BaseVolume = 1;   // hlasitost hry bez špuntů (z nastavení)
	protected float m_Applied = -1;
	protected Widget m_Root;
	protected TextWidget m_Label;

	void OS_Earplugs()
	{
		if (FileExist(FILE))
		{
			string err;
			JsonFileLoader<OS_EarplugsData>.LoadFile(FILE, m_Data, err);
		}
		m_Data.Level = ClampLevel(m_Data.Level);
	}

	protected int ClampLevel(int level)
	{
		if (level < 5)
			return 5;
		if (level > 100)
			return 100;
		return level;
	}

	protected void Save()
	{
		string err;
		JsonFileLoader<OS_EarplugsData>.SaveFile(FILE, m_Data, err);
	}

	//! každý snímek; placerActive = N právě slouží ke zrušení umísťování
	void Update(bool placerActive)
	{
		if (!g_Game.GetSoundScene())
			return;

		if (!g_Game.GetUIManager().GetMenu() && g_Game.GetPlayer())
		{
			UAInput toggle = GetUApi().GetInputByName("UAOSEarplugs");
			if (toggle && toggle.LocalPress() && !placerActive)
				Toggle();

			if (m_On)
			{
				UAInput quieter = GetUApi().GetInputByName("UAOSEarplugsQuieter");
				UAInput louder = GetUApi().GetInputByName("UAOSEarplugsLouder");
				if (quieter && quieter.LocalPress())
					StepLevel(-1);
				if (louder && louder.LocalPress())
					StepLevel(1);
			}
		}

		if (!m_On)
			return;
		// hráč mezitím změnil hlasitost v nastavení hry -> vezmi ji jako novou základní
		float current = g_Game.GetSoundScene().GetSoundVolume();
		if (m_Applied >= 0 && Math.AbsFloat(current - m_Applied) > 0.01)
		{
			m_BaseVolume = current;
			Apply(0);
		}
	}

	protected void Toggle()
	{
		if (m_On)
		{
			Off();
			return;
		}
		m_On = true;
		m_BaseVolume = g_Game.GetSoundScene().GetSoundVolume();
		Apply(0.5);
		ShowIcon(true);
	}

	//! 100 90 80 ... 20 10 5 a zpět
	protected void StepLevel(int dir)
	{
		int level = m_Data.Level;
		if (dir < 0)
		{
			if (level <= 10)
				level = 5;
			else
				level = ((level - 1) / 10) * 10;
		}
		else
		{
			if (level < 10)
				level = 10;
			else
				level = (level / 10) * 10 + 10;
		}
		m_Data.Level = ClampLevel(level);
		Save();
		Apply(0.2);
		ShowIcon(true);
	}

	protected void Apply(float fade)
	{
		m_Applied = m_BaseVolume * m_Data.Level / 100.0;
		g_Game.GetSoundScene().SetSoundVolume(m_Applied, fade);
	}

	protected void Off()
	{
		if (!m_On)
			return;
		m_On = false;
		m_Applied = -1;
		if (g_Game.GetSoundScene())
			g_Game.GetSoundScene().SetSoundVolume(m_BaseVolume, 0.5);
		ShowIcon(false);
	}

	protected void ShowIcon(bool show)
	{
		if (!show)
		{
			if (m_Root)
				m_Root.Show(false);
			return;
		}
		if (!m_Root)
		{
			m_Root = g_Game.GetWorkspace().CreateWidgets(OS_LAYOUT_DIR + "earplugs.layout");
			if (!m_Root)
				return;
			m_Label = TextWidget.Cast(m_Root.FindAnyWidget("Label"));
		}
		if (m_Label)
			m_Label.SetText(OS_F("Spunty: %1 %", m_Data.Level.ToString()));
		m_Root.Show(true);
	}

	//! konec mise / odpojení: vrátit hlasitost a schovat značku
	void Destroy()
	{
		Off();
		if (m_Root)
			m_Root.Unlink();
		m_Root = null;
		m_Label = null;
	}
}
