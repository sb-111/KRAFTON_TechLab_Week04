#pragma once
#include "pch.h"
#include "Public/Core/Object.h"

struct FStaticMesh;
struct FNormalVertex;

/**
* @brief '*.obj' 파일로부터 파싱된 'raw 데이터'
* 위치, uv, 법선 데이터가 각 분리된 목록으로 저장됨, 정점 중복이 제거되지 않은 상태
*/
struct FObjInfo
{
	// .obj 파일에 정의된 모든 위치, UV, 노말 데이터를 순서대로 저장하는 배열들 
	TArray<FVector> Positions;
	TArray<FVector2> UVs;
	TArray<FVector> Normals;

	// 'f' 라인에서 파싱된 인덱스들을 순서대로 저장하는 배열들
	// 모든 면의 인덱스가 거대한 스트림처럼 저장
	TArray<uint32> PositionIndices;
	TArray<uint32> UVIndices;
	TArray<uint32> NormalIndices;

	// .obj 파일에서 파싱한 머티리얼 정보 목록
	TArray<FObjMaterialInfo> Materials;

	// 'usemtl' 키워드를 기준으로 메시를 그룹화하기 위한 정보 구조체
	// 얘가 없으면 거대한 인덱스 목록만 남아 어떤 인덱스 묶음(삼각형)이 어떤 재질인지 구분할 수 없음
	// 모든 삼각형이 하나의 덩어리로 취급되어 단일 재질로 그려지게 될 것
	struct FMaterialGroup
	{
		int32 MaterialIndex = -1; // Materials 배열의 인덱스
		uint32 FirstFaceIndex;    // 이 머티리얼 그룹이 시작되는 면(face)의 순번
	};
	TArray<FMaterialGroup> MaterialGroups; // 파일에 정의된 머티리얼 그룹 목록
};
/**
* @brief '*.mtl' 파일에서 파싱된 단일 머티리얼 원시 정보
*/
struct FObjMaterialInfo
{
	FString Name; // 머티리얼 이름 (newtml)

	FVector AmbientColor;	// 주변광 색상 (Ka)
	FVector DiffuseColor;	// 확산광(기본) 색상 (Kd)
	FVector SpecularColor;	// 정반사(하이라이트) 색상 (Ks)
	float SpecularExponent; // 정반사 지수 (Ns)
	float Alpha;			// 알파값, 투명도 (d or Tr)

	FString DiffuseTexturePathFileName;  // Diffuse Texture Map = 기본 텍스처 경로 (map_Kd)
	FString SpecularTexturePathFileName; // Specular Texture Map (map_Ks)
};
class FObjImporter
{
public:
	/**
	* @brief Parsing and Cooking
	* @param .obj 파일 이름
	* @return 모든 처리가 완료된 FStaticMesh 포인터 반환
	*/
	static FStaticMesh* ParseAndConvert(const FString& FileName);
private:

	// Obj Parsing (*.obj to FObjInfo)
	/*
	* @brief .obj 파일을 파싱하여 원시 데이터를 FObjInfo 구조체에 넣는다.
	* @param FileName .obj 파일 이름
	* @param OutObjInfo 파싱된 데이터가 채워질 FObjInfo 참조
	* @return 파일 열기 및 파싱 성공 여부
	*/
	static bool ParseObjFile(const FString& FileName, FObjInfo& OutObjInfo);
	/**
	* @brief .mtl 파일을 파싱하여 머티리얼 정보 목록을 채운다.
	* @param FilePath .mtl 파일 전체 경로
	* @param OutStaticMesh 파싱된 머티리얼 정보가 채워질 배열의 참조
	* @return 파일 열기 및 파싱 성공 여부
	*/
	static bool ParseMtlFile(const path& FilePath, TArray<FObjMaterialInfo>& OutMaterials);

	/**
	* @brief FObjInfo의 raw data를 렌더링에 최적화된 FStaticMesh로 가공
	* 여기서 정점 중복 제거, 섹션 생성 등 최적화 이루어짐
	* @param ObjInfo 가공할 raw data
	* @param OutStaticMesh 가공된 데이터가 채워질 FStaticMesh 참조
	*/
	static void ConvertObjToStaticMesh(const FObjInfo& ObjInfo, FStaticMesh& OutStaticMesh);

	static FVector PositionToUEBasis(const FVector& InVector)
	{
		return FVector(InVector.X, -InVector.Y, InVector.Z);
	}
	static FVector2 UVToUEBasis(const FVector2& InVector)
	{
		return FVector2(InVector.X, 1 - InVector.Y);
	}
	
};

