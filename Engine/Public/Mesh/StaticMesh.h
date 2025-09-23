#pragma once
#include "pch.h"
#include "Public/Core/Object.h"
/*
* @brief 렌더링에 사용될 최종 정점(Vertex)의 구조체
* 위치, 법선, 색상, UV 좌표가 모두 포함
*/
struct FNormalVertex
{
	FVector Pos;
	FVector Normal;
	FVector4 Color;
	FVector2 Tex;
};
struct FStaticMaterial
{
	FString Name;
	FVector AmbientColor;
	FVector DiffuseColor;
	FVector SpecularColor;
	float SpecularExponent;
	float Alpha;
	FString SpecularPath;
	FString DiffusePath;
	//ID3D11ShaderResourceView* DiffuseSRV = nullptr;
	ID3D11ShaderResourceView* TextureSRV = nullptr;
	bool bUseTexture = false;

};
/*
* @brief '메시의 일부를 정의'하는 구조체, 다중 머티리얼을 구현하는 핵심
* 각 섹션은 '특정 머티리얼을 사용'하며, 인덱스 버퍼의 특정 범위를 렌더링함
*/
struct FMeshSection
{
	int32 MaterialIndex; // 이 섹션이 참조하는 머티리얼 인덱스
	uint32 StartIndex;   // 전체 인덱스 버퍼에서 이 섹션이 시작되는 위치
	uint32 IndexCount;   // 이 섹션을 그리는데 필요한 인덱스 총 개수
};

/*
* @brief 'Cooked Data'
* 파싱 및 최적화가 완료되어 렌더링에 바로 사용할 수 있는 메시 데이터
* 모든 정점은 중복이 제거되어 있으며, 인덱스 버퍼는 섹션별로 나뉘어 구성
*/
struct FStaticMesh
{
	FString PathFileName;
	TArray<FNormalVertex> Vertices; // 중복 없는 모든 정점 데이터
	TArray<uint32> Indices;			// 삼각형 구성 위한 인덱스 데이터

	TArray<FMeshSection> Sections;  // 다중 머티리얼 위한 섹션 목록
	TArray<FStaticMaterial> Materials;
	//TArray<UMaterial*> DefaultMaterials; // 각 섹션(머티리얼 슬롯)에 대한 기본 머티리얼 에셋 목록

	uint32 VertexCount = 0;
	uint32 IndexCount = 0;
	uint32 ByteWidth = 0;

	ID3D11Buffer* VertexBuffer = nullptr;
	ID3D11Buffer* IndexBuffer = nullptr;

	FStaticMesh() = default;
	~FStaticMesh()
	{
		if (VertexBuffer)
		{
			VertexBuffer->Release();
			VertexBuffer = nullptr;
		}
		if (IndexBuffer)
		{
			IndexBuffer->Release();
			IndexBuffer = nullptr;
		}
	}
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
