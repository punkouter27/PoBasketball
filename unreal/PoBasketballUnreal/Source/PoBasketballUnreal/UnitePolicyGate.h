#pragma once

#include "CoreMinimal.h"

class UPolicyRunner;

/** Verified UNITE v3.2 policy metadata (RULES.md R10, R14, R17, R41, R46). */
struct POBASKETBALLUNREAL_API FUnitePolicyInfo
{
	FString PolicyName;
	FString Creature;
	FString Skill;
	FString Tier;
	FString MujocoVersion;
	FString InterfaceSha256;
	FString MorphologySha256;
	FString PhysicsSha256;
	FString PolicySha256;
	int32 ContractVersion = 0;
	bool bPortable = false;
	bool bTestOnly = false;
};

/**
 * UNITE v3.2 sidecar & contract-lock verifier and NNE CPU loader for unitree_r1_a5.
 * Refuses any contract/version/hash/portability mismatch without degrading or reshaping inputs (R14, R41, R46).
 */
struct POBASKETBALLUNREAL_API FUnitePolicyGate
{
	/** Verify contracts.lock.json agrees with the compiled UniteContract_unitree_r1_a5 header. */
	static bool VerifyLock(const FString& LockPath, FString& OutError);

	/** Verify an ONNX file and its sidecar JSON against the lock + compiled contract. */
	static bool Verify(const FString& OnnxPath, const FString& LockPath, bool bAllowDev,
	                   FUnitePolicyInfo& OutInfo, FString& OutError);

	/** Verify and load into a UPolicyRunner on NNERuntimeORTCpu (R34). */
	static bool Load(UObject* Outer, const FString& OnnxPath, const FString& LockPath, bool bAllowDev,
	                 UPolicyRunner*& OutRunner, FUnitePolicyInfo& OutInfo, FString& OutError);
};
