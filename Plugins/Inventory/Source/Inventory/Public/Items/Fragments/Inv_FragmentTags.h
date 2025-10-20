// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "NativeGameplayTags.h"

namespace FragmentTags
{
	// 网格片段
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(GridFragment);

	// 图片片段
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(IconFragment);

	// 可叠加片段
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(StackableFragment);

	// 消耗片段
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(ConsumableFragment);
	// 装备片段
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(EquipmentFragment);

	// 物品的名字
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(ItemNameFragment);

	// 物品的效果属性
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(PrimaryStatFragment);

	// 物品类型
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(ItemTypeFragment);

	// 物品的详细描述文本
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(FlavorTextFragment);

	// 物品售卖的价格
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(SellValueFragment);

	// 物品使用的等级要求
	UE_DECLARE_GAMEPLAY_TAG_EXTERN(RequiredLevelFragment);

	

	namespace StatMod
	{
		UE_DECLARE_GAMEPLAY_TAG_EXTERN(StatMod_1);
		UE_DECLARE_GAMEPLAY_TAG_EXTERN(StatMod_2);
		UE_DECLARE_GAMEPLAY_TAG_EXTERN(StatMod_3);
	}

}