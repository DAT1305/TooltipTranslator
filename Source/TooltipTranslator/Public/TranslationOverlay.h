// Copyright TooltipTranslator Team. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Widgets/SCompoundWidget.h"

/**
 * Overlay widget that displays translated tooltip content
 */
class STranslationOverlay : public SCompoundWidget
{
public:
	SLATE_BEGIN_ARGS(STranslationOverlay)
		: _OriginalText()
		, _TranslatedText()
		, _HotkeyHint()
		, _bShowTranslateButton(false)
		, _OnClose()
		, _OnTranslateClicked()
	{}
		SLATE_ATTRIBUTE(FString, OriginalText)
		SLATE_ATTRIBUTE(FString, TranslatedText)
		SLATE_ATTRIBUTE(FString, HotkeyHint)
		SLATE_ATTRIBUTE(bool, bShowTranslateButton)
		SLATE_EVENT(FSimpleDelegate, OnClose)
		SLATE_EVENT(FSimpleDelegate, OnTranslateClicked)
	SLATE_END_ARGS()

	void Construct(const FArguments& InArgs);

	/** Update the displayed text */
	void SetText(const FString& OriginalText, const FString& TranslatedText);
	
	/** Set hotkey hint */
	void SetHotkeyHint(const FString& Hint);
	
	/** Show translate button */
	void ShowTranslateButton(bool bShow);

	/** Get the desired size of this widget */
	FVector2D GetDesiredSize() const;

private:
	/** Build the UI */
	TSharedRef<SWidget> BuildContent();

	/** Close button clicked */
	FReply OnCloseClicked();
	
	/** Translate button clicked */
	FReply OnTranslateButtonClicked();
	
	/** Get translate button visibility */
	EVisibility GetTranslateButtonVisibility() const;
	
	/** Get translated section visibility */
	EVisibility GetTranslatedSectionVisibility() const;
	
	/** Get hotkey hint visibility */
	EVisibility GetHotkeyHintVisibility() const;

private:
	/** Original tooltip text */
	TAttribute<FString> OriginalText;

	/** Translated text */
	TAttribute<FString> TranslatedText;
	
	/** Hotkey hint text */
	TAttribute<FString> HotkeyHint;
	
	/** Show translate button */
	TAttribute<bool> bShowTranslateButton;

	/** Close callback */
	FSimpleDelegate OnClose;
	
	/** Translate callback */
	FSimpleDelegate OnTranslateClicked;

	/** Text block for original */
	TSharedPtr<STextBlock> OriginalTextBlock;

	/** Text block for translation */
	TSharedPtr<STextBlock> TranslatedTextBlock;
	
	/** Text block for hotkey hint */
	TSharedPtr<STextBlock> HotkeyHintTextBlock;
	
	/** Container for translated section */
	TSharedPtr<SVerticalBox> TranslatedSection;
	
	/** Translate button */
	TSharedPtr<SButton> TranslateButton;
};
