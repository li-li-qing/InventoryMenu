// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Components/StaticMeshComponent.h"
#include "Interaction/Inv_HighLightable.h"
#include "Inv_HighLightableStaticMesh.generated.h"


class UMaterialInterface;
/**
 * 
 */
UCLASS()
class INVENTORY_API UInv_HighLightableStaticMesh : public UStaticMeshComponent ,public IInv_HighLightable
{
	GENERATED_BODY()

public:
	// 实现接口的函数 高亮显示物品
	virtual void Highlight_Implementation() override;

	// 实现接口的函数 隐藏高亮显示物品
	virtual void UnHighlight_Implementation() override;

private:
	// 高亮显示的材质
	UPROPERTY(EditAnywhere,Category = "Inventory")
	TObjectPtr<UMaterialInterface> HighlightMaterial;
};
