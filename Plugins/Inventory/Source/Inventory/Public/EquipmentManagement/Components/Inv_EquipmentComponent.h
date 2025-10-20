// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameplayTagContainer.h"
#include "Components/ActorComponent.h"
#include "Inv_EquipmentComponent.generated.h"

struct FInv_ItemManifest;
class UInv_InventoryItem;
class UInv_InventoryComponent;
class APlayerController;
class UskeletalmeshComponent;
class AInv_EquipActor;
struct FInv_EquipmentFragment;
/**
 * @brief 这个类是用于当玩家佩戴装备后,玩家身上有相应的装备显示
 */
UCLASS(ClassGroup=(Custom), meta=(BlueprintSpawnableComponent), Blueprintable)
class INVENTORY_API UInv_EquipmentComponent : public UActorComponent
{
	GENERATED_BODY()

public:
	/**
	 * @brief 设置拥有的骨骼网格体
	 * @param OwningSkeletalMeshComponent 
	 */
	void SetOwningSkeletalMesh(USkeletalMeshComponent* OwningMesh);

	/**
	 * @brief 设置是否为代理网格
	 * @param bProxy 
	 */
	void SetIsProxy(bool bProxy){bIsProxy = bProxy;}

	/**
	 * @brief 初始化角色
	 * @param PlayerController 
	 */
	void InitializeOwner(APlayerController* PlayerController);
	
protected:
	// Called when the game starts
	virtual void BeginPlay() override;

private:
	TWeakObjectPtr<UInv_InventoryComponent> InventoryComponent;
	TWeakObjectPtr<APlayerController> OwningPlayerController;
	TWeakObjectPtr<USkeletalMeshComponent> OwningSkeletalMeshComponent;
	/**
	 * @brief 当佩戴装备的时候调用
	 * @param EquippedItem 
	 */
	UFUNCTION()
	void OnItemEquipped(UInv_InventoryItem* EquippedItem);
	/**
	 * @brief 当取消佩戴装备的时候调用
	 * @param EquippedItem 
	 */
	UFUNCTION()
	void OnItemUnequipped(UInv_InventoryItem* UnequippedItem);
	/**
	 * @brief 初始化玩家控制器
	 * @details 当多人游戏中,组件在玩家控制器获取到角色之前初始化,会导致无法获得正确的pawn,这个函数是用来处理这个的
	 */
	void InitPlayerController();
	/**
	 * @brief 初始化库存组件
	 */
	void InitInventoryComponent();

	/**
	 * @brief 生成并初始化一个装备Actor，将其附加到指定的骨骼网格组件上
	 * @param EquipmentFragment 装备片段数据，包含装备的生成规则和属性
	 * @param Manifest 物品的清单数据
	 * @param AttachMesh 要附加到的骨骼网格组件
	 * @return 生成的装备Actor指针
	 */
	AInv_EquipActor* SpawnEquippedActor(FInv_EquipmentFragment* EquipmentFragment, const FInv_ItemManifest& Manifest,
	                                    USkeletalMeshComponent* AttachMesh);

	// 存放所有的装备Actor
	UPROPERTY()
	TArray<TObjectPtr<AInv_EquipActor>> EquippedActors;
	/**
	 * @brief 在已装备的装备中查找符合指定装备类型的装备Actor
	 * @param 要查找的装备类型标签（GameplayTag）
	 * @details 当销毁装备的时候,要查询要销毁的是哪件装备
	 * @return 如果找到则返回对应的AInv_EquipActor指针，否则返回nullptr
	 */
	AInv_EquipActor* FindEquippedActor(const FGameplayTag& EquipmentTypeTag);
	/**
	 * @brief 移除并销毁指定装备类型的已装备Actor
	 * @param EquipmentTypeTag 要移除的装备类型标签（GameplayTag）
	 */
	void RemoveEquippedActor(const FGameplayTag& EquipmentTypeTag);

	UFUNCTION()
	void OnPossessedPawnChange(APawn* OldPawn,APawn* NewPawn);

	// 是否是预览网格
	bool bIsProxy{false};

};
