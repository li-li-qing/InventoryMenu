// Fill out your copyright notice in the Description page of Project Settings.


#include "EquipmentManagement/Components/Inv_EquipmentComponent.h"

#include "EquipmentManagement/EquipActor/Inv_EquipActor.h"
#include "GameFramework/Character.h"
#include "GameFramework/PlayerController.h"
#include "InventoryManagement/Components/Inv_InventoryComponent.h"
#include "InventoryManagement/Utils/Inv_InventoryStatics.h"
#include "Items/Inv_InventoryItem.h"
#include "Items/Fragments/Inv_ItemFragment.h"


void UInv_EquipmentComponent::SetOwningSkeletalMesh(USkeletalMeshComponent* OwningMesh)
{
	OwningSkeletalMeshComponent = OwningMesh;
}

void UInv_EquipmentComponent::InitializeOwner(APlayerController* PlayerController)
{
	if (IsValid(PlayerController))
	{
		OwningPlayerController = PlayerController;
	}
	InitInventoryComponent();
}

void UInv_EquipmentComponent::BeginPlay()
{
	Super::BeginPlay();
	InitPlayerController();
}
void UInv_EquipmentComponent::InitPlayerController()
{
	// 获得当前操控的玩家控制器
	OwningPlayerController = Cast<APlayerController>(GetOwner());
	if (OwningPlayerController.IsValid())
	{
		// 获得当前的玩家
		ACharacter* OwnerCharacter = Cast<ACharacter>(OwningPlayerController->GetPawn());
		if (IsValid(OwnerCharacter))
		{
	
			OnPossessedPawnChange(nullptr,OwnerCharacter);
		}
		else
		{
			// 绑定当拥有的pawn变更的时候调用 当玩家控制器控制的Pawn发生变化时，会自动调用OnPossessedPawnChange方法
			OwningPlayerController->OnPossessedPawnChanged.AddDynamic(this,&ThisClass::OnPossessedPawnChange);
		}
	}
}
void UInv_EquipmentComponent::OnPossessedPawnChange(APawn* OldPawn, APawn* NewPawn)
{
	// 获得当前的玩家
	ACharacter* OwnerCharacter = Cast<ACharacter>(OwningPlayerController->GetPawn());
	if (IsValid(OwnerCharacter))
	{
		// 获得当前玩家的骨骼
		OwningSkeletalMeshComponent = OwnerCharacter->GetMesh();
	}
	InitInventoryComponent();
}
void UInv_EquipmentComponent::InitInventoryComponent()
{
	// 获得库存组件
	InventoryComponent = UInv_InventoryStatics::GetInventoryComponent(OwningPlayerController.Get());
	if (!InventoryComponent.IsValid())return;
	// 如果库存组件中的当佩戴装备的委托未被绑定事件,则绑定当前类中的佩戴装备事件
	if (!InventoryComponent->OnItemEquipped.IsAlreadyBound(this, &ThisClass::OnItemEquipped))
	{
		InventoryComponent->OnItemEquipped.AddDynamic(this, &ThisClass::OnItemEquipped);
	}
	// 如果库存组件中的当取消佩戴装备的委托未被绑定事件,则绑定当前类中的取消佩戴装备事件
	if (!InventoryComponent->OnItemUnequipped.IsAlreadyBound(this, &ThisClass::OnItemUnequipped))
	{
		InventoryComponent->OnItemUnequipped.AddDynamic(this, &ThisClass::OnItemUnequipped);
	}
}

AInv_EquipActor* UInv_EquipmentComponent::SpawnEquippedActor(FInv_EquipmentFragment* EquipmentFragment,
                                                             const FInv_ItemManifest& Manifest,
                                                             USkeletalMeshComponent* AttachMesh)
{
	// 1. 使用EquipmentFragment生成并附加装备Actor
	// 调用EquipmentFragment的SpawnAttachedActor方法实际生成Actor
	AInv_EquipActor* SpawnedEquipActor = EquipmentFragment->SpawnAttachedActor(AttachMesh);

	// 2. 设置装备类型
	// 从EquipmentFragment获取装备类型并设置到生成的Actor上
	SpawnedEquipActor->SetEquipmentType(EquipmentFragment->GetEquipmentType());

	// 3. 设置所有者
	// 将当前组件的拥有者设置为装备Actor的拥有者
	// 通常用于归属判定和伤害计算等
	SpawnedEquipActor->SetOwner(GetOwner());

	// 4. 将生成的Actor回设到EquipmentFragment中
	// 这样EquipmentFragment可以跟踪它生成的Actor
	EquipmentFragment->SetEquippedActor(SpawnedEquipActor);

	return SpawnedEquipActor;
}

