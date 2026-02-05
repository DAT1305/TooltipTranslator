#include "TooltipDetector.h"
#include "TranslationService.h"
#include "TranslationOverlay.h"
#include "TooltipTranslatorSettings.h"

#include "Framework/Application/SlateApplication.h"
#include "Framework/Application/MenuStack.h"
#include "Widgets/SToolTip.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/SWindow.h"
#include "Widgets/Layout/SBox.h"
#include "GenericPlatform/GenericApplication.h"

bool FTooltipTranslatorInputProcessor::HandleKeyDownEvent(FSlateApplication& SlateApp, const FKeyEvent& InKeyEvent)
{
	const UTooltipTranslatorSettings* Settings = UTooltipTranslatorSettings::Get();
	if (!Settings || !Settings->bEnabled || Settings->bAutoTranslate)
	{
		return false;
	}

	// Parse hotkey from settings (default: Ctrl+T)
	FString Hotkey = Settings->TranslationHotkey;
	bool bCtrlRequired = Hotkey.Contains(TEXT("Ctrl"));
	bool bShiftRequired = Hotkey.Contains(TEXT("Shift"));
	bool bAltRequired = Hotkey.Contains(TEXT("Alt"));
	
	// Extract key (last character after +)
	FString KeyStr = Hotkey;
	int32 LastPlusIndex;
	if (Hotkey.FindLastChar('+', LastPlusIndex))
	{
		KeyStr = Hotkey.RightChop(LastPlusIndex + 1);
	}
	KeyStr = KeyStr.TrimStartAndEnd();

	// Check modifiers
	bool bCtrlDown = InKeyEvent.IsControlDown();
	bool bShiftDown = InKeyEvent.IsShiftDown();
	bool bAltDown = InKeyEvent.IsAltDown();

	if (bCtrlRequired != bCtrlDown || bShiftRequired != bShiftDown || bAltRequired != bAltDown)
	{
		return false;
	}

	// Check key
	FString PressedKey = InKeyEvent.GetKey().ToString();
	if (PressedKey.Equals(KeyStr, ESearchCase::IgnoreCase))
	{
		if (Detector)
		{
			Detector->TriggerManualTranslation();
		}
		return true;
	}

	return false;
}

FTooltipDetector::FTooltipDetector()
	: TranslationTimer(0.0f)
	, bPendingTranslation(false)
	, bTranslationInjected(false)
	, bLastCtrlAltState(false)
{
	TranslationService = MakeShared<FTranslationService>();
}

FTooltipDetector::~FTooltipDetector()
{
	Stop();
}

void FTooltipDetector::Start()
{
	// Register input processor for hotkey
	if (!InputProcessor.IsValid())
	{
		InputProcessor = MakeShared<FTooltipTranslatorInputProcessor>(this);
		FSlateApplication::Get().RegisterInputPreProcessor(InputProcessor);
	}
}

void FTooltipDetector::Stop()
{
	HideTranslation();
	
	// Unregister input processor - check if Slate is still valid
	if (FSlateApplication::IsInitialized() && InputProcessor.IsValid())
	{
		FSlateApplication::Get().UnregisterInputPreProcessor(InputProcessor);
		InputProcessor.Reset();
	}
	
	if (TranslationService.IsValid())
	{
		TranslationService.Reset();
	}
}

void FTooltipDetector::Tick(float DeltaTime)
{
	const UTooltipTranslatorSettings* Settings = UTooltipTranslatorSettings::Get();
	if (!Settings || !Settings->bEnabled)
	{
		HideTranslation();
		return;
	}

	// Check for tooltip
	CheckForTooltip();

	// Handle pending translation delay (only in auto mode)
	if (bPendingTranslation && Settings->bAutoTranslate)
	{
		TranslationTimer += DeltaTime;
		if (TranslationTimer >= Settings->TranslationDelay)
		{
			bPendingTranslation = false;
			TranslationTimer = 0.0f;

			// Request translation
			RequestTranslation(PendingText);
		}
	}
}

TStatId FTooltipDetector::GetStatId() const
{
	RETURN_QUICK_DECLARE_CYCLE_STAT(FTooltipDetector, STATGROUP_Tickables);
}

void FTooltipDetector::TriggerManualTranslation()
{
	// Trigger translation for current tooltip
	if (!LastTooltipText.IsEmpty())
	{
		RequestTranslation(LastTooltipText);
	}
}

