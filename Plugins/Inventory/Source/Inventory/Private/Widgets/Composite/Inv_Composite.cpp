// Fill out your copyright notice in the Description page of Project Settings.


#include "Widgets/Composite/Inv_Composite.h"
#include "Blueprint/WidgetTree.h"
void UInv_Composite::NativeOnInitialized()
{
	Super::NativeOnInitialized();

	// 使用WidgetTree的ForEachWidget方法遍历所有子Widget
	WidgetTree->ForEachWidget([this](UWidget* Widget)
	{
		// 尝试将当前Widget转换为UInv_CompositeBase类型
		// 使用结构化绑定和if语句的组合（C++17特性）
		if (UInv_CompositeBase* Composite = Cast<UInv_CompositeBase>(Widget); IsValid(Composite))
		{
			// 如果转换成功且对象有效，将其添加到Children数组中
			Children.Add(Composite);

			// 调用Composite的Collapse方法将其设置为隐藏状态
			Composite->Collapse();
		}
	});
}

void UInv_Composite::ApplyFunction(FuncType Function)
{
	Super::ApplyFunction(Function);

	// 对每个子组件调用ApplyFunction方法，传入相同的Function参数
	for (TObjectPtr<UInv_CompositeBase>& Child : Children)
	{
		Child->ApplyFunction(Function);
	}
}

void UInv_Composite::Collapse()
{
	Super::Collapse();
	// 将所有子组件都设置为隐藏
	for (TObjectPtr<UInv_CompositeBase>& Child : Children)
	{
		Child->Collapse();
	}
}
