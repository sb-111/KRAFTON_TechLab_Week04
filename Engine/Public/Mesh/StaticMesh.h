#pragma once
#include "pch.h"
#include "Public/Core/Object.h"
struct FNormalVertex
{
	FVector Pos;
	FVector Normal;
	FVector4 Color;
	//FVector2 Tex;
};

struct FStaticMesh
{
	FString PathFileName;

	TArray<FNormalVertex> Vertices;
	TArray<uint32> Indices;

};
class UStaticMesh : public UObject
{
	DECLARE_CLASS(UStaticMesh, UObject)

	
};
