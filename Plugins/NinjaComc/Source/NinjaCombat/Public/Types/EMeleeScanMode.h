// Ninja Bear Studio Inc., all rights reserved.
#pragma once

/**
 * Scan styles to allow more control over target detection.
 */
UENUM(BlueprintType)
enum class EMeleeScanMode : uint8
{
	/** Scan is performed across sockets and between their positions on each frame. */
	LineTrace,
	
	/** A box-shaped sweep is performed between last and current frame positions. */
	BoxSweep,
	
	/** A capsule-shaped sweep is performed between last and current frame positions. */
	CapsuleSweep,
	
	/** A sphere-shaped sweep is performed between last and current frame positions. */
	SphereSweep,
	
	/** During the scan, any targets colliding with a component will be hit. */
	ComponentOverlap
};