#pragma once

#include "CoreMinimal.h"

/** Compact standalone SHA-256 (FIPS 180-4) for UNITE policy/card verification (RULES.md R10, R14). */
namespace UniteSha256
{
	POBASKETBALLUNREAL_API FString HashBytesHex(const uint8* Data, int64 Len);
	POBASKETBALLUNREAL_API bool HashFileHex(const FString& FilePath, FString& OutHex);
}
