// Copyright TooltipTranslator Team. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "TickableEditorObject.h"
#include "Framework/Application/IInputProcessor.h"

class FTranslationService;
class STranslationOverlay;

/**
 * Input processor for handling translation hotkey
 */
class FTooltipTranslatorInputProcessor : public IInputProcessor
{
public:
	FTooltipTranslatorInputProcessor(class FTooltipDetector* InDetector)
		: Detector(InDetector)
	{
	}

	virtual void Tick(const float DeltaTime, FSlateApplication& SlateApp, TSharedRef<ICursor> Cursor) override {}

	virtual bool HandleKeyDownEvent(FSlateApplication& SlateApp, const FKeyEvent& InKeyEvent) override;

private:
	class FTooltipDetector* Detector;
};

/**
 * Detects tooltip widgets and triggers translation
 */
class FTooltipDetector : public FTickableEditorObject
{
public:
	FTooltipDetector();
	virtual ~FTooltipDetector();

	/** Start monitoring for tooltips */
	void Start();

	/** Stop monitoring */
	void Stop();

	/** FTickableEditorObject interface */
	virtual void Tick(float DeltaTime) override;
	virtual TStatId GetStatId() const override;
	virtual ETickableTickType GetTickableTickType() const override { return ETickableTickType::Always; }
	virtual bool IsTickableInEditor() const { return true; }
	
	/** Trigger manual translation via hotkey */
	void TriggerManualTranslation();

private:
	/** Check if there's an active tooltip and extract its text */
	void CheckForTooltip();

	/** Find tooltip window in the menu stack */
	TSharedPtr<class SWindow> FindTooltipWindow();

	/** Extract text from a tooltip window */
	FString ExtractTextFromWindow(TSharedPtr<SWindow> Window);

	/** Extract text from any widget recursively */
	FString ExtractTextFromWidget(TSharedPtr<SWidget> Widget);

	/** Handle translation result */
	void OnTranslationComplete(const FString& OriginalText, const FString& TranslatedText);

	/** Show translation overlay */
	void ShowTranslation(const FString& OriginalText, const FString& TranslatedText);
	
	/** Show tooltip info (manual mode) */
	void ShowTooltipInfo(const FString& TooltipText);
	
	/** Inject translation into tooltip window */
	void InjectTranslationIntoTooltip(TSharedPtr<SWindow> TooltipWindow, const FString& TranslatedText);
	
	/** Show translation window below tooltip */
	void ShowTranslationBelowTooltip(const FString& TranslatedText, FVector2D TooltipPos, FVector2D TooltipSize);
	
	/** Request translation */
	void RequestTranslation(const FString& Text);

	/** Hide translation overlay */
	void HideTranslation();
	
	/** Update overlay position to follow tooltip */
	void UpdateOverlayPosition();

	/** Get current mouse position in screen space */
	FVector2D GetMouseScreenPosition() const;

private:
	/** The translation service */
	TSharedPtr<FTranslationService> TranslationService;
	
	/** Input processor for hotkey */
	TSharedPtr<FTooltipTranslatorInputProcessor> InputProcessor;

	/** The translation overlay widget */
	TSharedPtr<STranslationOverlay> OverlayWidget;

	/** Window containing the overlay */
	TSharedPtr<SWindow> OverlayWindow;

	/** Last detected tooltip text (to avoid duplicate translations) */
	FString LastTooltipText;
	
	/** Last successfully translated tooltip text */
	FString LastTranslatedTooltipText;
	
	/** Last translation result */
	FString LastTranslationResult;
	
	/** Current tooltip window */
	TWeakPtr<SWindow> CurrentTooltipWindow;
	
	/** Set of tooltip windows that have been injected */
	TSet<SWindow*> InjectedTooltipWindows;
	
	/** Flag to track if translation was already injected */
	bool bTranslationInjected;
	
	/** Last Ctrl+Alt key state for detecting extended tooltip */
	bool bLastCtrlAltState;

	/** Timer for translation delay */
	float TranslationTimer;

	/** Whether we're waiting to show a translation */
	bool bPendingTranslation;

	/** Pending text to translate */
	FString PendingText;

	/** Cached mouse position */
	FVector2D CachedMousePosition;
	
	/** Cached tooltip position for overlay positioning */
	FVector2D CachedTooltipPosition;
	
	/** Cached tooltip size for overlay positioning */
	FVector2D CachedTooltipSize;
};
