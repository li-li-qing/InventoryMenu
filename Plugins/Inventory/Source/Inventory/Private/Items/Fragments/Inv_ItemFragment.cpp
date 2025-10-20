#include "Items/Fragments/Inv_ItemFragment.h"
#include "Widgets/Composite/Inv_CompositeBase.h"
#include "Widgets/Composite/Inv_Leaf_Image.h"
#include "Widgets/Composite/Inv_Leaf_Text.h"
#include "Widgets/Composite/Inv_Leaf_LabeledValue.h"
#include "EquipmentManagement/EquipActor/Inv_EquipActor.h"

void FInv_HealthPotionFragment::OnConsume(APlayerController* PlayerController)
{
	// 这里可以实现具体的回血逻辑，比如增加玩家的生命值

	GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Green, FString::Printf(TEXT("使用血瓶恢复了:%f"), GetValue()));
}

void FInv_ManaPotionFragment::OnConsume(APlayerController* PlayerController)
{
	GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Green, FString::Printf(TEXT("使用蓝瓶恢复了:%f"), GetValue()));
}

void FInv_StrengModifier::OnEquip(APlayerController* PlayerController)
{
	GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Green, FString::Printf(TEXT("装备增加了:%f 点力量"), GetValue()));
}

void FInv_StrengModifier::OnUnEquip(APlayerController* PlayerController)
{
	GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Red, FString::Printf(TEXT("卸下减少了:%f 点力量"), GetValue()));
}

void FInv_ArmorModifier::OnEquip(APlayerController* PlayerController)
{
	GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Green, FString::Printf(TEXT("装备增加了:%f 点防御力"), GetValue()));
}

void FInv_ArmorModifier::OnUnEquip(APlayerController* PlayerController)
{
	GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Red, FString::Printf(TEXT("卸下减少了:%f 点防御力"), GetValue()));
}
void FInv_AttackModifier::OnEquip(APlayerController* PlayerController)
{
	GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Red, FString::Printf(TEXT("装备增加了:%f 点攻击力"), GetValue()));
}

void FInv_AttackModifier::OnUnEquip(APlayerController* PlayerController)
{
	GEngine->AddOnScreenDebugMessage(-1, 5.f, FColor::Red, FString::Printf(TEXT("卸下减少了:%f 点攻击力"), GetValue()));
}
void FInv_EquipmentFragment::OnEquip(APlayerController* PlayerController)
{
	if (bEquipped)return;
	bEquipped = true;
	// 遍历所有装备修饰符并触发它们的装备效果
	for (TInstancedStruct<FInv_EquipmenModifier>& Modifier : EquipModifiers)
	{
		FInv_EquipmenModifier& ModRef = Modifier.GetMutable();
		ModRef.OnEquip(PlayerController);
	}
}

void FInv_EquipmentFragment::OnUnEquip(APlayerController* PlayerController)
{
	if (!bEquipped)return;
	bEquipped = false;
	// 遍历所有装备修饰符并触发它们的卸下效果
	for (TInstancedStruct<FInv_EquipmenModifier>& Modifier : EquipModifiers)
	{
		FInv_EquipmenModifier& ModRef = Modifier.GetMutable();
		ModRef.OnUnEquip(PlayerController);
	}
}

void FInv_EquipmentFragment::Assimilate(UInv_CompositeBase* Composite) const
{
	FInv_InventoryItemFragment::Assimilate(Composite);

	for (const TInstancedStruct<FInv_EquipmenModifier>& Modifier : EquipModifiers)
	{
		const FInv_EquipmenModifier& ModRef = Modifier.Get();
		ModRef.Assimilate(Composite);
	}
}

void FInv_EquipmentFragment::Manifest()
{
	FInv_InventoryItemFragment::Manifest();
	for (TInstancedStruct<FInv_EquipmenModifier>& Modifier : EquipModifiers)
	{
		FInv_EquipmenModifier& ModRef = Modifier.GetMutable();
		ModRef.Manifest();
	}
}

AInv_EquipActor* FInv_EquipmentFragment::SpawnAttachedActor(USkeletalMeshComponent* AttachMeshComponent) const
{
	//确保传入的骨骼网格组件和装备Actor类有效 
	if (!IsValid(AttachMeshComponent) || !IsValid(EquipActorClass)) return nullptr;
	// 在世界中生成装备Acto 
	AInv_EquipActor* SpawnedActor = AttachMeshComponent->GetWorld()->SpawnActor<AInv_EquipActor>(EquipActorClass);
	// 将生成的Actor附加到指定的骨骼网格组件上
	// 使用SnapToTargetNotIncludingScale规则，保持相对位置但不缩放
	SpawnedActor->AttachToComponent(AttachMeshComponent, FAttachmentTransformRules::SnapToTargetNotIncludingScale,
	                                SocketAttachPoint);
	return SpawnedActor;
}

void FInv_EquipmentFragment::DestroyAttachedActor() const
{
	// 如果装备的Actor有效,就直接销毁
	if (EquippedActor.IsValid())
	{
		EquippedActor->Destroy();
	}
}

