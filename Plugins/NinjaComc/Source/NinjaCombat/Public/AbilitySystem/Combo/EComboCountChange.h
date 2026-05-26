// Ninja Bear Studio Inc., all rights reserved.
#pragma once

/**
 * Possible changes that the combo task will do to the combo change on activation.
 */
UENUM(BlueprintType)
enum class EComboCountChange : uint8
{
	/** The count won't be changed. Something else will have to do it, like a successful hit detection. */
	NoChange,

	/** Increments the count, moving the Combo to the next state, ready for the next input. */
	IncrementCount,

	/** Resets the count, allowing the combo to loop from the start. */
	ResetCount,
};