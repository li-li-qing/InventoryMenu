// Fill out your copyright notice in the Description page of Project Settings.


#include "Interaction/Inv_HighLightableStaticMesh.h"

void UInv_HighLightableStaticMesh::Highlight_Implementation()
{
	// 设置 覆盖材质, 这里会使用刚制作的高光材质
	SetOverlayMaterial(HighlightMaterial);
}

void UInv_HighLightableStaticMesh::UnHighlight_Implementation()
{
	// 设置为空
	SetOverlayMaterial(nullptr);
}
