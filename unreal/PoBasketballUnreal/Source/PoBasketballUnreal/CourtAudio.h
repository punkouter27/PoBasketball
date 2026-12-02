#pragma once

#include "CoreMinimal.h"
#include "Engine/DataAsset.h"
#include "CourtAudio.generated.h"

class UMuJoCoSim;
class USoundBase;
class USoundAttenuation;
class UAudioComponent;
class AActor;

UENUM(BlueprintType)
enum class EStreetballSurface : uint8
{
	Unknown,
	Asphalt,
	WoodBoard,
	SteelRim,
	Leather
};

UENUM(BlueprintType)
enum class ECourtSound : uint8
{
	BallFloor,
	BallPalm,
	ShoeFloor,
	BallRim,
	BallBoard,
	NetRattle,
	CrowdCheer,     // presentation events (make / swish / save)
	CrowdGroan,     // miss / fall
	Grunt,          // grandma effort on jumps
	Count UMETA(Hidden)
};

/**
 * PRD 3.2 sound mapping. Slots hold MetaSound sources (Scripts/make_metasounds.py) that read the float input
 * "Impact" (0..1, impact speed / SpeedForFullVolume); plain sound waves still work and ignore it.
 */
UCLASS(BlueprintType)
class POBASKETBALLUNREAL_API UCourtAudioBank : public UDataAsset
{
	GENERATED_BODY()
public:
	UPROPERTY(EditAnywhere, Category = "Sounds") TObjectPtr<USoundBase> BallFloor;
	UPROPERTY(EditAnywhere, Category = "Sounds") TObjectPtr<USoundBase> BallPalm;
	UPROPERTY(EditAnywhere, Category = "Sounds") TObjectPtr<USoundBase> ShoeFloor;
	UPROPERTY(EditAnywhere, Category = "Sounds") TObjectPtr<USoundBase> BallRim;
	UPROPERTY(EditAnywhere, Category = "Sounds") TObjectPtr<USoundBase> BallBoard;
	UPROPERTY(EditAnywhere, Category = "Sounds") TObjectPtr<USoundBase> NetRattle;
	UPROPERTY(EditAnywhere, Category = "Sounds") TObjectPtr<USoundBase> CrowdCheer;
	UPROPERTY(EditAnywhere, Category = "Sounds") TObjectPtr<USoundBase> CrowdGroan;
	UPROPERTY(EditAnywhere, Category = "Sounds") TObjectPtr<USoundBase> Grunt;
	/** Looping city soundscape (MetaSound), started once at setup, 2D. */
	UPROPERTY(EditAnywhere, Category = "Sounds") TObjectPtr<USoundBase> Ambience;
	UPROPERTY(EditAnywhere, Category = "Mapping") float AmbienceVolume = 0.6f;
	/** Impact speed (m/s) that maps to full volume. */
	UPROPERTY(EditAnywhere, Category = "Mapping") float SpeedForFullVolume = 8.f;
	UPROPERTY(EditAnywhere, Category = "Mapping") float MinVolume = 0.15f;
	/** Pitch = 1 + PitchRange * (speed/SpeedForFullVolume - 0.5), clamped. */
	UPROPERTY(EditAnywhere, Category = "Mapping") float PitchRange = 0.4f;
	/** Optional 3D attenuation asset applied to pooled impact components. */
	UPROPERTY(EditAnywhere, Category = "Spatial") TObjectPtr<USoundAttenuation> SpatialAttenuation;
	/** Ambience volume multiplier while voice/crowd is speaking (ducking). */
	UPROPERTY(EditAnywhere, Category = "Spatial") float AmbienceDuckMultiplier = 0.55f;

	USoundBase* SoundFor(ECourtSound S) const;
	static float SurfaceHardness(EStreetballSurface S);
};

/** One fired event (also kept in a ring buffer for tests and debugging). */
struct POBASKETBALLUNREAL_API FCourtAudioEvent
{
	ECourtSound Kind = ECourtSound::BallFloor;
	EStreetballSurface Surface = EStreetballSurface::Unknown;
	double Time = 0.0;              // sim time
	FVector PositionUE = FVector::ZeroVector;
	FVector NormalUE = FVector::UpVector;
	float Speed = 0.f;              // impact speed m/s
	float Volume = 1.f;
	float Pitch = 1.f;
	const TCHAR* Pair = TEXT("");   // "ball|floor" etc. (string literal: no allocation per event)
};

/**
 * Per-physics-step contact sampler: rising edge per geom pair -> debounced event with impact
 * speed, mapped to volume/pitch. Engine-free except for the playback hook, so tests can feed a
 * scripted sim.
 */
struct POBASKETBALLUNREAL_API FContactAudioProcessor
{
	bool Initialize(UMuJoCoSim* Sim);
	/** Call after every mj_step. Appends new events to OutEvents (does not clear it). */
	void Process(UMuJoCoSim* Sim, TArray<FCourtAudioEvent>& OutEvents);
	/** External event (e.g. a score) at a sim-space position. */
	FCourtAudioEvent MakeEvent(ECourtSound Kind, double Time, const FVector3d& PosSim, float Speed, const TCHAR* Pair) const;

	double DebounceS = 0.06;
	double ShoeLateralMin = 0.5;     // m/s
	float SpeedForFullVolume = 8.f, MinVolume = 0.15f, PitchRange = 0.4f;

private:
	int32 Floor = -1, Ball = -1, Foot[2] = {-1, -1}, Toe[2] = {-1, -1}, Palm[2] = {-1, -1}, FootBody[2] = {-1, -1};
	int32 BallQ = -1, BallV = -1;
	TArray<bool> RimMask, BoardMask;
	TSet<uint64> ActivePairs;          // pairs in contact last step
	TSet<uint64> ScratchPairs;         // pairs in contact this step (swapped with ActivePairs, never freed)
	TMap<uint64, double> LastFire;     // debounce per pair
	static uint64 Key(int32 A, int32 B) { if (A > B) Swap(A, B); return ((uint64)(uint32)A << 32) | (uint32)B; }
};

/** Owns a fixed pool of audio components (no per-event allocation) and plays events through the bank. */
class POBASKETBALLUNREAL_API FCourtAudioPlayer
{
public:
	void Initialize(AActor* Owner, UCourtAudioBank* InBank, int32 PoolSize = 8);
	void Play(const FCourtAudioEvent& E);
	/** Start the looping ambience (2D). Call once after Initialize. */
	void StartAmbience(AActor* Owner);
	/** Smoothly duck ambience when voice/crowd plays and recover afterwards (called from Tick). */
	void NotifyVoiceOrCrowd(float DurationS = 0.85f);
	void Tick(float DeltaSeconds);
	void SetTimeScale(float InTimeScale) { TimeScale = FMath::Clamp(InTimeScale, 0.1f, 4.f); }
	/** Continuous lateral shoe slip speed (m/s) for procedural squeak modulation. */
	void UpdateShoeSlip(float LateralSpeed, const FVector& PosUE);
	bool HasBank() const { return Bank != nullptr; }
	bool IsAmbiencePlaying() const;
	int32 PlayedCount = 0;
private:
	TWeakObjectPtr<UCourtAudioBank> Bank;
	TArray<TWeakObjectPtr<UAudioComponent>> Pool;
	TWeakObjectPtr<UAudioComponent> AmbienceComp;
	TWeakObjectPtr<UAudioComponent> ShoeSqueakComp;
	int32 Next = 0;
	float TimeScale = 1.f;
	float DuckTimer = 0.f;
	float CurrentDuck = 1.f;
};
