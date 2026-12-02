// Hotovost jako bankovky. Které hodnoty se používají, určuje Bank.json (Denominations).
// Jeden předmět = balíček bankovek stejné hodnoty, počet kusů (quantity) = počet bankovek.
// Hodnota bankovky je v configu (bcValue). Částky menší než nejmenší bankovka jdou na účet.

class OS_Money : Inventory_Base
{
	//! hodnoty, pro které existuje třída OS_Money_<hodnota> v config.cpp
	static array<int> Supported()
	{
		array<int> values = {5000, 2000, 1000, 500, 200, 100, 50, 20, 10, 5, 2, 1};
		return values;
	}

	protected static ref array<int> s_Denominations;

	//! server: nastaví používané bankovky (z Bank.json), seřadí od největší
	static void SetDenominations(array<int> values)
	{
		s_Denominations = new array<int>;
		array<int> supportedValues = Supported();
		foreach (int supported : supportedValues)
		{
			if (values && values.Find(supported) > -1)
				s_Denominations.Insert(supported);
		}

		if (s_Denominations.Count() == 0)
		{
			Print(OS_TAG + "Bank.json: zadne platne Denominations, pouzivam euro (500..5)");
			s_Denominations.Insert(500);
			s_Denominations.Insert(200);
			s_Denominations.Insert(100);
			s_Denominations.Insert(50);
			s_Denominations.Insert(20);
			s_Denominations.Insert(10);
			s_Denominations.Insert(5);
		}
	}

	//! hodnoty od největší
	static array<int> Denominations()
	{
		if (!s_Denominations)
			SetDenominations(null);
		return s_Denominations;
	}

	static int Smallest()
	{
		array<int> values = Denominations();
		return values[values.Count() - 1];
	}

	//! název s měnou (klient zná měnu ze serveru po připojení)
	override string GetDisplayName()
	{
		string name = super.GetDisplayName();
		if (OS_ClientSettings.Currency != "")
			name = OS_F("Bankovka %1 %2", OS_GetDenominationText(), OS_ClientSettings.Currency);
		return name;
	}

	protected string OS_GetDenominationText()
	{
		return OS_GetDenomination().ToString();
	}

	int OS_GetDenomination()
	{
		int value = ConfigGetInt("bcValue");
		if (value <= 0)
			value = 1;
		return value;
	}

	int OS_GetNotes()
	{
		return Math.Round(GetQuantity());
	}

	int OS_GetAmount()
	{
		return OS_GetNotes() * OS_GetDenomination();
	}

	// --------------------------------------------------------- práce s hotovostí hráče (server)

	protected static ref array<ref OS_CashItem> s_Extra = new array<ref OS_CashItem>;
	protected static bool s_PayoutExtra;

	//! server: další předměty, které platí jako hotovost (Bank.json ExtraCash)
	static void SetExtraCash(array<ref OS_CashItem> extra, bool payoutExtra)
	{
		s_Extra.Clear();
		if (extra)
		{
			foreach (OS_CashItem cashItem : extra)
			{
				if (cashItem && cashItem.ClassName != "" && cashItem.Value > 0)
					s_Extra.Insert(cashItem);
			}
		}
		s_PayoutExtra = payoutExtra && s_Extra.Count() > 0;
	}

	//! hodnota jedné bankovky předmětu (0 = není hotovost)
	protected static int CashValue(EntityAI ent)
	{
		OS_Money money = OS_Money.Cast(ent);
		if (money)
			return money.OS_GetDenomination();
		string type = ent.GetType();
		foreach (OS_CashItem cashItem : s_Extra)
		{
			if (cashItem.ClassName == type)
				return cashItem.Value;
		}
		return 0;
	}

	//! počet bankovek v předmětu (balíček = množství)
	protected static int CashCount(ItemBase item)
	{
		if (item.HasQuantity() && item.GetQuantityMax() > 1)
			return Math.Round(item.GetQuantity());
		return 1;
	}

	//! hotovost hráče seřazená od nejvyšší hodnoty
	protected static void Collect(PlayerBase player, array<ItemBase> result)
	{
		array<EntityAI> items = new array<EntityAI>;
		player.GetInventory().EnumerateInventory(InventoryTraversalType.PREORDER, items);
		array<ItemBase> cash = new array<ItemBase>;
		foreach (EntityAI ent : items)
		{
			ItemBase ib = ItemBase.Cast(ent);
			if (ib && !ib.IsRuined() && CashValue(ib) > 0)
				cash.Insert(ib);
		}
		// řazení od nejvyšší hodnoty (výběrem)
		while (cash.Count() > 0)
		{
			int bestIndex = 0;
			for (int c = 1; c < cash.Count(); c++)
			{
				if (CashValue(cash[c]) > CashValue(cash[bestIndex]))
					bestIndex = c;
			}
			result.Insert(cash[bestIndex]);
			cash.Remove(bestIndex);
		}
	}

