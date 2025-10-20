// 防止头文件重复包含
#pragma once

// 包含UE核心头文件
#include "CoreMinimal.h"	
// 包含用户控件基类头文件
#include "Blueprint/UserWidget.h"
// 包含生成反射代码所需的头文件
#include "Inv_InfoMessage.generated.h"
// 文本组件的前置声明（Text）
class UTextBlock;
/**
 * 功能: 这个组件用来显示一些信息,比如拾取物品,背包满了 在屏幕上显示提示框 、等等情况
 */
UCLASS()
class INVENTORY_API UInv_InfoMessage : public UUserWidget
{
	// 生成反射代码
	GENERATED_BODY()
	
public:

	// 功能：控件初始化时自动调用
	virtual void NativeOnInitialized() override;


	// 功能 : 显示信息
	// BlueprintImplementableEvent : 只能在蓝图中实现
	// Category : 设置类别 为 Inventory
	UFUNCTION(BlueprintImplementableEvent,Category = "Inventory")
	void MessageShow();

	// 功能 : 隐藏信息
	// BlueprintImplementableEvent : 只能在蓝图中实现
	// Category : 设置类别 为 Inventory
	UFUNCTION(BlueprintImplementableEvent, Category = "Inventory")
	void MessageHide();

	// 功能 : 设置显示信息内容
	// const FString& Message : 需要显示的具体内容
	void SetMessage(const FText& Message);
private:
	// 功能 : 绑定的文本控件
	// meta = (BindWidget) : 自动关联蓝图中同名控件
	UPROPERTY(meta = (BindWidget))
	TObjectPtr<UTextBlock> Text_Message;

	// 功能 : 信息显示的时间
	UPROPERTY(EditAnywhere,Category = "Inventory")
	float MessageLifetime{3.f};

	// 功能 : 定时器句柄,用于 管理和控制定时任务
	FTimerHandle MessageTimer;

	// 功能 : 当前是否有信息正在显示（防止重复触发）
	bool bIsMessageActive{false};
};