void FInv_EquipmentFragment::SetEquippedActor(AInv_EquipActor* EquipActor)
{
	EquippedActor = EquipActor;
}

void FInv_InventoryItemFragment::Assimilate(UInv_CompositeBase* Composite) const
{
	// 检查组件标签是否匹配当前片段标签
	if (!MatchesWidgetTag(Composite)) return;

	// 如果匹配，将UI组件设置为展开状态(可见)
	Composite->Expand();
}

bool FInv_InventoryItemFragment::MatchesWidgetTag(const UInv_CompositeBase* Composite) const
{
	// 获取UI组件的标签并与当前片段的标签进行精确匹配
	return Composite->GetFragmentTag().MatchesTagExact(GetFragmentTag());
}

void FInv_ImageFragment::Assimilate(UInv_CompositeBase* Composite) const
{
	// 1. 调用父类的基础同化逻辑
	FInv_InventoryItemFragment::Assimilate(Composite);

	// 2. 再次检查标签匹配(双重验证)
	if (!MatchesWidgetTag(Composite)) return;

	// 3. 尝试将通用组件转换为具体的图像组件
	UInv_Leaf_Image* Image = Cast<UInv_Leaf_Image>(Composite);

	// 4. 验证转换是否成功
	if (!IsValid(Image)) return;

	// 5. 设置图像属性
	Image->SetImage(Icon); // 设置图标纹理
	Image->SetBoxSize(IconDimensions); // 设置容器尺寸
	Image->SetImageSize(IconDimensions); // 设置图像显示尺寸
}

void FInv_TextFragment::Assimilate(UInv_CompositeBase* Composite) const
{
	// 调用父类基础同化逻辑
	FInv_InventoryItemFragment::Assimilate(Composite);
	if (!MatchesWidgetTag(Composite)) return;

	// 尝试转换为文本组件
	UInv_Leaf_Text* LeafText = Cast<UInv_Leaf_Text>(Composite);
	if (!IsValid(LeafText)) return;

	// 设置文本内容
	LeafText->SetText(FragmentText);
}

void FInv_LabeledNumberFragment::Manifest()
{
	// 调用父类初始化逻辑
	FInv_InventoryItemFragment::Manifest();

	// 如果设置了随机化标志，在初始化时生成随机值
	if (bRandomizeOnManifest)
	{
		// 在最小值和最大值之间生成随机数
		Value = FMath::RandRange(Min, Max);
	}

	// 重置随机化标志，避免重复随机化
	bRandomizeOnManifest = false;
}


void FInv_LabeledNumberFragment::Assimilate(UInv_CompositeBase* Composite) const
{
	// 调用父类基础同化逻辑
	FInv_InventoryItemFragment::Assimilate(Composite);

	// 检查标签匹配
	if (!MatchesWidgetTag(Composite)) return;

	// 尝试转换为带标签的值组件
	UInv_Leaf_LabeledValue* LabeledValue = Cast<UInv_Leaf_LabeledValue>(Composite);
	if (!IsValid(LabeledValue)) return;

	// 设置标签文本和折叠状态
	LabeledValue->SetText_Label(Text_Label, bCollapseLabel);

	// 配置数字格式化选项
	FNumberFormattingOptions Options;
	Options.MinimumFractionalDigits = MinFractionalDigits; // 最小小数位数
	Options.MaximumFractionalDigits = MaxFractionalDigits; // 最大小数位数

	// 设置格式化后的数值和折叠状态
	LabeledValue->SetText_Value(FText::AsNumber(Value, &Options), bCollapseValue);
}


void FInv_ConsumableFragment::OnConsume(APlayerController* PlayerController)
{
	// 遍历所有修饰符并触发它们的消耗效果
	for (TInstancedStruct<FInv_ConsumeModifier>& Modifier : ConsumeModifiers)
	{
		// 获取可修改的修饰符引用
		FInv_ConsumeModifier& ModRef = Modifier.GetMutable();
		// 调用修饰符的消耗逻辑
		ModRef.OnConsume(PlayerController);
	}
}

void FInv_ConsumableFragment::Assimilate(UInv_CompositeBase* Composite) const
{
	// 调用父类基础同化逻辑
	FInv_InventoryItemFragment::Assimilate(Composite);

	// 遍历所有修饰符并让它们同化到UI组件
	for (const TInstancedStruct<FInv_ConsumeModifier>& Modifier : ConsumeModifiers)
	{
		const FInv_ConsumeModifier& ModRef = Modifier.Get();
		ModRef.Assimilate(Composite);
	}
}

void FInv_ConsumableFragment::Manifest()
{
	// 调用父类初始化逻辑
	FInv_InventoryItemFragment::Manifest();

	// 遍历所有修饰符并初始化它们
	for (TInstancedStruct<FInv_ConsumeModifier>& Modifier : ConsumeModifiers)
	{
		FInv_ConsumeModifier& ModRef = Modifier.GetMutable();
		ModRef.Manifest();
	}
}
