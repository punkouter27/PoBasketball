#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "StreetballDirector.h"
#include "BroadcastCamera.generated.h"

class UCineCameraComponent;

UENUM(BlueprintType)
enum class EBroadcastShot : uint8
{
	Sideline,
	Baseline,
	PressBox
};

UENUM(BlueprintType)
enum class EStreetballCameraMode : uint8
{
	Broadcast,
	Follow,
	Orbit,
	Free,
	Face        // 2026-11-24: close-up of the head from the front (key F; last in the C cycle)
};

/** Inputs the cut logic needs each frame (sim metres). */
struct POBASKETBALLUNREAL_API FBroadcastInputs
{
	double Time = 0.0;
	FVector3d Character = FVector3d::ZeroVector;
	FVector3d Ball = FVector3d::ZeroVector;
	double Speed = 0.0;                     // horizontal character speed m/s
	EStreetballState State = EStreetballState::Stand;
	FVector3d Rim[2];                       // east, west
	FVector HeadUE = FVector::ZeroVector;   // head bone, UE cm (face camera); zero = unknown
	FVector2d HeadingFwd = FVector2d(1.0, 0.0);   // sim heading (x forward, y left)
	FVector FaceDirUE = FVector::ZeroVector;      // where the face points (UE); zero = use HeadingFwd
};

/** Where the camera should be for a shot (UE cm). */
struct POBASKETBALLUNREAL_API FBroadcastTarget
{
	FVector Position = FVector::ZeroVector;
	FVector LookAt = FVector::ZeroVector;
	float FovDeg = 45.f;
};

/**
 * PRD 3.1 cut rules + framing, free of engine objects so tests can drive it:
 *   Baseline  : character within BaselineDistance of a rim, or JUMP_SHOT.
 *   PressBox  : ROAM with speed > SprintSpeed, or SCRAMBLE.
 *   Sideline  : otherwise (dolly on y = SidelineY, keeps character + ball in frame).
 * A cut happens only if the desired shot differs and at least CutHysteresis seconds passed.
 */
struct POBASKETBALLUNREAL_API FBroadcastLogic
{
	double SidelineY = -9.3;        // sim metres (court side), 2 m outside the sideline
	double SidelineHeight = 2.2;
	double BaselineDistance = 6.0;
	double SprintSpeed = 2.0;
	double CutHysteresis = 2.0;
	float FovMin = 22.f, FovMax = 60.f;
	float PressBoxFovMax = 80.f;    // scrambles can spread athlete and ball across the court
	double MinBaselineDistance = 4.5; // keeps close-range shots from filling the screen at ~1 m
	int32 ForcedShot = -1;          // -1 auto; else EBroadcastShot

	EBroadcastShot Current = EBroadcastShot::Sideline;
	double LastCutTime = -1e9;
	bool bFirst = true;

	EBroadcastShot Desired(const FBroadcastInputs& In) const;
	/** Applies hysteresis; returns true when a cut happened this call. */
	bool Decide(const FBroadcastInputs& In);
	FBroadcastTarget TargetFor(EBroadcastShot Shot, const FBroadcastInputs& In) const;
};

/** Critically damped tracking of a scalar/vector (Unity-style SmoothDamp). */
struct POBASKETBALLUNREAL_API FCriticalDamper
{
	static FVector Damp(const FVector& Current, const FVector& Target, FVector& Velocity, float SmoothTime, float Dt);
	static float Damp(float Current, float Target, float& Velocity, float SmoothTime, float Dt);
};

/** The one camera actor (pre-allocated by the world). */
UCLASS()
class POBASKETBALLUNREAL_API ABroadcastCamera : public AActor
{
	GENERATED_BODY()

public:
	ABroadcastCamera();

	/** Drive the camera for this frame. */
	void UpdateCamera(const FBroadcastInputs& In, float Dt);

	/** Standardized Profile B camera modes (F2 cycles). */
	void SetCameraMode(EStreetballCameraMode InMode);
	EStreetballCameraMode CycleCameraMode();
	EStreetballCameraMode GetCameraMode() const { return CameraMode; }
	void AddFreeOffset(const FVector& WorldDeltaUE);

	FBroadcastLogic Logic;
	float PositionSmoothTime = 0.45f;
	float LookSmoothTime = 0.25f;
	float FovSmoothTime = 0.6f;

	UPROPERTY(VisibleAnywhere) TObjectPtr<UCineCameraComponent> Camera;
	EBroadcastShot GetShot() const { return Logic.Current; }
	int32 GetCutCount() const { return CutCount; }
	float GetFocusDistanceCm() const;

private:
	FVector PosVel = FVector::ZeroVector, LookVel = FVector::ZeroVector;
	float FovVel = 0.f;
	FVector LookAt = FVector::ZeroVector;
	int32 CutCount = 0;
	float CutBlurSuppression = 0.f;
	EStreetballCameraMode CameraMode = EStreetballCameraMode::Broadcast;
	float OrbitAngleRad = 0.f;
	FVector FreePosUE = FVector::ZeroVector;
	FVector FreeLookAtUE = FVector::ZeroVector;
};
