#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "UnitePolicyGate.h"
#include "Unite/unitree_r1_a5.gen.h"
#include "StreetballAnimInstance.h"
#include "UniteR1Court.generated.h"

class UMuJoCoSim;
class UPolicyRunner;
class ABroadcastCamera;
class AStreetballGeomActor;
class USkeletalMeshComponent;
class USceneComponent;

/** One MuJoCo body -> proxy skeleton bone mapping for R29/R47 world-transform pose copy. */
struct FUniteR1BoneLink
{
	FName BoneName;
	int32 BoneIndex = INDEX_NONE;
	int32 BodyId = INDEX_NONE;
	FQuat RotOffset = FQuat::Identity; // Inverse(SimToUEQuat(q_home)) * q_bind_cs
	bool bDrivePosition = false;       // pelvis root
};

/**
 * Zero-allocation C++ UNITE v3.2 binding between UMuJoCoSim (unitree_r1_a5) and
 * UniteContract_unitree_r1_a5 (131 obs -> 28 actions, R6-R15, R34).
 */
struct POBASKETBALLUNREAL_API FUniteR1SimBinding
{
	bool Initialize(UMuJoCoSim* InSim, FString& OutError);
	bool IsInitialized() const { return bInit; }

	/** Build 131-float role-ordered observation into caller-owned buffer (zero alloc, R34). */
	void BuildObs(const UMuJoCoSim* InSim, const float PrevAction[UniteContract_unitree_r1_a5::kNRoles],
	              const float Cmd[3], float GaitPhase, float OutObs[UniteContract_unitree_r1_a5::kNObs]) const noexcept;

	/** Map 28 role-ordered actions to MuJoCo ctrl buffer (zero alloc, R7, R34). */
	void ActionToCtrl(const float RawAction[UniteContract_unitree_r1_a5::kNAction], TArray<float>& OutCtrl) const noexcept;

	/** Check R36 fall rule on the R1 (height < 0.55 * home_z or |g_z| < 0.3). */
	bool IsFallen(const UMuJoCoSim* InSim) const noexcept;

	/** Current pelvis position in sim space (m) and heading yaw (rad). */
	void GetPelvisPoseSim(const UMuJoCoSim* InSim, FVector3d& OutPos, double& OutYaw) const noexcept;

	int32 PelvisBodyId = INDEX_NONE;
	int32 RootQAdr = -1;
	int32 RootVAdr = -1;
	int32 NumActuators = 0;
	double HomeZ = 0.7332;
	int32 RoleQAdr[UniteContract_unitree_r1_a5::kNRoles];
	int32 RoleVAdr[UniteContract_unitree_r1_a5::kNRoles];
	int32 RoleActId[UniteContract_unitree_r1_a5::kNRoles];

private:
	bool bInit = false;
};

/**
 * UNITE v3.2 Virtual Unitree R1 locomotion world on the PoBasketballUnreal court.
 * - Reads PoPunkouterSoftware/docs/unite/creatures/unitree_r1_a5/creature.xml by path (R26/R27, never copied).
 * - Applies & asserts R15 solver options (dt=0.005, decimation=4, pyramidal, Newton, gravity=[0,0,-9.81]).
 * - Loads portable UNITE stand + walk brains through FUnitePolicyGate (R14/R41/R46) on NNE CPU (R34).
 * - Drives SK_unitree_r1_a5_Proxy (Chaos OFF, R29/R33/R47) via UStreetballAnimInstance (fallback: MJCF geom actors).
 * - Tier-2 court locomotion controller switches Stand / Roam waypoints and supports WASD override + Testbed pushes.
 */
UCLASS()
class POBASKETBALLUNREAL_API AUniteR1CourtWorld : public AActor
{
	GENERATED_BODY()

public:
	AUniteR1CourtWorld();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** Build runtime host XML mounting court.xml (without palm pairs) + UNITE unitree_r1_a5 creature.xml. */
	static bool WriteHostCourtXml(const FString& OutXmlPath, FString& OutError);

	/** Assert R15 physics options & MuJoCo 4.1.0 version on a loaded UMuJoCoSim. */
	static bool AssertR15Physics(const UMuJoCoSim* InSim, FString& OutError);

	/** Setup sim, pre-allocated actors, proxy mesh, and verified UNITE brains. */
	bool Setup(UWorld* InWorld, const FString& StandBrainOverride = FString(),
	           const FString& WalkBrainOverride = FString(), bool bAllowDev = false);

