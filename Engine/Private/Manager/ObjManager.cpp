#include "Public/Manager/ObjManager.h"
/**
* @brief Map에서 FStaticMesh 찾아 반환, 없으면 생성 후 Map에 저장 후 반환
*/
FStaticMesh* FObjManager::LoadObjStaticMeshAsset(const FStirng& PathFileName)
{
	// if you find FStaticMesh in ObjStaticMeshMap, return that
	if (It = ObjStaticMeshMap.Find(PathFileName))
	{
		return It;
	}
	// OBJ Parsing and create a new FStaticMesh
	FStaticMesh NewFStaticMesh;
	NewFStaticMesh.PathFileName = PathFileName;
	
	ObjStaticMeshMap.Add(PathFileName, NewFStaticMesh);
	return NewFStaticMesh;
}
/**
* @brief 메모리에 존재하는 UStaticMesh 찾아 반환, 없으면 생성 후 반환
*/
UStaticMesh* FObjManager::LoadObjStaticMesh(const FString& PathFileName)
{
	// UStaticMesh를 순회하며, PathFileName과 일치하는 에셋 경로를 가진
	// 객체가 있으면 반환
	for (TObjectIterator<UStaticMesh> It; It; ++It)
	{
		UStaticMesh* StaticMesh = *It;
		if (StaticMesh->GetAssetPathFileName() == PathFileName)
		{
			return It;
		}
	}
	// 없는 경우 생성 후 반환
	FStaticMesh* Asset = FObjManager::LoadObjStaticMeshAsset(PathFileName);
	UStaticMesh* StaticMesh = NewObject<UStaticMesh>();
	StaticMesh->SetStaticMeshAsset(Asset);
	return StaticMesh;
}
