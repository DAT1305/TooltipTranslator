// Copyright TooltipTranslator Team. All Rights Reserved.

#include "TranslationService.h"
#include "TooltipTranslatorSettings.h"
#include "Misc/Base64.h"
#include "Dom/JsonObject.h"
#include "Serialization/JsonSerializer.h"
#include "Serialization/JsonWriter.h"

FTranslationService::FTranslationService()
	: CacheHits(0)
	, CacheMisses(0)
{
}

FTranslationService::~FTranslationService()
{
	// Cancel any pending requests
	for (FHttpRequestPtr Request : PendingRequests)
	{
		if (Request.IsValid())
		{
			Request->CancelRequest();
		}
	}
	PendingRequests.Empty();
}

void FTranslationService::Translate(const FString& Text, const FOnTranslationComplete& OnComplete, const FOnTranslationFailed& OnFailed)
{
	if (Text.IsEmpty())
	{
		OnFailed.ExecuteIfBound(Text, TEXT("Empty text provided"));
		return;
	}

	const UTooltipTranslatorSettings* Settings = UTooltipTranslatorSettings::Get();
	if (!Settings || !Settings->IsConfigured())
	{
		OnFailed.ExecuteIfBound(Text, TEXT("Translation service not configured"));
		return;
	}

	// Check cache first
	FString CachedTranslation;
	if (GetFromCache(Text, CachedTranslation))
	{
		OnComplete.ExecuteIfBound(Text, CachedTranslation);
		return;
	}

	// Build API URL
	FString ApiUrl = BuildApiUrl(Text);

	// Create HTTP request
	TSharedRef<IHttpRequest, ESPMode::ThreadSafe> HttpRequest = FHttpModule::Get().CreateRequest();
	HttpRequest->SetURL(ApiUrl);
	HttpRequest->SetVerb(TEXT("GET"));
	HttpRequest->SetHeader(TEXT("Content-Type"), TEXT("application/json"));

	// Bind response handler
	FHttpRequestCompleteDelegate ResponseDelegate;
	ResponseDelegate.BindRaw(this, &FTranslationService::OnTranslationResponse, Text, OnComplete, OnFailed);
	HttpRequest->OnProcessRequestComplete() = ResponseDelegate;

	// Store request
	PendingRequests.Add(HttpRequest);

	// Execute request
	HttpRequest->ProcessRequest();
}

bool FTranslationService::GetFromCache(const FString& Text, FString& OutTranslation)
{
	FScopeLock Lock(&CacheLock);
	
	if (FString* Found = Cache.Find(Text))
	{
		OutTranslation = *Found;
		CacheHits++;
		
		// Move to end of LRU list
		CacheOrder.Remove(Text);
		CacheOrder.Add(Text);
		
		return true;
	}
	
	CacheMisses++;
	return false;
}

void FTranslationService::AddToCache(const FString& Text, const FString& Translation)
{
	FScopeLock Lock(&CacheLock);
	
	const UTooltipTranslatorSettings* Settings = UTooltipTranslatorSettings::Get();
	int32 MaxSize = Settings ? Settings->MaxCacheSize : 1000;

	// Evict oldest entries if cache is full
	while (Cache.Num() >= MaxSize && CacheOrder.Num() > 0)
	{
		FString Oldest = CacheOrder[0];
		Cache.Remove(Oldest);
		CacheOrder.RemoveAt(0);
	}

	Cache.Add(Text, Translation);
	CacheOrder.Add(Text);
}

void FTranslationService::ClearCache()
{
	FScopeLock Lock(&CacheLock);
	Cache.Empty();
	CacheOrder.Empty();
	CacheHits = 0;
	CacheMisses = 0;
}

float FTranslationService::GetCacheHitRate() const
{
	int32 Total = CacheHits + CacheMisses;
	return Total > 0 ? (float)CacheHits / (float)Total : 0.0f;
}

void FTranslationService::OnTranslationResponse(FHttpRequestPtr Request, FHttpResponsePtr Response, bool bWasSuccessful,
	FString OriginalText, FOnTranslationComplete OnComplete, FOnTranslationFailed OnFailed)
{
	// Remove from pending list
	PendingRequests.Remove(Request);

	if (!bWasSuccessful || !Response.IsValid())
	{
		OnFailed.ExecuteIfBound(OriginalText, TEXT("HTTP request failed"));
		return;
	}

	int32 ResponseCode = Response->GetResponseCode();
	if (ResponseCode != 200)
	{
		FString ErrorMsg = FString::Printf(TEXT("HTTP error %d: %s"), ResponseCode, *Response->GetContentAsString());
		OnFailed.ExecuteIfBound(OriginalText, ErrorMsg);
		return;
	}

	FString TranslatedText;
	if (ParseTranslationResponse(Response->GetContentAsString(), TranslatedText))
	{
		AddToCache(OriginalText, TranslatedText);
		OnComplete.ExecuteIfBound(OriginalText, TranslatedText);
	}
	else
	{
		OnFailed.ExecuteIfBound(OriginalText, TEXT("Failed to parse translation response"));
	}
}

bool FTranslationService::ParseTranslationResponse(const FString& JsonResponse, FString& OutTranslation)
{
	// Google Translate API v2 response format:
	// {
	//   "data": {
	//     "translations": [
	//       {
	//         "translatedText": "Xin chào",
	//         "detectedSourceLanguage": "en"
	//       }
	//     ]
	//   }
	// }

	TSharedPtr<FJsonObject> JsonObject;
	TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(JsonResponse);

	if (!FJsonSerializer::Deserialize(Reader, JsonObject) || !JsonObject.IsValid())
	{
		return false;
	}

	const TSharedPtr<FJsonObject>* DataObject;
	if (!JsonObject->TryGetObjectField(TEXT("data"), DataObject))
	{
		return false;
	}

	const TArray<TSharedPtr<FJsonValue>>* Translations;
	if (!(*DataObject)->TryGetArrayField(TEXT("translations"), Translations) || Translations->Num() == 0)
	{
		return false;
	}

	const TSharedPtr<FJsonObject>* FirstTranslation;
	if (!(*Translations)[0]->TryGetObject(FirstTranslation))
	{
		return false;
	}

	FString TranslatedText;
	if (!(*FirstTranslation)->TryGetStringField(TEXT("translatedText"), TranslatedText))
	{
		return false;
	}

	OutTranslation = TranslatedText;
	return true;
}

FString FTranslationService::BuildApiUrl(const FString& Text) const
{
	const UTooltipTranslatorSettings* Settings = UTooltipTranslatorSettings::Get();
	
	FString EncodedText = FGenericPlatformHttp::UrlEncode(Text);
	FString ApiKey = Settings ? Settings->GoogleTranslateAPIKey : FString();
	FString TargetLang = Settings ? Settings->TargetLanguageCode : TEXT("vi");
	FString SourceLang = Settings ? Settings->SourceLanguageCode : TEXT("en");

	// Google Translate API v2 endpoint
	return FString::Printf(
		TEXT("https://translation.googleapis.com/language/translate/v2?key=%s&q=%s&source=%s&target=%s&format=text"),
		*ApiKey,
		*EncodedText,
		*SourceLang,
		*TargetLang
	);
}
