// Fill out your copyright notice in the Description page of Project Settings.


#include "EquipmentManagement/ProxyMesh/Inv_ProxyMesh.h"

#include "EquipmentManagement/Components/Inv_EquipmentComponent.h"
#include "GameFramework/Character.h"


// Sets default values
AInv_ProxyMesh::AInv_ProxyMesh()
{
	// Set this actor to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = false;
	SetReplicates(false);
	// 设置根组件
	RootComponent = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));

	// 创建预览网格
	SkeletalMeshComponent = CreateDefaultSubobject<USkeletalMeshComponent>("SkeletalMeshComponent");
	SkeletalMeshComponent->SetupAttachment(RootComponent);

	// 创建装备组件
	EquipmentComponent = CreateDefaultSubobject<UInv_EquipmentComponent>(TEXT("Equipment"));
	// 把预览网格传入给装备组件
	EquipmentComponent->SetOwningSkeletalMesh(SkeletalMeshComponent);
	// 告诉装备组件,这是一个预览网格
	EquipmentComponent->SetIsProxy(true);
	
}

// Called when the game starts or when spawned
void AInv_ProxyMesh::BeginPlay()
{
	Super::BeginPlay();
	// 设置一个定时器,用于初始化,条件不满足的时候,将在下一帧重新尝试初始化
	DelayedInitialization();
}

void AInv_ProxyMesh::DelayedInitialzeOwner()
{
	UWorld* World = GetWorld();
	if (!IsValid(World))
	{
		DelayedInitialization();
		return;
	}

	APlayerController* PlayerController = World->GetFirstPlayerController();
	if (!IsValid(PlayerController))
	{
		DelayedInitialization();
		return;
	}

	ACharacter* Character = Cast<ACharacter>(PlayerController->GetPawn());
	if (!IsValid(Character))
	{
		DelayedInitialization();
		return;
	}
	USkeletalMeshComponent* CharacterMeshComponent = Character->GetMesh();
	if (!IsValid(CharacterMeshComponent))
	{
		DelayedInitialization();
		return;
	}
	SourceMesh = CharacterMeshComponent;
	SkeletalMeshComponent->SetSkeletalMesh(SourceMesh->GetSkeletalMeshAsset());
	SkeletalMeshComponent->SetAnimInstanceClass(SourceMesh->GetAnimInstance()->GetClass());

	EquipmentComponent->InitializeOwner(PlayerController);
}

void AInv_ProxyMesh::DelayedInitialization()
{
	FTimerDelegate TimerDelegate;;
	TimerDelegate.BindUObject(this,&ThisClass::DelayedInitialzeOwner);
	GetWorld()->GetTimerManager().SetTimerForNextTick(TimerDelegate);
}
