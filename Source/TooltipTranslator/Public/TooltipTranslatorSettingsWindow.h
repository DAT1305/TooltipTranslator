// Copyright TooltipTranslator Team. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

class STooltipTranslatorSettingsWindow : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(STooltipTranslatorSettingsWindow) {}
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

private:
	TSharedRef<SWidget> BuildContent();
	
	FReply OnSaveClicked();
	FReply OnCloseClicked();
	
	void LoadSettings();
	
	TSharedPtr<class SEditableTextBox> APIKeyTextBox;
	TSharedPtr<class SEditableTextBox> TargetLangTextBox;
	TSharedPtr<class SEditableTextBox> SourceLangTextBox;
	TSharedPtr<class SCheckBox> EnableCheckBox;
	TSharedPtr<class SCheckBox> AutoTranslateCheckBox;
	
	float TranslationDelayValue;
	int32 MaxCacheSizeValue;
};
