
#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "GameplayTagContainer.h"
#include "Inv_CompositeBase.generated.h"

/**
 * @brief 组合物品基础类
 */
UCLASS()
class INVENTORY_API UInv_CompositeBase : public UUserWidget
{
	GENERATED_BODY()

public:
	
	FGameplayTag GetFragmentTag() const { return FragmentTag; }
	void SetFragmentTag(const FGameplayTag& NewTag) { FragmentTag = NewTag; }

	// 定义了一个名为FuncType的类型别名，它表示一个接受UInv_CompositeBase*参数且无返回值的函数类型
	// TFunction<void(UInv_CompositeBase*)>是UE中的一种函数包装器类型
	using FuncType = TFunction<void(UInv_CompositeBase*)>;

	// 声明一个虚函数ApplyFunction，它接受一个FuncType类型的参数Function
	// 这个函数的作用是应用传入的函数到某个对象上
	virtual void ApplyFunction(FuncType Function) {}

	/**
	 * @brief 设置成隐藏
	 * @return void
	 */
	virtual void Collapse();
	/**
	 * @brief 设置为可见
	 * @return void
	 */
	void Expand();
private:

	// 片段标签
	UPROPERTY(EditAnywhere,Category = "Inventory")
	FGameplayTag FragmentTag;
};
