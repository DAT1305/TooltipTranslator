// Copyright TooltipTranslator Team. All Rights Reserved.

#include "TooltipTranslatorSettingsWindow.h"
#include "TooltipTranslatorSettings.h"
#include "Styling/AppStyle.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Input/SEditableTextBox.h"
#include "Widgets/Input/SButton.h"
#include "Widgets/Input/SCheckBox.h"
#include "Widgets/Input/SSpinBox.h"
#include "Widgets/Layout/SBorder.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SGridPanel.h"
#include "Widgets/SBoxPanel.h"

void STooltipTranslatorSettingsWindow::Construct(const FArguments& InArgs)
{
	ChildSlot
	[
		BuildContent()
	];
	
	// Load settings after widgets are created
	LoadSettings();
}

TSharedRef<SWidget> STooltipTranslatorSettingsWindow::BuildContent()
{
	return SNew(SBorder)
		.BorderImage(FAppStyle::Get().GetBrush("ToolPanel.GroupBorder"))
		.Padding(20.0f)
		[
			SNew(SVerticalBox)
			
			// Title
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.0f, 0.0f, 0.0f, 20.0f)
			[
				SNew(STextBlock)
				.Text(NSLOCTEXT("TooltipTranslator", "SettingsTitle", "Tooltip Translator Settings"))
				.Font(FAppStyle::Get().GetFontStyle("BoldFont"))
				.Justification(ETextJustify::Center)
			]
			
			// Enable/Disable
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.0f, 5.0f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.VAlign(VAlign_Center)
				[
					SNew(STextBlock)
					.Text(NSLOCTEXT("TooltipTranslator", "EnableLabel", "Enable Plugin: "))
					.Font(FAppStyle::Get().GetFontStyle("NormalFont"))
				]
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.VAlign(VAlign_Center)
				[
					SAssignNew(EnableCheckBox, SCheckBox)
				]
			]
			
			// Auto/Manual Mode
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.0f, 10.0f)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.VAlign(VAlign_Center)
				[
					SNew(STextBlock)
					.Text(NSLOCTEXT("TooltipTranslator", "AutoTranslateLabel", "Auto Translate: "))
					.Font(FAppStyle::Get().GetFontStyle("NormalFont"))
				]
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.VAlign(VAlign_Center)
				[
					SAssignNew(AutoTranslateCheckBox, SCheckBox)
				]
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.Padding(10.0f, 0.0f, 0.0f, 0.0f)
				.VAlign(VAlign_Center)
				[
					SNew(STextBlock)
					.Text(NSLOCTEXT("TooltipTranslator", "AutoTranslateHint", "(Uncheck for Manual mode with Translate button)"))
					.Font(FAppStyle::Get().GetFontStyle("SmallFont"))
					.ColorAndOpacity(FSlateColor::UseSubduedForeground())
				]
			]
			
			// API Key
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.0f, 10.0f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					SNew(STextBlock)
					.Text(NSLOCTEXT("TooltipTranslator", "APIKeyLabel", "Google Translate API Key:"))
					.Font(FAppStyle::Get().GetFontStyle("NormalFont"))
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.0f, 5.0f)
				[
					SAssignNew(APIKeyTextBox, SEditableTextBox)
					.HintText(NSLOCTEXT("TooltipTranslator", "APIKeyHint", "Enter your Google Translate API Key here..."))
				]
			]
			
			// Target Language
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.0f, 10.0f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					SNew(STextBlock)
					.Text(NSLOCTEXT("TooltipTranslator", "TargetLangLabel", "Target Language (e.g., vi, en, ja):"))
					.Font(FAppStyle::Get().GetFontStyle("NormalFont"))
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.0f, 5.0f)
				[
					SAssignNew(TargetLangTextBox, SEditableTextBox)
					.HintText(NSLOCTEXT("TooltipTranslator", "TargetLangHint", "vi"))
				]
			]
			
			// Source Language
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.0f, 10.0f)
			[
				SNew(SVerticalBox)
				+ SVerticalBox::Slot()
				.AutoHeight()
				[
					SNew(STextBlock)
					.Text(NSLOCTEXT("TooltipTranslator", "SourceLangLabel", "Source Language (e.g., en):"))
					.Font(FAppStyle::Get().GetFontStyle("NormalFont"))
				]
				+ SVerticalBox::Slot()
				.AutoHeight()
				.Padding(0.0f, 5.0f)
				[
					SAssignNew(SourceLangTextBox, SEditableTextBox)
					.HintText(NSLOCTEXT("TooltipTranslator", "SourceLangHint", "en"))
				]
			]
			
			// Buttons
			+ SVerticalBox::Slot()
			.AutoHeight()
			.Padding(0.0f, 20.0f)
			.HAlign(HAlign_Center)
			[
				SNew(SHorizontalBox)
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.Padding(5.0f)
				[
					SNew(SButton)
					.Text(NSLOCTEXT("TooltipTranslator", "SaveButton", "Save Settings"))
					.OnClicked(this, &STooltipTranslatorSettingsWindow::OnSaveClicked)
					[
						SNew(STextBlock)
						.Text(NSLOCTEXT("TooltipTranslator", "SaveButtonText", "SAVE"))
						.Font(FAppStyle::Get().GetFontStyle("BoldFont"))
					]
				]
				+ SHorizontalBox::Slot()
				.AutoWidth()
				.Padding(5.0f)
				[
					SNew(SButton)
					.Text(NSLOCTEXT("TooltipTranslator", "CloseButton", "Close"))
					.OnClicked(this, &STooltipTranslatorSettingsWindow::OnCloseClicked)
				]
			]
		];
}