void FTooltipDetector::CheckForTooltip()
{
	// Find tooltip window
	TSharedPtr<SWindow> TooltipWindow = FindTooltipWindow();
	
	if (!TooltipWindow.IsValid())
	{
		// No active tooltip window - hide immediately
		LastTooltipText.Empty();
		LastTranslatedTooltipText.Empty();
		bTranslationInjected = false;
		bLastCtrlAltState = false;
		HideTranslation();
		return;
	}

	// Check current Ctrl+Alt state for extended tooltip detection
	bool bCurrentCtrlAltState = FSlateApplication::Get().GetModifierKeys().IsControlDown() && 
	                            FSlateApplication::Get().GetModifierKeys().IsAltDown();

	// Extract text from tooltip window
	FString TooltipText = ExtractTextFromWindow(TooltipWindow);
	
	if (TooltipText.IsEmpty())
	{
		return;
	}
	
	// Normalize text (trim and remove extra whitespace)
	TooltipText = TooltipText.TrimStartAndEnd();
	TooltipText = TooltipText.Replace(TEXT("\r\n"), TEXT("\n"));
	TooltipText = TooltipText.Replace(TEXT("\r"), TEXT("\n"));
	
	// Remove duplicate newlines
	while (TooltipText.Contains(TEXT("\n\n\n")))
	{
		TooltipText = TooltipText.Replace(TEXT("\n\n\n"), TEXT("\n\n"));
	}

	// Detect if Ctrl+Alt state changed (for extended tooltip)
	bool bCtrlAltStateChanged = (bCurrentCtrlAltState != bLastCtrlAltState);
	bLastCtrlAltState = bCurrentCtrlAltState;

	// Check if this is a new tooltip OR if the content changed (extended tooltip case)
	// Also re-translate if Ctrl+Alt state changed and there's new content
	bool bTextChanged = (TooltipText != LastTooltipText && !TooltipText.IsEmpty());
	bool bNeedReTranslate = bCtrlAltStateChanged && (TooltipText != LastTranslatedTooltipText);
	
	if (bTextChanged || bNeedReTranslate)
	{
		// Check if it's significantly different (not just whitespace changes)
		FString NormalizedLast = LastTooltipText.Replace(TEXT(" "), TEXT("")).Replace(TEXT("\n"), TEXT(""));
		FString NormalizedNew = TooltipText.Replace(TEXT(" "), TEXT("")).Replace(TEXT("\n"), TEXT(""));
		
		if (NormalizedLast != NormalizedNew || bNeedReTranslate)
		{
			LastTooltipText = TooltipText;
			CurrentTooltipWindow = TooltipWindow;
			bTranslationInjected = false;
			// Don't clear InjectedTooltipWindows - we're using separate overlay now

			// Cache mouse position and tooltip info for overlay positioning
			CachedMousePosition = GetMouseScreenPosition();
			CachedTooltipPosition = TooltipWindow->GetPositionInScreen();
			CachedTooltipSize = TooltipWindow->GetSizeInScreen();

			const UTooltipTranslatorSettings* Settings = UTooltipTranslatorSettings::Get();
			
			if (Settings && Settings->bAutoTranslate)
			{
				// Auto mode: Start translation delay (or translate immediately if Ctrl+Alt changed)
				PendingText = TooltipText;
				bPendingTranslation = true;
				// If Ctrl+Alt state just changed, translate immediately (set timer to delay so it triggers now)
				// Otherwise start from 0 for normal tooltip delay
				if (bNeedReTranslate)
				{
					// Translate immediately - call directly
					bPendingTranslation = false;
					RequestTranslation(TooltipText);
				}
				else
				{
					TranslationTimer = 0.0f;
				}
			}
			else
			{
				// Manual mode: 
				// If Ctrl+Alt changed and we already showed a translation, re-translate automatically
				// This allows the user to see extended tooltip translation without pressing hotkey again
				if (bNeedReTranslate && bTranslationInjected)
				{
					// Re-translate extended content automatically
					RequestTranslation(TooltipText);
				}
				else
				{
					// First time - wait for hotkey
					ShowTooltipInfo(TooltipText);
				}
			}
		}
	}
	
	// Update overlay position if tooltip window moved
	if (OverlayWindow.IsValid() && TooltipWindow.IsValid())
	{
		FVector2D CurrentTooltipPos = TooltipWindow->GetPositionInScreen();
		FVector2D CurrentTooltipSize = TooltipWindow->GetSizeInScreen();
		
		if (CurrentTooltipPos != CachedTooltipPosition || CurrentTooltipSize != CachedTooltipSize)
		{
			CachedTooltipPosition = CurrentTooltipPos;
			CachedTooltipSize = CurrentTooltipSize;
			UpdateOverlayPosition();
		}
	}
}

