// Copyright TooltipTranslator Team. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "TooltipTranslatorSettings.generated.h"

UCLASS(config = EditorPerProjectUserSettings, meta = (DisplayName = "Tooltip Translator"))
class TOOLTIPTRANSLATOR_API UTooltipTranslatorSettings : public UDeveloperSettings
{
	GENERATED_BODY()

public:
	UTooltipTranslatorSettings();

	/** Enable/disable the tooltip translator */
	UPROPERTY(Config, EditAnywhere, Category = "General", meta = (ConfigRestartRequired = false))
	bool bEnabled;

	UPROPERTY(Config, EditAnywhere, Category = "General", meta = (ConfigRestartRequired = false))
	bool bAutoTranslate;
	
	UPROPERTY(Config, EditAnywhere, Category = "General", meta = (ConfigRestartRequired = false))
	FString TranslationHotkey;

	UPROPERTY(Config, EditAnywhere, Category = "Translation", meta = (ConfigRestartRequired = false))
	FString GoogleTranslateAPIKey;

	/** Target language code (e.g., 'vi' for Vietnamese, 'es' for Spanish) */
	UPROPERTY(Config, EditAnywhere, Category = "Translation", meta = (ConfigRestartRequired = false))
	FString TargetLanguageCode;

	/** Source language code (default: 'en' for English) */
	UPROPERTY(Config, EditAnywhere, Category = "Translation", meta = (ConfigRestartRequired = false))
	FString SourceLanguageCode;

	/** Maximum cache size (number of translations to keep in memory) */
	UPROPERTY(Config, EditAnywhere, Category = "Performance", meta = (ConfigRestartRequired = false, ClampMin = 10, ClampMax = 10000))
	int32 MaxCacheSize;

	UPROPERTY(Config, EditAnywhere, Category = "UI", meta = (ConfigRestartRequired = false, ClampMin = 0.0f, ClampMax = 2.0f))
	float TranslationDelay;


	UPROPERTY(Config, EditAnywhere, Category = "UI", meta = (ConfigRestartRequired = false))
	FVector2D WindowOffset;

	//~ Begin UDeveloperSettings Interface
	virtual FName GetCategoryName() const override { return FName("Plugins"); }
	virtual FText GetSectionText() const override;
	//~ End UDeveloperSettings Interface

	static const UTooltipTranslatorSettings* Get();

	bool IsConfigured() const;
};
