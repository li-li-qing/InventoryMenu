// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "Inv_ProxyMesh.generated.h"

class UInv_EquipmentComponent;
class USkeletalMeshComponent;
/**
 * @brief 背包中的角色预览网格
 */
UCLASS()
class INVENTORY_API AInv_ProxyMesh : public AActor
{
	GENERATED_BODY()

public:
	// Sets default values for this actor's properties
	AInv_ProxyMesh();

	// 获得代理网格体
	USkeletalMeshComponent* GetMesh()const {return SkeletalMeshComponent;}

protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

private:
	// 源骨骼体
	UPROPERTY()
	TWeakObjectPtr<USkeletalMeshComponent> SourceMesh;
	
	// 获得当前装备
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<UInv_EquipmentComponent> EquipmentComponent;

	// 预览网格的骨骼体
	UPROPERTY(VisibleAnywhere)
	TObjectPtr<USkeletalMeshComponent> SkeletalMeshComponent;

	FTimerHandle TimerForNextTick;
	/**
	 * @brief 设置定时器的回调
	 */
	void DelayedInitialzeOwner();
	/**
	 * @brief 设置定时器的函数
	 */
	void DelayedInitialization();
};
