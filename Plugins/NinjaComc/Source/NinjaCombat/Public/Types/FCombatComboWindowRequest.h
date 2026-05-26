// Ninja Bear Studio Inc., all rights reserved.
#pragma once

#include "CoreMinimal.h"
#include "FCombatComboWindowRequest.generated.h"

/**
 * Request data used to open a combo window.
 */
USTRUCT(BlueprintType)
struct NINJACOMBAT_API FCombatComboWindowRequest
{
	GENERATED_BODY()

private:

	/** Internal counter used to generate unique request ids. */
	static int32 NextRequestId;

public:

	/** Internal request id used to detect duplicate requests. */
	int32 RequestId = INDEX_NONE;

	/** Expected duration for this combo window. A negative value means unspecified. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combo Window Request")
	float Duration = -1.f;

	/** Object that is requesting the combo window. */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combo Window Request")
	TObjectPtr<const UObject> Source = nullptr;
	
	/** 
	 * If set to true, enables a timer fallback. 
	 * 
	 * This might be needed for non-scheduled notifies or other non-reliable
	 * sources. For the core system's Combo Window State, which runs in the scheduler,
	 * a fallback is not necessary.
	 */
	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combo Window Request")
	bool bEnableFallback = false;

	FCombatComboWindowRequest()
		: RequestId(++NextRequestId)
	{
	}
	
	explicit FCombatComboWindowRequest(const UObject* InSource)
		: RequestId(++NextRequestId), Source(InSource)
	{
	}
	
	FCombatComboWindowRequest(const UObject* InSource, const float InDuration)
		: RequestId(++NextRequestId), Duration(InDuration), Source(InSource)
	{
		bEnableFallback = InDuration > 0.f;
	}
	
	/** Checks if the fallback should be used, based on the core flag and duration. */
	bool ShouldUseFallback() const
	{
		return bEnableFallback && Duration > 0.f;
	}
};