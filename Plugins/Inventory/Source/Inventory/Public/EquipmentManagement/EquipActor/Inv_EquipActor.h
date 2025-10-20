// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "GameplayTagContainer.h"
#include "Inv_EquipActor.generated.h"

/**
 * @brief 这个类是当玩家佩戴一件装备的时候,我们要生成一个actor给玩家穿上
 */
UCLASS()
class INVENTORY_API AInv_EquipActor : public AActor
{
	GENERATED_BODY()

public:
	// Sets default values for this actor's properties
	AInv_EquipActor();

	FGameplayTag GetEquipmentType() const {return EquipmentType;}
	void SetEquipmentType(FGameplayTag Type) {EquipmentType = Type;}
private:
	UPROPERTY(EditAnywhere,Category="Inventory")
	FGameplayTag EquipmentType;
};