AInv_EquipActor* UInv_EquipmentComponent::FindEquippedActor(const FGameplayTag& EquipmentTypeTag)
{
	// 使用FindByPredicate在EquippedActors数组中查找符合条件的元素
	// EquippedActors是一个存储已装备Actor指针的数组（TObjectPtr<AInv_EquipActor>）
	TObjectPtr<AInv_EquipActor>* FoundActor = EquippedActors.FindByPredicate(
		// 使用lambda表达式作为谓词（Predicate）函数
		[&EquipmentTypeTag](const AInv_EquipActor* EquippedActor)
		{
			// 检查当前装备Actor的类型标签是否与传入的标签完全匹配
			// MatchesTagExact表示需要完全匹配（不包含父标签）
			return EquippedActor->GetEquipmentType().MatchesTagExact(EquipmentTypeTag);
		});
    
	// 如果找到则返回解引用的指针，否则返回nullptr
	return FoundActor ? *FoundActor : nullptr;
}

void UInv_EquipmentComponent::RemoveEquippedActor(const FGameplayTag& EquipmentTypeTag)
{
	// 首先查找指定类型的已装备Actor
	// 使用之前定义的FindEquippedActor函数进行查找
	AInv_EquipActor* EquippedActor= FindEquippedActor(EquipmentTypeTag);
	if (!IsValid(EquippedActor)) return;
	// 从EquippedActors数组中移除该Actor的引用
	EquippedActors.Remove(EquippedActor);
	// 销毁该装备Actor
	EquippedActor->Destroy();
}



void UInv_EquipmentComponent::OnItemEquipped(UInv_InventoryItem* EquippedItem)
{
	if (!IsValid(EquippedItem))return;
	if (!OwningPlayerController->HasAuthority()) return;
	// 获取这个装备物品的所有片段
	FInv_ItemManifest& ItemManifest = EquippedItem->GetItemManifestMutable();
	// 查询片段中的装备片段
	FInv_EquipmentFragment* EquipmentFragment = ItemManifest.GetFragmentOfTypeMutable<FInv_EquipmentFragment>();
	if (!EquipmentFragment) return;

	// 代理网格不需要增加属性的操作
	if (!bIsProxy)
	{
		// 调用装备片段中的佩戴装备函数
		EquipmentFragment->OnEquip(OwningPlayerController.Get());
	}
	
	if (!OwningSkeletalMeshComponent.IsValid()) return;
	// 获取装备生成的Actor
	AInv_EquipActor* SpawnedEquipActor = SpawnEquippedActor(EquipmentFragment, ItemManifest,
	                                                        OwningSkeletalMeshComponent.Get());

	EquippedActors.Add(SpawnedEquipActor);
}

void UInv_EquipmentComponent::OnItemUnequipped(UInv_InventoryItem* UnequippedItem)
{
	if (!IsValid(UnequippedItem))return;
	if (!OwningPlayerController->HasAuthority()) return;
	// 获取这个装备物品的所有片段
	FInv_ItemManifest& ItemManifest = UnequippedItem->GetItemManifestMutable();
	// 查询片段中的装备片段
	FInv_EquipmentFragment* EquipmentFragment = ItemManifest.GetFragmentOfTypeMutable<FInv_EquipmentFragment>();
	if (!EquipmentFragment) return;
	// 代理网格不需要增加属性的操作
	if (!bIsProxy)
	{
		// 调用装备片段中的取消佩戴装备函数
		EquipmentFragment->OnUnEquip(OwningPlayerController.Get());
	}
	// 移除装备Actor
	RemoveEquippedActor(EquipmentFragment->GetEquipmentType());
}

