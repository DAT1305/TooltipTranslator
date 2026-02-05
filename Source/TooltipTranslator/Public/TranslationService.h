// Copyright TooltipTranslator Team. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"
#include "Http.h"

DECLARE_DELEGATE_TwoParams(FOnTranslationComplete, const FString& /* OriginalText */, const FString& /* TranslatedText */);
DECLARE_DELEGATE_TwoParams(FOnTranslationFailed, const FString& /* OriginalText */, const FString& /* ErrorMessage */);

/**
 * Service for translating text using Google Translate API
 */
class FTranslationService
{
public:
	FTranslationService();
	~FTranslationService();

	/** Request translation for a text */
	void Translate(const FString& Text, const FOnTranslationComplete& OnComplete, const FOnTranslationFailed& OnFailed);

	/** Clear the translation cache */
	void ClearCache();

	/** Get cache hit rate (for debugging) */
	float GetCacheHitRate() const;

private:
	/** Check if text is in cache */
	bool GetFromCache(const FString& Text, FString& OutTranslation);

	/** Add translation to cache */
	void AddToCache(const FString& Text, const FString& Translation);

	/** Process the HTTP response */
	void OnTranslationResponse(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bWasSuccessful, 
		FString OriginalText, FOnTranslationComplete OnComplete, FOnTranslationFailed OnFailed);

	/** Parse Google Translate API response */
	bool ParseTranslationResponse(const FString& JsonResponse, FString& OutTranslation);

	/** Build the Google Translate API URL */
	FString BuildApiUrl(const FString& Text) const;

private:
	/** Translation cache: Original -> Translated */
	TMap<FString, FString> Cache;

	/** LRU list for cache eviction */
	TArray<FString> CacheOrder;

	/** Cache statistics */
	int32 CacheHits;
	int32 CacheMisses;

	/** Pending HTTP requests (to cancel if needed) */
	TArray<FHttpRequestPtr> PendingRequests;

	/** Critical section for thread-safe cache access */
	FCriticalSection CacheLock;
};
