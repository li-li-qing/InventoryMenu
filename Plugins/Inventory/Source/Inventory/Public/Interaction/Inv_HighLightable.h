// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "UObject/Interface.h"
#include "Inv_HighLightable.generated.h"

// This class does not need to be modified.
UINTERFACE(MinimalAPI)
class UInv_HighLightable : public UInterface
{
	GENERATED_BODY()
};

/**
 * 
 */
class INVENTORY_API IInv_HighLightable
{
	GENERATED_BODY()

	// Add interface functions to this class. This is the class that will be inherited to implement this interface.
public:
	// 高亮显示物品,BlueprintNativeEvent 可以使用c++实现,也可以蓝图覆盖.因为是接口,ue 中的接口默认是纯虚函数,所以无法实现,只能在继承它的类里面实现
	UFUNCTION(BlueprintNativeEvent,Category = "Inventory")
	void Highlight();
	// 隐藏高亮显示物品
	UFUNCTION(BlueprintNativeEvent,Category = "Inventory")
	void UnHighlight();
};
