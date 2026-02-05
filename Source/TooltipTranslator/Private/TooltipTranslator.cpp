// Copyright TooltipTranslator Team. All Rights Reserved.

#include "TooltipTranslator.h"
#include "TooltipTranslatorSettings.h"
#include "TooltipTranslatorSettingsWindow.h"
#include "TooltipDetector.h"
#include "ISettingsModule.h"
#include "LevelEditor.h"
#include "Framework/MultiBox/MultiBoxBuilder.h"
#include "Widgets/Docking/SDockTab.h"
#include "Widgets/Layout/SBox.h"

#define LOCTEXT_NAMESPACE "FTooltipTranslatorModule"

static TSharedPtr<FTooltipDetector> GTooltipDetector;

void FTooltipTranslatorModule::StartupModule()
{
	// Register settings
	RegisterSettings();
	
	// Register menu extensions
	RegisterMenuExtensions();

	// Create and start the tooltip detector
	GTooltipDetector = MakeShared<FTooltipDetector>();
	if (GTooltipDetector.IsValid())
	{
		GTooltipDetector->Start();
	}

	UE_LOG(LogTemp, Log, TEXT("TooltipTranslator: Module started"));
}

void FTooltipTranslatorModule::ShutdownModule()
{
	// Stop the tooltip detector
	if (GTooltipDetector.IsValid())
	{
		GTooltipDetector->Stop();
		GTooltipDetector.Reset();
	}
	
	// Unregister menu extensions
	UnregisterMenuExtensions();

	// Unregister settings
	UnregisterSettings();

	UE_LOG(LogTemp, Log, TEXT("TooltipTranslator: Module shutdown"));
}

void FTooltipTranslatorModule::RegisterSettings()
{
	if (ISettingsModule* SettingsModule = FModuleManager::GetModulePtr<ISettingsModule>("Settings"))
	{
		SettingsModule->RegisterSettings("Editor", "Plugins", "TooltipTranslator",
			LOCTEXT("TooltipTranslatorSettingsName", "Tooltip Translator"),
			LOCTEXT("TooltipTranslatorSettingsDescription", "Configure tooltip translation settings"),
			GetMutableDefault<UTooltipTranslatorSettings>()
		);
	}
}

void FTooltipTranslatorModule::UnregisterSettings()
{
	if (ISettingsModule* SettingsModule = FModuleManager::GetModulePtr<ISettingsModule>("Settings"))
	{
		SettingsModule->UnregisterSettings("Editor", "Plugins", "TooltipTranslator");
	}
}

void FTooltipTranslatorModule::RegisterMenuExtensions()
{
	FLevelEditorModule& LevelEditorModule = FModuleManager::LoadModuleChecked<FLevelEditorModule>("LevelEditor");
	
	// Add to Tools menu
	MenuExtender = MakeShareable(new FExtender());
	MenuExtender->AddMenuExtension("Programming", EExtensionHook::After, nullptr,
		FMenuExtensionDelegate::CreateLambda([this](FMenuBuilder& Builder)
		{
			Builder.AddMenuEntry(
				LOCTEXT("TooltipTranslatorMenu", "Tooltip Translator Settings"),
				LOCTEXT("TooltipTranslatorMenuTooltip", "Open Tooltip Translator settings window to configure API key and translation options"),
				FSlateIcon(),
				FUIAction(FExecuteAction::CreateRaw(this, &FTooltipTranslatorModule::OpenSettingsWindow))
			);
		})
	);
	
	LevelEditorModule.GetMenuExtensibilityManager()->AddExtender(MenuExtender);
	
	// Add toolbar button
	ToolbarExtender = MakeShareable(new FExtender());
	ToolbarExtender->AddToolBarExtension("Settings", EExtensionHook::After, nullptr,
		FToolBarExtensionDelegate::CreateLambda([this](FToolBarBuilder& Builder)
		{
			Builder.AddToolBarButton(
				FUIAction(FExecuteAction::CreateRaw(this, &FTooltipTranslatorModule::OpenSettingsWindow)),
				NAME_None,
				LOCTEXT("TooltipTranslatorToolbar", "Translator"),
				LOCTEXT("TooltipTranslatorToolbarTooltip", "Open Tooltip Translator Settings"),
				FSlateIcon()
			);
		})
	);
	
	LevelEditorModule.GetToolBarExtensibilityManager()->AddExtender(ToolbarExtender);
}

void FTooltipTranslatorModule::UnregisterMenuExtensions()
{
	if (FModuleManager::Get().IsModuleLoaded("LevelEditor"))
	{
		FLevelEditorModule& LevelEditorModule = FModuleManager::GetModuleChecked<FLevelEditorModule>("LevelEditor");
		
		if (MenuExtender.IsValid())
		{
			LevelEditorModule.GetMenuExtensibilityManager()->RemoveExtender(MenuExtender);
		}
		
		if (ToolbarExtender.IsValid())
		{
			LevelEditorModule.GetToolBarExtensibilityManager()->RemoveExtender(ToolbarExtender);
		}
	}
}

void FTooltipTranslatorModule::OpenSettingsWindow()
{
	TSharedRef<SWindow> SettingsWindow = SNew(SWindow)
		.Title(LOCTEXT("TooltipTranslatorSettingsWindowTitle", "Tooltip Translator Settings"))
		.ClientSize(FVector2D(600, 500))
		.SupportsMaximize(false)
		.SupportsMinimize(false)
		[
			SNew(STooltipTranslatorSettingsWindow)
		];
	
	FSlateApplication::Get().AddWindow(SettingsWindow);
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FTooltipTranslatorModule, TooltipTranslator)
