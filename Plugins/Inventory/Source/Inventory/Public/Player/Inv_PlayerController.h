

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "Inv_PlayerController.generated.h"

class UInputMappingContext;	// 输入映射上下文
class UInputAction;		// 输入动作
class UInv_HUDWidget;	// 自己定义的HUD组件
class UInv_InventoryComponent; // 自身添加的 背包组件

UCLASS()
class INVENTORY_API AInv_PlayerController : public APlayerController
{
	GENERATED_BODY()


public:
	AInv_PlayerController();
	// 每帧调用 的函数
	virtual void Tick(float DeltaTime)override;
	// 切换背包动作的回调函数 为了方便以后在蓝图中可以使用按钮点击关闭背包,这里放在了public下
	UFUNCTION(BlueprintCallable)
	void ToggleInventory();
protected:

	// 当游戏开始的时候调用
	virtual void BeginPlay() override;

	// 此函数在Controller初始化时自动调用，用于设置输入绑定
	virtual void SetupInputComponent() override;


private:

	// 输入动作 PrimaryInteractAction 的回调函数
	void PrimaryInteract();

	// 创建 HUDWidget
	void CreateHUDWidget();

	// 射线追踪 物体
	void TraceForItem();

	// 获取自身的 背包 组件
	TWeakObjectPtr<UInv_InventoryComponent> InventoryComponent;


	// 输入映射上下文
	UPROPERTY(EditDefaultsOnly, Category = "Inventory")
	TArray<UInputMappingContext*> DefaultMappingContexts;

	// 主要 交互的动作(指的是拾取物品)
	UPROPERTY(EditDefaultsOnly, Category = "Inventory")
	TObjectPtr<UInputAction> PrimaryInteractAction;

	// 打开背包 的动作
	UPROPERTY(EditDefaultsOnly, Category = "Inventory")
	TObjectPtr<UInputAction> ToggleInventoryAction;

	// 添加 拾取物品 的标记  一个管类型
	UPROPERTY(EditDefaultsOnly, Category = "Inventory")
	TSubclassOf<UInv_HUDWidget> HUDWidgetClass;


	// 添加 拾取物品 的标记	 一个管实例（防止GC）
	UPROPERTY()
	TObjectPtr<UInv_HUDWidget> HUDWidget;

	// 射线检测的长度
	UPROPERTY(EditDefaultsOnly, Category = "Inventory")
	double TraceLenth;

	// 添加 射线检测 这个可以在编辑器中手动添加要选择的通道,就不容易出问题
	UPROPERTY(EditDefaultsOnly, Category = "Inventory")
	TEnumAsByte<ECollisionChannel> ItemTraceChannel;

	// 当前帧 射线检测到的Actor	
	TWeakObjectPtr<AActor> ThisActor;
	// 上一帧 射线检测到的Actor
	TWeakObjectPtr<AActor> LastActor;
};
