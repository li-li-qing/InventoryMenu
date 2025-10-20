// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "Inv_ItemPopUp.generated.h"

class UButton;
class USlider; // 滑块组件
class UTextBlock;
class USizeBox; // 缩放框

// 当拆分时调用，广播这个委托通知所有监听者 
// 参数1：拆分的数量
// 参数2：物品在物品栏中的索引
DECLARE_DYNAMIC_DELEGATE_TwoParams(FPopUpMenuSplit, int32, SplitAmount, int32, Index);

// 当丢弃时调用，广播这个委托通知所有监听者 
// 参数1：物品在物品栏中的索引
DECLARE_DYNAMIC_DELEGATE_OneParam(FPopUpMenuDrop, int32, Index);
// 当消耗时调用，广播这个委托通知所有监听者 
// 参数1：物品在物品栏中的索引
DECLARE_DYNAMIC_DELEGATE_OneParam(FPopUpMenuConsume, int32, Index);

/**
 * 玩家在物品栏中点击物品时弹出的窗口
 */
UCLASS()
class INVENTORY_API UInv_ItemPopUp : public UUserWidget
{
	GENERATED_BODY()

public:
	// 初始化
	virtual void NativeOnInitialized() override;
	// 当鼠标离开的时候调用
	virtual void NativeOnMouseLeave(const FPointerEvent& InMouseEvent)override;
	/* Begin 委托*/
	FPopUpMenuSplit OnSplit;
	FPopUpMenuDrop OnDrop;
	FPopUpMenuConsume OnConsume;
	/* End 委托*/

	// 获得拆分的数量
	int32 GetSplitAmount()const;
	// 折叠拆分按钮
	void CollapseSplitButton()const;
	// 折叠消耗按钮
	void CollapaseConsumeButton()const;
	// 设置滑块的最大值
	void SetSliderParams(const float Max, const float Value) const;
	// 获得缩放框大小
	FVector2D GetSizeBoxSize() const;
	// 设置格子的索引
	void SetGridIndex(const int32 Index) { GridIndex = Index; }
	// 获得格子的索引
	int32 GetGridIndex() const { return GridIndex; };
private:
	/* Begin 使用的组件 */
	// 拆分按钮
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Button_Split;
	// 丢弃按钮
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Button_Drop;
	// 使用物品按钮
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UButton> Button_Consume;
	// 滑块组件
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<USlider> Slider_Split;
	// 滑块文字组件(用于查看要拆分多少个物品)
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Text_SplitAmount;
	// 缩放框
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<USizeBox> SizeBox_Root;
	/* End 使用的组件 */

	// 格子的索引
	int32 GridIndex{ INDEX_NONE };

	/* Begin 绑定组件中的事件*/

	// 拆分按钮点击事件
	UFUNCTION()
	void SplitButtonClicked();
	// 丢弃按钮点击事件
	UFUNCTION()
	void DropButtonClicked();
	// 使用物品按钮点击事件
	UFUNCTION()
	void ConsumeButtonClicked();
	// 当滑块值改变时调用
	UFUNCTION()
	void SliderValueChanged(float Value);
	/* End 绑定组件中的事件*/



};