TSharedPtr<SWindow> FTooltipDetector::FindTooltipWindow()
{
	// Get all windows from Slate application
	const TArray<TSharedRef<SWindow>>& Windows = FSlateApplication::Get().GetInteractiveTopLevelWindows();
	
	for (const TSharedRef<SWindow>& Window : Windows)
	{
		// Skip our own overlay window
		if (OverlayWindow.IsValid() && Window == OverlayWindow.ToSharedRef())
		{
			continue;
		}
		
		// Check if this is a tooltip-like window (small, transient popup)
		// Note: We check for tool tip windows by their characteristics
		if (Window->IsVisible() && !Window->IsRegularWindow() && !Window->IsModalWindow())
		{
			// Check window size - tooltips are typically small
			FVector2D Size = Window->GetSizeInScreen();
			if (Size.X > 50.0f && Size.X < 800.0f && Size.Y > 20.0f && Size.Y < 400.0f)
			{
				// This could be a tooltip window
				return Window;
			}
		}
	}
	
	return nullptr;
}

FString FTooltipDetector::ExtractTextFromWindow(TSharedPtr<SWindow> Window)
{
	if (!Window.IsValid())
	{
		return FString();
	}

	// Get the content widget
	TSharedPtr<SWidget> Content = Window->GetContent();
	if (!Content.IsValid())
	{
		return FString();
	}

	return ExtractTextFromWidget(Content);
}

FString FTooltipDetector::ExtractTextFromWidget(TSharedPtr<SWidget> Widget)
{
	if (!Widget.IsValid())
	{
		return FString();
	}

	FString Result;

	// Try accessible text first
	FString AccessibleText = Widget->GetAccessibleText().ToString();
	if (!AccessibleText.IsEmpty())
	{
		Result += AccessibleText;
	}

	// Try accessible summary
	FString AccessibleSummary = Widget->GetAccessibleSummary().ToString();
	if (!AccessibleSummary.IsEmpty() && AccessibleSummary != AccessibleText)
	{
		if (!Result.IsEmpty())
		{
			Result += TEXT("\n");
		}
		Result += AccessibleSummary;
	}

	// Check if this is a text block widget
	FString WidgetType = Widget->GetTypeAsString();
	if (WidgetType.Contains(TEXT("STextBlock")))
	{
		// Try to cast to STextBlock
		TSharedPtr<STextBlock> TextBlock = StaticCastSharedPtr<STextBlock>(Widget);
		if (TextBlock.IsValid())
		{
			FString TextContent = TextBlock->GetText().ToString();
			if (!TextContent.IsEmpty() && !Result.Contains(TextContent))
			{
				if (!Result.IsEmpty())
				{
					Result += TEXT("\n");
				}
				Result += TextContent;
			}
		}
	}

	// Try to get children and extract text from them
	FChildren* Children = Widget->GetChildren();
	if (Children)
	{
		for (int32 i = 0; i < Children->Num(); ++i)
		{
			TSharedRef<SWidget> Child = Children->GetChildAt(i);
			FString ChildText = ExtractTextFromWidget(Child);
			if (!ChildText.IsEmpty() && !Result.Contains(ChildText))
			{
				if (!Result.IsEmpty())
				{
					Result += TEXT("\n");
				}
				Result += ChildText;
			}
		}
	}

	return Result.TrimStartAndEnd();
}

