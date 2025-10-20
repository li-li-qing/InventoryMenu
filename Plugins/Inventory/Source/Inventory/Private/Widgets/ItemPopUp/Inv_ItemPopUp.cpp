// Fill out your copyright notice in the Description page of Project Settings.


#include "Widgets/ItemPopUp/Inv_ItemPopUp.h"
#include "Components/Button.h"
#include "Components/Slider.h"
#include "Components/TextBlock.h"
#include "Components/SizeBox.h"

void UInv_ItemPopUp::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	Button_Split->OnClicked.AddDynamic(this, &ThisClass::SplitButtonClicked);
	Button_Drop->OnClicked.AddDynamic(this, &ThisClass::DropButtonClicked);
	Button_Consume->OnClicked.AddDynamic(this, &ThisClass::ConsumeButtonClicked);
	Slider_Split->OnValueChanged.AddDynamic(this, &ThisClass::SliderValueChanged);
}

void UInv_ItemPopUp::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseLeave(InMouseEvent);
	RemoveFromParent(); // 当鼠标离开时移除弹出窗口
}

int32 UInv_ItemPopUp::GetSplitAmount() const
{
	// 将滑块的值向下取整作为拆分数量返回
	return FMath::Floor(Slider_Split->GetValue());
}

void UInv_ItemPopUp::SplitButtonClicked()
{
	// 广播拆分事件，传递拆分数量和物品索引
	if (OnSplit.ExecuteIfBound(GetSplitAmount(), GridIndex))
	{
		RemoveFromParent(); // 从父级移除弹出窗口
	}
}

void UInv_ItemPopUp::DropButtonClicked()
{
	if(OnDrop.ExecuteIfBound(GridIndex))
	{
		RemoveFromParent(); // 从父级移除弹出窗口
	}
}

void UInv_ItemPopUp::ConsumeButtonClicked()
{
	if(OnConsume.ExecuteIfBound(GridIndex))
	{
		RemoveFromParent(); // 从父级移除弹出窗口
	}
}

void UInv_ItemPopUp::SliderValueChanged(float Value)
{
	// 设置滑块文字 为滑块的值向下取整
	Text_SplitAmount->SetText(FText::AsNumber(FMath::Floor(Value))); 
}

void UInv_ItemPopUp::CollapseSplitButton() const
{
	// 将这一块的拆分需要的组件全部隐藏
	Button_Split->SetVisibility(ESlateVisibility::Collapsed);
	Slider_Split->SetVisibility(ESlateVisibility::Collapsed);
	Text_SplitAmount->SetVisibility(ESlateVisibility::Collapsed);
}

void UInv_ItemPopUp::CollapaseConsumeButton() const
{
	// 隐藏消耗按钮
	Button_Consume->SetVisibility(ESlateVisibility::Collapsed);
}

void UInv_ItemPopUp::SetSliderParams(const float Max, const float Value) const
{
	// 设置滑块的最大值、最小值和当前值
	Slider_Split->SetMaxValue(Max);
	Slider_Split->SetMinValue(1);
	Slider_Split->SetValue(Value);
	// 设置滑块文字 为滑块的值向下取整
	Text_SplitAmount->SetText(FText::AsNumber(FMath::Floor(Value)));
}

FVector2D UInv_ItemPopUp::GetSizeBoxSize() const
{
	// 返回缩放框的宽度和高度
	return FVector2D(SizeBox_Root->GetWidthOverride(), SizeBox_Root->GetHeightOverride());
}
