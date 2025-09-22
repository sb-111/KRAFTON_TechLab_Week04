#pragma once
#include "pch.h"
#include "Public/Core/Object.h"
struct FNormalVertex
{
	FVector Pos;
	FVector Normal;
	FVector4 Color;
	FVector2 Tex;
};

// Cooked Data 
struct FStaticMesh
{
	FString PathFileName;

	TArray<FNormalVertex> Vertices;
	TArray<uint32> Indices;

};
// Raw Data
struct FObjInfo
{
	// Vertex List
	// UV List
	// Normal List
	// Vertex Index List
	// UV Index List
	// Normal Index List
	// Material List
	// Texture List

};
struct FObjMaterialInfo
{
	// Diffuse Scalar
	// Diffuse Texture

};
struct FObjImporter
{
	// Obj Parsing (*.obj to FObjInfo)
	
	// Material Parsing (*.obj to FObjMaterialInfo)
	 
	// Convert the Raw data to Cooked data (FStaticMesh)
};
class UStaticMesh : public UObject
{
	DECLARE_CLASS(UStaticMesh, UObject)

public:
	const FString& GetAssetPathFileName();
	void SetStaticMeshAsset(FStaticMesh* InStaticMesh);

private:
	FStaticMesh* StaticMeshAsset;

};