	/** Execute one 50 Hz control step (zero heap allocations in obs/policy/ctrl path). */
	void StepControl();

	/** Reset R1 to the court home keyframe (never spawns/destroys actors). */
	void ResetEpisode();

	/** Measure max proxy-vs-MuJoCo bone error in mm and deg (R34 verification). */
	void MeasureProxyError(double& OutMaxPosMm, double& OutMaxAngleDeg) const;

	/** Push interpolated (or Alpha=1 exact) MuJoCo body transforms onto the proxy skeleton and dynamic geoms. */
	void UpdateVisuals(float Alpha);

	UMuJoCoSim* GetSim() const { return Sim; }
	const FUniteR1SimBinding& GetBinding() const { return Binding; }
	bool IsStandLoaded() const { return StandPolicy != nullptr; }
	bool IsWalkLoaded() const { return WalkPolicy != nullptr; }
	int32 GetPolicySteps() const { return PolicySteps; }
	int32 GetFallCount() const { return FallCount; }
	const FString& GetLastRefusal() const { return LastRefusal; }
	bool IsChaosDisabled() const;

	/** Standard UE5 R1 proxy asset paths imported from PoPunkouterSoftware/docs/unite/creatures/unitree_r1_a5/skin.glb. */
	static constexpr const TCHAR* R1ProxyMeshPath = TEXT("/Game/Creatures/unitree_r1_a5/SK_unitree_r1_a5_Proxy.SK_unitree_r1_a5_Proxy");
	static constexpr const TCHAR* R1ProxyMeshAltPath = TEXT("/Game/Creatures/unitree_r1_a5/skin/SkeletalMeshes/SK_unitree_r1_a5_Proxy.SK_unitree_r1_a5_Proxy");

	UPROPERTY(VisibleAnywhere) TObjectPtr<USceneComponent> Root;
	UPROPERTY(VisibleAnywhere) TObjectPtr<USkeletalMeshComponent> ProxyMesh;

private:
	void BindProxySkeleton();
	void ComputeTier2Command(float OutCmd[3], bool& OutUseWalk);
	void HandleInput();
	void TickSelfTest();

	UPROPERTY() TObjectPtr<UMuJoCoSim> Sim = nullptr;
	UPROPERTY() TObjectPtr<UPolicyRunner> StandPolicy = nullptr;
	UPROPERTY() TObjectPtr<UPolicyRunner> WalkPolicy = nullptr;
	UPROPERTY() TObjectPtr<ABroadcastCamera> Camera = nullptr;
	UPROPERTY() TArray<TObjectPtr<AStreetballGeomActor>> GeomActors;
	UPROPERTY() TArray<TObjectPtr<AStreetballGeomActor>> DynamicGeomActors;

	FUniteR1SimBinding Binding;
	FUnitePolicyInfo StandInfo;
	FUnitePolicyInfo WalkInfo;
	FString LastRefusal;

	// Pre-allocated zero-alloc control buffers (R34)
	TArray<float> ObsBuf;
	TArray<float> ActionBuf;
	TArray<float> CtrlBuf;
	float PrevAction[UniteContract_unitree_r1_a5::kNRoles];
	float CurrentCmd[3] = { 0.f, 0.f, 0.f };
	float GaitPhase = 0.f;
	double SimAccum = 0.0;
	double SimElapsed = 0.0;

	// Interpolation snapshots (R32: fixed-step sim, interpolated render, no extrapolation)
	TArray<FVector> PrevBodyPosUE;
	TArray<FQuat> PrevBodyRotUE;
	TArray<FVector> CurrBodyPosUE;
	TArray<FQuat> CurrBodyRotUE;

	// Proxy mesh binding (R29/R47)
	TArray<FUniteR1BoneLink> ProxyLinks;
	FStreetballBoneTargets BoneTargets;
	bool bHasProxyMesh = false;

	// Tier-2 locomotion waypoints on the 28 x 15 m court
	TArray<FVector2d> Waypoints;
	int32 WaypointIdx = 0;
	bool bRoamMode = true;
	bool bManualCmd = false;
	bool bPaused = false;
	bool bReady = false;

	// Self-test harness (-StreetballR1SelfTest)
	bool bSelfTest = false;
	bool bSelfTestPushed = false;
	int32 PolicySteps = 0;
	int32 FallCount = 0;
	bool bWasFallen = false;
	double SelfTestMaxPosMm = 0.0;
	double SelfTestMaxAngDeg = 0.0;
};
