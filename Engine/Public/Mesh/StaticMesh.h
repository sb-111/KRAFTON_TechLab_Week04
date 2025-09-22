#pragma once
#include "pch.h"
#include "Public/Core/Object.h"
/*
* @brief 렌더링에 사용될 최정 정점(Vertex)의 구조체
* 위치, 법선, 색상, UV 좌표가 모두 포함
*/
struct FNormalVertex
{
	FVector Pos;
	FVector Normal;
	FVector4 Color;
	FVector2 Tex;
};

/*
* @brief 메시의 일부를 정의하는 구조체, 다중 머티리얼을 구현하는 핵심
* 각 섹션은 특정 머티리얼을 사용하며, 인덱스 버퍼의 특정 범위를 렌더링함
*/
struct FMeshSection
{
	int32 MaterialIndex; // 이 섹션이 참조하는 머티리얼 인덱스
	uint32 StartIndex;   // 전체 인덱스 버퍼에서 이 섹션이 시작되는 위치
	uint32 IndexCount;   // 이 섹션을 그리는데 필요한 인덱스 총 개수
};

/*
* @brief Cooked Data
* 파싱 및 최적화가 완료되어 렌더링에 바로 사용할 수 있는 메시 데이터
* 모든 정점은 중복이 제거되어 있으며, 인덱스 버퍼는 섹션별로 나뉘어 구성
*/
struct FStaticMesh
{
	FString PathFileName;

	TArray<FNormalVertex> Vertices; // 중복 없는 모든 정점 데이터
	TArray<uint32> Indices;			// 삼각형 구성 위한 인덱스 데이터
	TArray<FMeshSection> Sections;  // 다중 머티리얼 위한 섹션 목록
	TArray<UMaterial*> DefaultMaterials; // 각 섹션(머티리얼 슬롯)에 대한 기본 머티리얼 에셋 목록
};
/**
* @brief '*.obj' 파일로부터 파싱된 raw 데이터
* 위치, uv, 법선 데이터가 각 분리된 목록으로 저장됨, 정점 중복이 제거되지 않은 상태
*/
struct FObjInfo
{
	// Vertex List 'v'
	TArray<FVector> Positions; 
	// UV List 'vt'
	TArray<FVector2> UVs;
	// Normal List 'vn'
	TArray<FVector> Normals;

	// Vertex Index List
	// UV Index List
	// Normal Index List
	// Material List
	// Texture List

};
/**
* @brief '*.mtl' 파일에서 파싱된 단일 머티리얼 원시 정보
*/
struct FObjMaterialInfo
{
	// Diffuse Scalar
	// Diffuse Texture

};
/**
* @brief '*.obj' 파일로부터 파싱된 raw 데이터
* 위치, uv, 법선 데이터가 각 분리된 목록으로 저장됨, 정점 중복이 제거되지 않은 상태
*/
struct FObjImporter
{
public:

private:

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
