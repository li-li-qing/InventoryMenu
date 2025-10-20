// Copyright Epic Games, Inc. All Rights Reserved.

#pragma once

#include "Modules/ModuleManager.h"

// 定义日志分类
// LogInventory : 将不同模块或系统的日志分组
// Log : 指定该分类的默认日志级别
// All : 编译时启用级别：All（所有级别）
DECLARE_LOG_CATEGORY_EXTERN(LogInventory, Log, All);


class FInventoryModule : public IModuleInterface
{
public:

	/** IModuleInterface implementation */
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;
};