	//! Kolik má hráč hotovosti u sebe (i v batohu)
	static int CountCash(PlayerBase player)
	{
		if (!player)
			return 0;

		array<ItemBase> stacks = new array<ItemBase>;
		Collect(player, stacks);

		int total = 0;
		foreach (ItemBase stack : stacks)
		{
			total += CashValue(stack) * CashCount(stack);
		}
		return total;
	}

	protected static void RemoveNotes(ItemBase stack, int notes)
	{
		if (notes <= 0)
			return;
		int have = CashCount(stack);
		if (notes >= have)
			g_Game.ObjectDelete(stack);
		else
			stack.SetQuantity(have - notes);
	}

	//! Odebere hotovost a vrátí drobné. false = hráč nemá dost.
	//! leftover = část drobných, kterou nejde vrátit v bankovkách (volající ji dá na účet)
	static bool TakeCash(PlayerBase player, int amount, out int leftover)
	{
		leftover = 0;
		if (amount <= 0)
			return true;
		if (CountCash(player) < amount)
			return false;

		array<ItemBase> stacks = new array<ItemBase>;
		Collect(player, stacks);

		// 1) zaplatit co nejpřesněji od největších bankovek
		int remaining = amount;
		array<ItemBase> leftoverStacks = new array<ItemBase>;
		foreach (ItemBase stack : stacks)
		{
			int denomination = CashValue(stack);
			int notes = CashCount(stack);
			int use = remaining / denomination;
			if (use > notes)
				use = notes;

			remaining -= use * denomination;
			if (use < notes)
				leftoverStacks.Insert(stack);
			RemoveNotes(stack, use);
		}

		if (remaining <= 0)
			return true;

		// 2) zbytek zaplatit nejmenší bankovkou, která stačí, a vrátit drobné
		ItemBase breakStack;
		foreach (ItemBase candidate : leftoverStacks)
		{
			if (candidate && CashValue(candidate) >= remaining)
			{
				if (!breakStack || CashValue(candidate) < CashValue(breakStack))
					breakStack = candidate;
			}
		}

		if (!breakStack)
		{
			if (leftoverStacks.Count() == 0)
				return false;
			breakStack = leftoverStacks[0];
		}

		int change = CashValue(breakStack) - remaining;
		RemoveNotes(breakStack, 1);
		leftover = GiveCash(player, change);
		return true;
	}

	//! vydá jeden druh bankovky; vrací počet, který se nepodařilo vydat
	protected static int GiveNotes(PlayerBase player, string type, int notes)
	{
		int safety = 0;
		while (notes > 0 && safety < 200)
		{
			safety++;
			ItemBase stack = ItemBase.Cast(OS_Util.GiveItem(player, type));
			if (!stack)
			{
				Print(OS_TAG + "CHYBA: nepodarilo se vytvorit hotovost " + type);
				return notes;
			}
			if (stack.HasQuantity() && stack.GetQuantityMax() > 1)
			{
				int max = stack.GetQuantityMax();
				int chunk = notes;
				if (chunk > max)
					chunk = max;
				stack.SetQuantity(chunk);
				notes -= chunk;
			}
			else
			{
				notes -= 1;
			}
		}
		return notes;
	}

	//! Vydá hotovost v bankovkách (do inventáře, co se nevejde, na zem).
	//! Vrací zbytek, který v bankovkách vyplatit nejde.
	static int GiveCash(PlayerBase player, int amount)
	{
		if (amount <= 0)
			return 0;

		if (s_PayoutExtra)
		{
			// bankovky z jiného módu, od nejvyšší
			array<ref OS_CashItem> sorted = new array<ref OS_CashItem>;
			foreach (OS_CashItem extraItem : s_Extra)
			{
				int pos = 0;
				while (pos < sorted.Count() && sorted[pos].Value > extraItem.Value)
					pos++;
				sorted.InsertAt(extraItem, pos);
			}
			foreach (OS_CashItem payItem : sorted)
			{
				int payNotes = amount / payItem.Value;
				amount -= payNotes * payItem.Value;
				int missed = GiveNotes(player, payItem.ClassName, payNotes);
				amount += missed * payItem.Value;
			}
			return amount;
		}

		array<int> denominations = Denominations();
		foreach (int denomination : denominations)
		{
			int notes = amount / denomination;
			amount -= notes * denomination;
			int notGiven = GiveNotes(player, "OS_Money_" + denomination.ToString(), notes);
			amount += notGiven * denomination;
		}
		return amount;
	}
}