void STooltipTranslatorSettingsWindow::LoadSettings()
{
	const UTooltipTranslatorSettings* Settings = GetDefault<UTooltipTranslatorSettings>();
	if (Settings)
	{
		TranslationDelayValue = Settings->TranslationDelay;
		MaxCacheSizeValue = Settings->MaxCacheSize;
		
		// Load values into text boxes
		if (APIKeyTextBox.IsValid())
		{
			APIKeyTextBox->SetText(FText::FromString(Settings->GoogleTranslateAPIKey));
		}
		if (TargetLangTextBox.IsValid())
		{
			TargetLangTextBox->SetText(FText::FromString(Settings->TargetLanguageCode));
		}
		if (SourceLangTextBox.IsValid())
		{
			SourceLangTextBox->SetText(FText::FromString(Settings->SourceLanguageCode));
		}
		if (EnableCheckBox.IsValid())
		{
			EnableCheckBox->SetIsChecked(Settings->bEnabled ? ECheckBoxState::Checked : ECheckBoxState::Unchecked);
		}
		if (AutoTranslateCheckBox.IsValid())
		{
			AutoTranslateCheckBox->SetIsChecked(Settings->bAutoTranslate ? ECheckBoxState::Checked : ECheckBoxState::Unchecked);
		}
	}
}

FReply STooltipTranslatorSettingsWindow::OnSaveClicked()
{
	UTooltipTranslatorSettings* Settings = GetMutableDefault<UTooltipTranslatorSettings>();
	if (Settings)
	{
		Settings->bEnabled = EnableCheckBox.IsValid() ? EnableCheckBox->IsChecked() : true;
		Settings->bAutoTranslate = AutoTranslateCheckBox.IsValid() ? AutoTranslateCheckBox->IsChecked() : true;
		Settings->GoogleTranslateAPIKey = APIKeyTextBox.IsValid() ? APIKeyTextBox->GetText().ToString() : FString();
		Settings->TargetLanguageCode = TargetLangTextBox.IsValid() ? TargetLangTextBox->GetText().ToString() : TEXT("vi");
		Settings->SourceLanguageCode = SourceLangTextBox.IsValid() ? SourceLangTextBox->GetText().ToString() : TEXT("en");
		
		Settings->SaveConfig();
		
		UE_LOG(LogTemp, Log, TEXT("TooltipTranslator: Settings saved!"));
	}
	
	return FReply::Handled();
}

FReply STooltipTranslatorSettingsWindow::OnCloseClicked()
{
	TSharedPtr<SWindow> ParentWindow = FSlateApplication::Get().FindWidgetWindow(AsShared());
	if (ParentWindow.IsValid())
	{
		ParentWindow->RequestDestroyWindow();
	}
	return FReply::Handled();
}