void FTooltipDetector::InjectTranslationIntoTooltip(TSharedPtr<SWindow> TooltipWindow, const FString& TranslatedText)
{
	if (!TooltipWindow.IsValid())
	{
		return;
	}
	
	// Check if we already injected into this specific window
	if (InjectedTooltipWindows.Contains(TooltipWindow.Get()))
	{
		return;
	}

	// Get the content widget
	TSharedPtr<SWidget> Content = TooltipWindow->GetContent();
	if (!Content.IsValid())
	{
		return;
	}

	// Check if already injected by looking for our marker
	FString ContentType = Content->GetTypeAsString();
	if (ContentType.Contains(TEXT("SVerticalBox")))
	{
		TSharedPtr<SVerticalBox> VBox = StaticCastSharedPtr<SVerticalBox>(Content);
		if (VBox.IsValid())
		{
			FChildren* Children = VBox->GetChildren();
			// If VBox has more than 1 child, we likely already injected
			if (Children && Children->Num() > 1)
			{
				InjectedTooltipWindows.Add(TooltipWindow.Get());
				return;
			}
		}
	}

	// Create new content with translation (don't modify existing VBox)
	TSharedRef<SVerticalBox> NewContent = SNew(SVerticalBox)
		// Original tooltip content
		+ SVerticalBox::Slot()
		.AutoHeight()
		[
			Content.ToSharedRef()
		]
		// Separator
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(0.0f, 2.0f)
		[
			SNew(SBorder)
			.BorderImage(FAppStyle::Get().GetBrush("WhiteBrush"))
			.BorderBackgroundColor(FLinearColor(0.3f, 0.6f, 0.9f, 0.5f))
			.Padding(FMargin(0.0f, 1.0f))
		]
		// Translation
		+ SVerticalBox::Slot()
		.AutoHeight()
		.Padding(4.0f)
		[
			SNew(STextBlock)
			.Text(FText::FromString(TranslatedText))
			.Font(FAppStyle::Get().GetFontStyle("NormalFont"))
			.AutoWrapText(true)
			.ColorAndOpacity(FLinearColor(0.4f, 0.9f, 1.0f))
		];
	
	// Replace window content
	TooltipWindow->SetContent(NewContent);
	
	// Mark this window as injected
	InjectedTooltipWindows.Add(TooltipWindow.Get());
}

void FTooltipDetector::ShowTranslationBelowTooltip(const FString& TranslatedText, FVector2D TooltipPos, FVector2D TooltipSize)
{
	// Position translation window right below the tooltip
	FVector2D WindowPos = FVector2D(TooltipPos.X, TooltipPos.Y + TooltipSize.Y + 2.0f);
	
	// Use tooltip width as reference, but cap at reasonable max
	float MaxWidth = FMath::Max(TooltipSize.X, 300.0f);
	MaxWidth = FMath::Min(MaxWidth, 500.0f);
	FVector2D WindowSize(MaxWidth, 100.0f);

	// Ensure window stays on screen
	FDisplayMetrics DisplayMetrics;
	FSlateApplication::Get().GetDisplayMetrics(DisplayMetrics);
	FVector2D ScreenSize(DisplayMetrics.PrimaryDisplayWorkAreaRect.Right - DisplayMetrics.PrimaryDisplayWorkAreaRect.Left,
	                     DisplayMetrics.PrimaryDisplayWorkAreaRect.Bottom - DisplayMetrics.PrimaryDisplayWorkAreaRect.Top);
	
	if (WindowPos.Y + WindowSize.Y > ScreenSize.Y)
	{
		// Place above tooltip instead
		WindowPos.Y = TooltipPos.Y - WindowSize.Y - 2.0f;
	}
	
	WindowPos.X = FMath::Max(0.0f, WindowPos.X);
	WindowPos.Y = FMath::Max(0.0f, WindowPos.Y);
	
	// Ensure window doesn't go off screen to the right
	if (WindowPos.X + MaxWidth > ScreenSize.X)
	{
		WindowPos.X = ScreenSize.X - MaxWidth - 10.0f;
	}

	// Create overlay window
	if (!OverlayWindow.IsValid())
	{
		OverlayWindow = SNew(SWindow)
			.Title(FText::GetEmpty())
			.ClientSize(WindowSize)
			.ScreenPosition(WindowPos)
			.AutoCenter(EAutoCenter::None)
			.SizingRule(ESizingRule::Autosized)
			.IsPopupWindow(true)
			.SupportsMinimize(false)
			.SupportsMaximize(false)
			.bDragAnywhere(false)
			.ActivationPolicy(EWindowActivationPolicy::Never)
			.HasCloseButton(false)
			.FocusWhenFirstShown(false)
			.IsTopmostWindow(true)
			[
				SNew(SBox)
				.MaxDesiredWidth(MaxWidth)
				[
					SNew(SBorder)
					.BorderImage(FAppStyle::Get().GetBrush("ToolPanel.GroupBorder"))
					.BorderBackgroundColor(FLinearColor(0.1f, 0.3f, 0.5f, 0.95f))
					.Padding(8.0f)
					[
						SNew(STextBlock)
						.Text(FText::FromString(TranslatedText))
						.Font(FAppStyle::Get().GetFontStyle("NormalFont"))
						.AutoWrapText(true)
						.WrapTextAt(MaxWidth - 20.0f)
						.ColorAndOpacity(FLinearColor(0.9f, 0.95f, 1.0f))
					]
				]
			];

		FSlateApplication::Get().AddWindow(OverlayWindow.ToSharedRef(), true);
	}
	else
	{
		OverlayWindow->SetContent(
			SNew(SBox)
			.MaxDesiredWidth(MaxWidth)
			[
				SNew(SBorder)
				.BorderImage(FAppStyle::Get().GetBrush("ToolPanel.GroupBorder"))
				.BorderBackgroundColor(FLinearColor(0.1f, 0.3f, 0.5f, 0.95f))
				.Padding(8.0f)
				[
					SNew(STextBlock)
					.Text(FText::FromString(TranslatedText))
					.Font(FAppStyle::Get().GetFontStyle("NormalFont"))
					.AutoWrapText(true)
					.WrapTextAt(MaxWidth - 20.0f)
					.ColorAndOpacity(FLinearColor(0.9f, 0.95f, 1.0f))
				]
			]
		);
		
		OverlayWindow->MoveWindowTo(WindowPos);
		OverlayWindow->ShowWindow();
	}
}

