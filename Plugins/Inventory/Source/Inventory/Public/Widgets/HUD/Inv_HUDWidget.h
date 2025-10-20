// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Inv_HUDWidget.generated.h"

class UInv_InfoMessage;

/**
 *
 */
UCLASS()
class INVENTORY_API UInv_HUDWidget : public UUserWidget
{
	GENERATED_BODY()


public:

	virtual void NativeOnInitialized() override;


	// 蓝图可实行的,用于显示拾取的信息
	UFUNCTION(BlueprintImplementableEvent, Category = "Inventory")
	void ShowPickupMessage(const FString& Message);

	// 蓝图可实行的,用于隐藏拾取的信息
	UFUNCTION(BlueprintImplementableEvent, Category = "Inventory")
	void HidePickupMessage();

private:
	// 获取到 信息组件
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UInv_InfoMessage> InfoMessage;

	// 当背包没有空间的时候调用,NoRoomInInventory 动态多播的回调函数
	UFUNCTION()
	void OnNoRoom();
};
