
#include "Items/Inv_ItemTags.h"



namespace GameItems
{
	// 装备类物品的Tags命名空间
	namespace Equipment
	{
		// 武器类物品的Tags命名空间（预留）
		namespace Weapons
		{
			// 定义Gameplay Tag "Axe"（斧头）
			// UE_DEFINE_GAMEPLAY_TAG_COMMENT 宏用于定义并添加注释说明
			// 参数1: Tag 变量名(Axe)
			// 参数2: Tag 的完整字符串路径("GameItems.Equipment.Weapon.Axe")
			UE_DEFINE_GAMEPLAY_TAG(Axe,"GameItems.Equipment.Weapons.Axe");	
			UE_DEFINE_GAMEPLAY_TAG(Sword, "GameItems.Equipment.Weapons.Sword");
			UE_DEFINE_GAMEPLAY_TAG(Knife, "GameItems.Equipment.Weapons.Knife")
		}
		namespace Cloaks
		{
			
			UE_DEFINE_GAMEPLAY_TAG(RedCloak, "GameItems.Equipment.Cloaks.RedCloak");
			UE_DEFINE_GAMEPLAY_TAG(BlueCloak, "GameItems.Equipment.Cloaks.BlueCloak");
			UE_DEFINE_GAMEPLAY_TAG(GreenCloak, "GameItems.Equipment.Cloaks.GreenCloak");
			UE_DEFINE_GAMEPLAY_TAG(YellowCloak, "GameItems.Equipment.Cloaks.YellowCloak");
		}
		namespace Masks
		{
			UE_DEFINE_GAMEPLAY_TAG(SteelMesk, "GameItems.Equipment.Masks.SteelMesk");
			UE_DEFINE_GAMEPLAY_TAG(RedMesk, "GameItems.Equipment.Masks.RedMesk");
		}

	}

	// 消耗品
	namespace Consumables
	{
		namespace Potions
		{
			// 血药
			namespace Red
			{
				UE_DEFINE_GAMEPLAY_TAG(Samll,"GameItems.Consumables.Potions.Red.Samll");

				UE_DEFINE_GAMEPLAY_TAG(Large,"GameItems.Consumables.Potions.Red.Large");
			}

			// 蓝药
			namespace Blue
			{
				UE_DEFINE_GAMEPLAY_TAG(Samll, "GameItems.Consumables.Potions.Blue.Samll");

				UE_DEFINE_GAMEPLAY_TAG(Large, "GameItems.Consumables.Potions.Blue.Samll");
			}
		}
	}

	// 可制作 物品
	namespace Craftables
	{
		UE_DEFINE_GAMEPLAY_TAG(FireFernFruit,"GameItems.Craftables.FireFernFruit");

		UE_DEFINE_GAMEPLAY_TAG(LuminDaisy, "GameItems.Craftables.LuminDaisy");

		UE_DEFINE_GAMEPLAY_TAG(ScorchPetalBlossom, "GameItems.Craftables.ScorchPetalBlossom");
	}
}