void FTooltipDetector::OnTranslationComplete(const FString& OriginalText, const FString& TranslatedText)
{
	// Only show if this is still the current tooltip and not already showing this translation
	if (OriginalText == LastTooltipText)
	{
		// Track what we've translated to avoid duplicate translations
		LastTranslatedTooltipText = OriginalText;
		LastTranslationResult = TranslatedText;
		
		// Use separate overlay window below tooltip (not inject into tooltip)
		TSharedPtr<SWindow> TooltipWindow = CurrentTooltipWindow.Pin();
		if (TooltipWindow.IsValid())
		{
			ShowTranslationBelowTooltip(TranslatedText, 
				TooltipWindow->GetPositionInScreen(), 
				TooltipWindow->GetSizeInScreen());
			bTranslationInjected = true;
		}
	}
}

void FTooltipDetector::RequestTranslation(const FString& Text)
{
	if (TranslationService.IsValid() && !Text.IsEmpty())
	{
		TranslationService->Translate(
			Text,
			FOnTranslationComplete::CreateRaw(this, &FTooltipDetector::OnTranslationComplete),
			FOnTranslationFailed::CreateLambda([this](const FString& FailedText, const FString& Error)
			{
				UE_LOG(LogTemp, Warning, TEXT("TooltipTranslator: Translation failed - %s"), *Error);
			})
		);
	}
}

void FTooltipDetector::ShowTooltipInfo(const FString& TooltipText)
{
	// In manual mode, don't show overlay window
	// Just wait for hotkey press
	// The tooltip info will be injected into the original tooltip after translation
}

