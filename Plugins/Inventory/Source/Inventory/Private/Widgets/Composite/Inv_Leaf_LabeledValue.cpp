// Fill out your copyright notice in the Description page of Project Settings.


#include "Widgets/Composite/Inv_Leaf_LabeledValue.h"
#include "Components/TextBlock.h"
void UInv_Leaf_LabeledValue::SetText_Label(const FText& NewText, bool bCollapse)
{
	if (bCollapse)
	{
		Text_Label->SetVisibility(ESlateVisibility::Collapsed);
        return;
	}
	Text_Label->SetText(NewText);
}

void UInv_Leaf_LabeledValue::SetText_Value(const FText& NewText, bool bCollapse)
{
	if (bCollapse)
	{
		Text_Label->SetVisibility(ESlateVisibility::Collapsed);
        return;
	}
	Text_Value->SetText(NewText);
}

void UInv_Leaf_LabeledValue::NativePreConstruct()
{
	Super::NativePreConstruct();

    // 设置标签文本(Label)的字体大小
    // 获取当前标签文本的字体信息(FSlateFontInfo结构体)
    FSlateFontInfo FontInfo_Label = Text_Label->GetFont();

    // 修改字体大小属性
    // FontSize_Label是类成员变量，存储预设的标签字体大小
    FontInfo_Label.Size = FontSize_Label;

    // 将修改后的字体信息应用回文本组件
    Text_Label->SetFont(FontInfo_Label);

    // 设置值文本(Value)的字体大小
    // 获取当前值文本的字体信息
    FSlateFontInfo FontInfo_Value = Text_Value->GetFont();

    // 修改字体大小属性
    // FontSize_Value是类成员变量，存储预设的值字体大小
    FontInfo_Value.Size = FontSize_Value;

    // 将修改后的字体信息应用回文本组件
    Text_Value->SetFont(FontInfo_Value);
}
