
#include "Items/Manifest/Inv_ItemManifest.h"
#include "Items/Inv_InventoryItem.h"
#include "Items/Fragments/Inv_ItemFragment.h"
#include "Items/Components/Inv_ItemComponent.h"
#include "Widgets/Composite/Inv_CompositeBase.h"


UInv_InventoryItem* FInv_ItemManifest::Manifest(UObject* NewOuter)
{
    // 创建新的库存物品实例
    // 使用NewObject模板函数创建UObject派生类实例
    // 参数说明：
    // - NewOuter: 新对象的外层对象(负责内存管理)
    // - UInv_InventoryItem::StaticClass(): 指定要创建的类类型
	UInv_InventoryItem* Item = NewObject<UInv_InventoryItem>(NewOuter,UInv_InventoryItem::StaticClass());
    // 将当前Manifest数据设置到新物品中
    // 使用拷贝方式传递Manifest数据
	Item->SetItemManifest(*this);

    // 遍历物品的所有Fragment并调用它们的Manifest方法
    // 获取可修改的物品Fragment数组
    // GetItemManifestMutable()获取可修改的Manifest引用
    // GetFragmentsMutable()获取可修改的Fragment数组
    for (TInstancedStruct<FInv_ItemFragment>& Fragment : Item->GetItemManifestMutable().GetFragmentsMutable())
    {
        // 获取可修改的Fragment引用并调用Manifest方法
        // GetMutable()返回Fragment的可修改引用
        // Manifest()可能是Fragment的初始化或设置方法
        Fragment.GetMutable().Manifest();
    }
    ClearFragments();
	return Item;
}

void FInv_ItemManifest::AssimilateInventoryFragments(UInv_CompositeBase* Composite) const
{
    // 获取当前清单(Manifest)中所有类型为FInv_InventoryItemFragment的片段
    // GetAllFragmentOfType是模板函数，返回指定类型Fragment的常量指针数组
    const TArray<const FInv_InventoryItemFragment*>& InventoryItemFragments = GetAllFragmentOfType<FInv_InventoryItemFragment>();

    // 使用范围for循环遍历所有找到的Fragment
    for (const FInv_InventoryItemFragment* Fragment : InventoryItemFragments)
    {
        // 对每个Fragment，调用Composite的ApplyFunction方法
        // 这里传入一个lambda函数作为参数
        Composite->ApplyFunction([Fragment](UInv_CompositeBase* InComposite)
        {
                // 在lambda函数内部，调用Fragment的Assimilate方法
                // 将当前UI组件(InComposite)传递给Fragment的同化逻辑
                Fragment->Assimilate(InComposite);
        });
    }
}

void FInv_ItemManifest::SpawnPickupActor(UObject* WorldContextObject, const FVector& SpawnLocation, const FRotator& SpawnRotation)
{
    // 安全检查：确保PickupActorClass和WorldContextObject有效
    if (!IsValid(PickupActorClass) || !IsValid(WorldContextObject)) return;

    // 在世界中生成物品Actor：
    // 1. 使用预设的PickupActorClass作为生成类型
    // 2. 在指定的位置和旋转角度生成
    AActor* SpawnedActor = WorldContextObject->GetWorld()->SpawnActor<AActor>(
        PickupActorClass,
        SpawnLocation,
        SpawnRotation);

    // 检查Actor是否生成成功
    if (!IsValid(SpawnedActor)) return;

    // 在生成的Actor上查找物品组件
    // FindComponentByClass: 查找指定类型的组件
    UInv_ItemComponent* ItemComponent = SpawnedActor->FindComponentByClass<UInv_ItemComponent>();

    // 确保物品组件存在（check会在开发模式下断言失败）
    check(ItemComponent);

    // 初始化物品组件的清单数据
    // *this: 将当前ItemManifest的副本传递给组件
    ItemComponent->InitItemManifest(*this);
}

void FInv_ItemManifest::ClearFragments()
{
    for (TInstancedStruct<FInv_ItemFragment>& Fragment : Fragments)
    {
		Fragment.Reset();

    }
	Fragments.Empty();
}