void FTooltipDetector::ShowTranslation(const FString& OriginalText, const FString& TranslatedText)
{
	const UTooltipTranslatorSettings* Settings = UTooltipTranslatorSettings::Get();
	if (!Settings)
	{
		return;
	}

	// Get current mouse position
	FVector2D MousePos = GetMouseScreenPosition();
	FVector2D WindowPos = MousePos + Settings->WindowOffset;

	// Ensure window stays on screen (using primary monitor work area)
	FVector2D WindowSize(400.0f, 200.0f);
	FDisplayMetrics DisplayMetrics;
	FSlateApplication::Get().GetDisplayMetrics(DisplayMetrics);
	FVector2D ScreenSize(DisplayMetrics.PrimaryDisplayWorkAreaRect.Right - DisplayMetrics.PrimaryDisplayWorkAreaRect.Left,
	                     DisplayMetrics.PrimaryDisplayWorkAreaRect.Bottom - DisplayMetrics.PrimaryDisplayWorkAreaRect.Top);
	
	if (WindowPos.X + WindowSize.X > ScreenSize.X)
	{
		WindowPos.X = ScreenSize.X - WindowSize.X - 10.0f;
	}
	if (WindowPos.Y + WindowSize.Y > ScreenSize.Y)
	{
		WindowPos.Y = ScreenSize.Y - WindowSize.Y - 10.0f;
	}
	
	// Clamp to screen bounds
	WindowPos.X = FMath::Max(0.0f, WindowPos.X);
	WindowPos.Y = FMath::Max(0.0f, WindowPos.Y);

	// Create or update overlay window
	if (!OverlayWindow.IsValid())
	{
		OverlayWindow = SNew(SWindow)
			.Title(NSLOCTEXT("TooltipTranslator", "TranslationWindowTitle", "Translation"))
			.ClientSize(WindowSize)
			.ScreenPosition(WindowPos)
			.AutoCenter(EAutoCenter::None)
			.SizingRule(ESizingRule::Autosized)
			.IsPopupWindow(true)
			.SupportsMinimize(false)
			.SupportsMaximize(false)
			.bDragAnywhere(false)
			.ActivationPolicy(EWindowActivationPolicy::Never)
			.HasCloseButton(false)
			.FocusWhenFirstShown(false)
			.IsTopmostWindow(true)
			[
				SAssignNew(OverlayWidget, STranslationOverlay)
				.OriginalText(OriginalText)
				.TranslatedText(TranslatedText)
				.bShowTranslateButton(false)
				.OnClose(FSimpleDelegate::CreateRaw(this, &FTooltipDetector::HideTranslation))
			];

		FSlateApplication::Get().AddWindow(OverlayWindow.ToSharedRef(), true);
		OverlayWindow->BringToFront();
	}
	else
	{
		// Update existing window
		if (OverlayWidget.IsValid())
		{
			OverlayWidget->SetText(OriginalText, TranslatedText);
		}
		
		OverlayWindow->MoveWindowTo(WindowPos);
		
		if (!OverlayWindow->IsVisible())
		{
			OverlayWindow->ShowWindow();
		}
		
		OverlayWindow->BringToFront();
	}
}

void FTooltipDetector::HideTranslation()
{
	bPendingTranslation = false;
	TranslationTimer = 0.0f;
	PendingText.Empty();

	// Check if Slate is still valid before destroying window
	if (FSlateApplication::IsInitialized() && OverlayWindow.IsValid())
	{
		OverlayWindow->RequestDestroyWindow();
		OverlayWindow.Reset();
	}
	else
	{
		// Just reset the pointer if Slate is shutting down
		OverlayWindow.Reset();
	}
	
	OverlayWidget.Reset();
}

void FTooltipDetector::UpdateOverlayPosition()
{
	if (!OverlayWindow.IsValid())
	{
		return;
	}
	
	// Calculate new position based on current tooltip position
	FVector2D WindowPos = FVector2D(CachedTooltipPosition.X, CachedTooltipPosition.Y + CachedTooltipSize.Y + 2.0f);
	
	// Ensure window stays on screen
	FDisplayMetrics DisplayMetrics;
	FSlateApplication::Get().GetDisplayMetrics(DisplayMetrics);
	FVector2D ScreenSize(DisplayMetrics.PrimaryDisplayWorkAreaRect.Right - DisplayMetrics.PrimaryDisplayWorkAreaRect.Left,
	                     DisplayMetrics.PrimaryDisplayWorkAreaRect.Bottom - DisplayMetrics.PrimaryDisplayWorkAreaRect.Top);
	
	FVector2D OverlaySize = OverlayWindow->GetSizeInScreen();
	
	if (WindowPos.Y + OverlaySize.Y > ScreenSize.Y)
	{
		// Place above tooltip instead
		WindowPos.Y = CachedTooltipPosition.Y - OverlaySize.Y - 2.0f;
	}
	
	WindowPos.X = FMath::Max(0.0f, WindowPos.X);
	WindowPos.Y = FMath::Max(0.0f, WindowPos.Y);
	
	OverlayWindow->MoveWindowTo(WindowPos);
}

FVector2D FTooltipDetector::GetMouseScreenPosition() const
{
	return FSlateApplication::Get().GetCursorPos();
}
