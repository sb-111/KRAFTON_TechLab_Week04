#pragma once
#include "pch.h"
#include "Public/Mesh/StaticMesh.h"
class FObjManager
{
private:
	// FStaticMesh 저장
	static TMap<FString, FStaticMesh*> ObjStaticMeshMap;
public:
	static FStaticMesh* LoadObjStaticMeshAsset(const FStirng& PathFileName);
	static UStaticMesh* LoadObjStaticMesh(const FString& PathFileName);

};
