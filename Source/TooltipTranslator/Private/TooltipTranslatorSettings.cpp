// Copyright TooltipTranslator Team. All Rights Reserved.

#include "TooltipTranslatorSettings.h"

#define LOCTEXT_NAMESPACE "TooltipTranslatorSettings"

UTooltipTranslatorSettings::UTooltipTranslatorSettings()
	: bEnabled(true)
	, bAutoTranslate(true)
	, TranslationHotkey(TEXT("Ctrl+T"))
	, GoogleTranslateAPIKey(TEXT(""))
	, TargetLanguageCode(TEXT("vi"))
	, SourceLanguageCode(TEXT("en"))
	, MaxCacheSize(1000)
	, TranslationDelay(0.3f)
	, WindowOffset(FVector2D(10.0f, 10.0f))
{
}

FText UTooltipTranslatorSettings::GetSectionText() const
{
	return LOCTEXT("TooltipTranslatorSection", "Tooltip Translator");
}

const UTooltipTranslatorSettings* UTooltipTranslatorSettings::Get()
{
	return GetDefault<UTooltipTranslatorSettings>();
}

bool UTooltipTranslatorSettings::IsConfigured() const
{
	return !GoogleTranslateAPIKey.IsEmpty() && !TargetLanguageCode.IsEmpty();
}

#undef LOCTEXT_NAMESPACE
