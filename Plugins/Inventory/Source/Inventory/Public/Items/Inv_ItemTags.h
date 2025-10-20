
#pragma once



// 包含UE5原生Gameplay Tags 系统的头文件
#include "NativeGameplayTags.h"

// 游戏物品相关的Gameplay Tags 命名空间
namespace GameItems
{
	// 装备类物品的Tags命名空间
	namespace Equipment
	{
		// 武器类物品的Tags命名空间（预留）
		namespace Weapons
		{
			// 声明一个外部Gameplay Tag "Axe"（斧头）
			// UE_DECLARE_GAMEPLAY_TAG_EXTERN 宏用于声明已在其他地方定义的Tag
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Axe);

			// 声明一个外部Gameplay Tag "Sword"（剑）
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Sword)
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(Knife)

	
		}

		// 披风类物品的Tags命名空间（预留）
		namespace Cloaks
		{
			// 声明一个外部Gameplay Tag "RedCloak"（红色披风）
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(RedCloak);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(BlueCloak);
		}
		// 面具类物品的Tags命名空间（预留）
		namespace Masks
		{
			// 声明一个外部Gameplay Tag "SteelMesk"（钢制面具）
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(SteelMesk);
			UE_DECLARE_GAMEPLAY_TAG_EXTERN(RedMesk);
		}
	
	}
	
	// 消耗品 物品
	namespace Consumables
	{
		namespace Potions
		{
			// 血药
			namespace Red
			{
				// 声明一个外部Gameplay Tag "Samll"（小血药）
				UE_DECLARE_GAMEPLAY_TAG_EXTERN(Samll);

				// 声明一个外部Gameplay Tag "Large"（大血药）
				UE_DECLARE_GAMEPLAY_TAG_EXTERN(Large);
			}
			
			// 蓝药
			namespace Blue
			{
				// 声明一个外部Gameplay Tag "Samll"（小蓝药）
				UE_DECLARE_GAMEPLAY_TAG_EXTERN(Samll);

				// 声明一个外部Gameplay Tag "Large"（大蓝药）
				UE_DECLARE_GAMEPLAY_TAG_EXTERN(Large);
			}
		}
	}

	// 可制作 物品
	namespace Craftables
	{
		// 声明一个外部Gameplay Tag "FireFernFruit"（火焰果实）
		UE_DECLARE_GAMEPLAY_TAG_EXTERN(FireFernFruit);

		// 声明一个外部Gameplay Tag "LuminDaisy"（发光果实）
		UE_DECLARE_GAMEPLAY_TAG_EXTERN(LuminDaisy);

		// 声明一个外部Gameplay Tag "ScorchPetalBlossom"（赤焰花瓣）
		UE_DECLARE_GAMEPLAY_TAG_EXTERN(ScorchPetalBlossom);;
	}
}



