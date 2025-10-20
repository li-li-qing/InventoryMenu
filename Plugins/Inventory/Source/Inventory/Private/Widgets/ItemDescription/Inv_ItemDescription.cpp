// Fill out your copyright notice in the Description page of Project Settings.


#include "Widgets/ItemDescription/Inv_ItemDescription.h"
#include "Components/SizeBox.h"

FVector2D UInv_ItemDescription::GetBoxSize() const
{
	// 返回所需的尺寸，如果SizeBox为空则返回零向量
	return SizeBox ? SizeBox->GetDesiredSize() : FVector2D::ZeroVector;
}
