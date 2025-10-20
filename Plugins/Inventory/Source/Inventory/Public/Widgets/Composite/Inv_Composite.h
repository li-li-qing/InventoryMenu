// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/Composite/Inv_CompositeBase.h"
#include "Inv_Composite.generated.h"

/**
 * 
 */
UCLASS()
class INVENTORY_API UInv_Composite : public UInv_CompositeBase
{
	GENERATED_BODY()
	
public:
	virtual void NativeOnInitialized() override;
	/**
	 * @brief 
	 * @param FuncType Function
	 * @return void
	 */
	virtual void ApplyFunction(FuncType Function)override;

	virtual void Collapse()override;
private:
	
	// 复合体的子组件
	TArray<TObjectPtr<UInv_CompositeBase>> Children;
};
