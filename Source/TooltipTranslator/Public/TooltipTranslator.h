// Copyright TooltipTranslator Team. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Modules/ModuleManager.h"

class FTooltipTranslatorModule : public IModuleInterface
{
public:
	/** IModuleInterface implementation */
	virtual void StartupModule() override;
	virtual void ShutdownModule() override;
	virtual bool IsGameModule() const override { return false; }

private:
	void RegisterSettings();
	void UnregisterSettings();
	void RegisterMenuExtensions();
	void UnregisterMenuExtensions();
	void OpenSettingsWindow();
	
	TSharedPtr<FExtender> MenuExtender;
	TSharedPtr<FExtender> ToolbarExtender;
};
