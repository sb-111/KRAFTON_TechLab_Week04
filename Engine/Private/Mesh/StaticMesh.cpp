#include "Public/Mesh/StaticMesh.h"
IMPLEMENT_CLASS(UStaticMesh, UObject)

const FString& UStaticMesh::GetAssetPathFileName()
{
	return StaticMeshAsset->PathFileName;
}
void UStaticMesh::SetStaticMeshAsset(FStaticMesh* InStaticMesh)
{
	StaticMeshAsset = InStaticMesh;
}
