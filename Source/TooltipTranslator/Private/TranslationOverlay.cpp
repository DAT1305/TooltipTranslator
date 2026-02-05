// Copyright TooltipTranslator Team. All Rights Reserved.

#include "TranslationOverlay.h"
#include "Styling/AppStyle.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SSeparator.h"

void STranslationOverlay::Construct(const FArguments& InArgs)
{
	OriginalText = InArgs._OriginalText;
	TranslatedText = InArgs._TranslatedText;
	HotkeyHint = InArgs._HotkeyHint;
	bShowTranslateButton = InArgs._bShowTranslateButton;
	OnClose = InArgs._OnClose;
	OnTranslateClicked = InArgs._OnTranslateClicked;

	ChildSlot
	[
		BuildContent()
	];
}

TSharedRef<SWidget> STranslationOverlay::BuildContent()
{
	return SNew(SBorder)
		.BorderImage(FAppStyle::Get().GetBrush("ToolPanel.GroupBorder"))
		.BorderBackgroundColor(FLinearColor(0.1f, 0.1f, 0.1f, 0.95f))
		.Padding(8.0f)
		[
			SNew(SBox)
			.MaxDesiredWidth(500.0f)
			.MaxDesiredHeight(400.0f)
			[
				SNew(SScrollBox)
				+ SScrollBox::Slot()
				[
					SNew(SVerticalBox)

					// Header with title and close button
					+ SVerticalBox::Slot()
					.AutoHeight()
					[
						SNew(SHorizontalBox)
						+ SHorizontalBox::Slot()
						.FillWidth(1.0f)
						.VAlign(VAlign_Center)
						[
							SNew(STextBlock)
							.Text(NSLOCTEXT("TooltipTranslator", "TranslationTitle", "Translation"))
							.Font(FAppStyle::Get().GetFontStyle("BoldFont"))
						]
						+ SHorizontalBox::Slot()
						.AutoWidth()
						.VAlign(VAlign_Center)
						[
							SNew(SButton)
							.ButtonStyle(FAppStyle::Get(), "NoBorder")
							.ContentPadding(4.0f)
							.OnClicked(this, &STranslationOverlay::OnCloseClicked)
							[
								SNew(SImage)
								.Image(FAppStyle::Get().GetBrush("Icons.X"))
								.ColorAndOpacity(FSlateColor::UseForeground())
							]
						]
					]

					// Separator
					+ SVerticalBox::Slot()
					.AutoHeight()
					.Padding(0.0f, 4.0f)
					[
						SNew(SSeparator)
					]

					// Original text section
					+ SVerticalBox::Slot()
					.AutoHeight()
					.Padding(0.0f, 4.0f)
					[
						SNew(SVerticalBox)
						+ SVerticalBox::Slot()
						.AutoHeight()
						[
							SNew(STextBlock)
							.Text(NSLOCTEXT("TooltipTranslator", "OriginalLabel", "Original:"))
							.Font(FAppStyle::Get().GetFontStyle("NormalFont"))
							.ColorAndOpacity(FSlateColor(FLinearColor::Gray))
						]
						+ SVerticalBox::Slot()
						.AutoHeight()
						.Padding(0.0f, 2.0f)
						[
							SAssignNew(OriginalTextBlock, STextBlock)
							.Text(FText::FromString(OriginalText.Get()))
							.Font(FAppStyle::Get().GetFontStyle("NormalFont"))
							.AutoWrapText(true)
							.WrapTextAt(450.0f)
							.ColorAndOpacity(FSlateColor(FLinearColor::White))
						]
					]
					
					// Hotkey hint (for manual mode)
					+ SVerticalBox::Slot()
					.AutoHeight()
					.Padding(0.0f, 8.0f)
					.HAlign(HAlign_Center)
					[
						SAssignNew(HotkeyHintTextBlock, STextBlock)
						.Text(FText::FromString(HotkeyHint.Get()))
						.Font(FAppStyle::Get().GetFontStyle("SmallFont"))
						.ColorAndOpacity(FLinearColor(0.7f, 0.7f, 0.7f))
						.Visibility(this, &STranslationOverlay::GetHotkeyHintVisibility)
					]
					
					// Translate button (for manual mode)
					+ SVerticalBox::Slot()
					.AutoHeight()
					.Padding(0.0f, 8.0f)
					.HAlign(HAlign_Center)
					[
						SAssignNew(TranslateButton, SButton)
						.Visibility(this, &STranslationOverlay::GetTranslateButtonVisibility)
						.OnClicked(this, &STranslationOverlay::OnTranslateButtonClicked)
						[
							SNew(STextBlock)
							.Text(NSLOCTEXT("TooltipTranslator", "TranslateButton", "Translate"))
							.Font(FAppStyle::Get().GetFontStyle("BoldFont"))
						]
					]

					// Translated text section
					+ SVerticalBox::Slot()
					.AutoHeight()
					.Padding(0.0f, 8.0f, 0.0f, 4.0f)
					[
						SAssignNew(TranslatedSection, SVerticalBox)
						.Visibility(this, &STranslationOverlay::GetTranslatedSectionVisibility)
						
						+ SVerticalBox::Slot()
						.AutoHeight()
						[
							SNew(STextBlock)
							.Text(NSLOCTEXT("TooltipTranslator", "TranslatedLabel", "Translated:"))
							.Font(FAppStyle::Get().GetFontStyle("NormalFont"))
							.ColorAndOpacity(FSlateColor(FLinearColor::Gray))
						]
						+ SVerticalBox::Slot()
						.AutoHeight()
						.Padding(0.0f, 2.0f)
						[
							SAssignNew(TranslatedTextBlock, STextBlock)
							.Text(FText::FromString(TranslatedText.Get()))
							.Font(FAppStyle::Get().GetFontStyle("NormalFont"))
							.AutoWrapText(true)
							.WrapTextAt(450.0f)
							.ColorAndOpacity(FLinearColor(0.3f, 0.8f, 1.0f))
						]
					]
				]
			]
		];
}

