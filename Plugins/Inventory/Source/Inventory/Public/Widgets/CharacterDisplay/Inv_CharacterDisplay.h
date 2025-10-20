// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Inv_CharacterDisplay.generated.h"

/**
 * @brief 打开背包显示角色的预览情况
 */
UCLASS()
class INVENTORY_API UInv_CharacterDisplay : public UUserWidget
{
	GENERATED_BODY()

public:
	virtual FReply NativeOnMouseButtonDown(const FGeometry& MyGeometry, const FPointerEvent& MouseEvent) override;
	virtual FReply NativeOnMouseButtonUp(const FGeometry& InMyGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnMouseLeave(const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnInitialized() override;
	virtual void NativeTick(const FGeometry& MyGeometry, float InDeltaTime) override;
private:
	// 是否在拖动状态
	bool bIsDraging{false};
	// 要实现拖拽的功能,需要先获得角色的网格体
	TWeakObjectPtr<USkeletalMeshComponent> SkeletalMesh;

	FVector2D CurrentPosition;
	FVector2D LastPosition;
};