void STranslationOverlay::SetText(const FString& InOriginalText, const FString& InTranslatedText)
{
	OriginalText = InOriginalText;
	TranslatedText = InTranslatedText;

	if (OriginalTextBlock.IsValid())
	{
		OriginalTextBlock->SetText(FText::FromString(InOriginalText));
	}

	if (TranslatedTextBlock.IsValid())
	{
		TranslatedTextBlock->SetText(FText::FromString(InTranslatedText));
	}
}

void STranslationOverlay::SetHotkeyHint(const FString& Hint)
{
	HotkeyHint = Hint;
	
	if (HotkeyHintTextBlock.IsValid())
	{
		HotkeyHintTextBlock->SetText(FText::FromString(Hint));
	}
}

void STranslationOverlay::ShowTranslateButton(bool bShow)
{
	bShowTranslateButton = bShow;
}

FVector2D STranslationOverlay::GetDesiredSize() const
{
	// Return a reasonable default size
	return FVector2D(350.0f, 150.0f);
}

FReply STranslationOverlay::OnCloseClicked()
{
	OnClose.ExecuteIfBound();
	return FReply::Handled();
}

FReply STranslationOverlay::OnTranslateButtonClicked()
{
	OnTranslateClicked.ExecuteIfBound();
	return FReply::Handled();
}

EVisibility STranslationOverlay::GetTranslateButtonVisibility() const
{
	return bShowTranslateButton.Get() ? EVisibility::Visible : EVisibility::Collapsed;
}

EVisibility STranslationOverlay::GetTranslatedSectionVisibility() const
{
	return !TranslatedText.Get().IsEmpty() ? EVisibility::Visible : EVisibility::Collapsed;
}

EVisibility STranslationOverlay::GetHotkeyHintVisibility() const
{
	return !HotkeyHint.Get().IsEmpty() && TranslatedText.Get().IsEmpty() ? EVisibility::Visible : EVisibility::Collapsed;
}
