#include "pch.h"
#include "Public/Mesh/ObjImporter.h"
#include "Public/Mesh/StaticMesh.h"
#include "Public/Manager/Path/PathManager.h"
#include "Mesh/ResourceManager.h"
FStaticMesh* FObjImporter::ParseAndConvert(const FString& FileName)
{
	// 1. obj 파싱하여 FObjInfo 채우기
	FObjInfo RawData;
	if (!ParseObjFile(FileName, RawData))
	{
		return nullptr;
	}

	// 2. 렌더링에 사용할 Cooked Data인 FStaticMesh 생성
	FStaticMesh* CookedData = new FStaticMesh();
	// 3. RawData를 기반으로 CookedData 채우기
	ConvertObjToStaticMesh(RawData, *CookedData);
	// 4. CookedData에 파일 이름 저장
	CookedData->PathFileName = FileName;
	// 5. 완성된 CookedData 반환
	return CookedData;
}
bool FObjImporter::ParseObjFile(const FString& FileName, FObjInfo& OutObjInfo)
{
	// 파일 경로를 조합하고 파일 열기
	const path FilePath = UPathManager::GetInstance().GetDataPath() / FileName;
	std::ifstream File(FilePath);
	if (!File.is_open())
	{
		UE_LOG("Failed to open file : %s", FilePath.c_str());
		return false;
	}

	FString Line;
	uint32 FaceCount = 0; // 현재까지 파싱된 면(face) 개수 추적

	// 파일 끝까지 한줄 씩 읽기
	while (std::getline(File, Line))
	{
		std::stringstream Stream(Line);
		FString Prefix;
		Stream >> Prefix; // 각 줄의 맨 앞 키워드(v, vt, f 등) 읽기
		if (Prefix == "v")
		{
			float X, Y, Z;
			Stream >> X >> Y >> Z;
			OutObjInfo.Positions.Add(FVector(X, Y, Z));
		}
		else if (Prefix == "vt")
		{
			float U, V;
			Stream >> U >> V;
			OutObjInfo.UVs.Add(FVector2(U, V));
		}
		else if (Prefix == "vn")
		{
			float X, Y, Z;
			Stream >> X >> Y >> Z;
			OutObjInfo.Normals.Add(FVector(X, Y, Z));
		}
		else if (Prefix == "mtllib") // 참조할 머티리얼 파일 -> mtl에서 Materials 채운다.
		{
			FString MtlFileName;
			Stream >> MtlFileName;
			path MtlFilePath = FilePath.parent_path() / MtlFileName;
			// FObjInfo의 Materials를 채움
			ParseMtlFile(MtlFilePath, OutObjInfo.Materials);
		}
		else if (Prefix == "usemtl") // 사용할 머티리얼 지정 (다중 머티리얼의 시작점)
		{
			FString CurrentMaterialNameStr;
			Stream >> CurrentMaterialNameStr;

			// Materials를 돌면서 Material의 Name이 현재 읽은 값과 같은 FObjMaterial찾기
			auto It = std::find_if(OutObjInfo.Materials.begin(), OutObjInfo.MaterialGroups.end(),
				[&](const FObjMaterialInfo& Info) {
					return Info.Name == CurrentMaterialNameStr;
				});
			int32 MatIndex = -1;
			if (It != OutObjInfo.Materials.end())
			{
				MatIndex = std::distance(OutObjInfo.Materials.begin(), It);
			}
			// 인덱스 찾은 상태
			FObjInfo::FMaterialGroup NewGroup;
			NewGroup.MaterialIndex = MatIndex;
			NewGroup.FirstFaceIndex = FaceCount;
			OutObjInfo.MaterialGroups.Add(NewGroup);
		}
		else if (Prefix == "f") // 면 정보
		{
			FString FaceData;
			// 하나의 'f'라인에는 삼각형(3개) 등 여러개의 꼭짓점 정보가 올 수 있음
			// "f 1/1/1 2/2/2 3/3/3"에서 "1/1/1", "2/2/2", "3/3/3"을 하나씩 읽어 처리하는 루프
			while (Stream >> FaceData)
			{
				// 슬래시 위치 찾기
				// FaceData("v/vt/vn") 문자열에서 각 인덱스를 구분하는 '/'의 위치를 찾는다.
				size_t Pos = FaceData.find('/');			// 첫번째 '/' 위치
				size_t Normal = FaceData.find('/', Pos + 1);// 첫번째 '/' 다음부터 두번째 '/'위치

				uint32 PosIndex = 0;
				uint32 UVIndex = 0;
				uint32 NormalIndex = 0;

				// 문자열 파싱하여 인덱스 추출
				// 위치(v) 인덱스는 항상 존재하므로 먼저 파싱
				// substr(시작위치, 길이)를 이용해 문자열을 자르고 정수 변환
				PosIndex = std::stoi(FaceData.substr(0, Pos));

				// '/'의 존재 여부와 위치를 통해 3가지 주요 형식 구분
				if (Pos != FString::npos && Normal != FString::npos && Normal > Pos + 1)
				{
					// 형식: v/vt/vn
					// 첫번째 '/'와 두번째 '/'가 모두 존재하고, 서로 붙어있지 않음 (v//vn 아님)
					UVIndex = std::stoi(FaceData.substr(Pos + 1, Normal - Pos - 1));
					NormalIndex = std::stoi(FaceData.substr(Normal + 1));
				}
				else if (Pos != FString::npos && Normal == FString::npos)
				{
					// 형식:   
				}


			}
		}
	}
}
bool FObjImporter::ParseMtlFile(const path& FilePath, TArray<FObjMaterialInfo>& OutMaterials)
{
	std::ifstream File(FilePath);
	if (!File.is_open())
	{
		UE_LOG("Failed to open file: %s", FilePath.c_str());
		return false;
	}
	FObjMaterialInfo CurrentMaterial;
	FString Line;
	while (std::getline(File, Line))
	{
		std::stringstream Stream(Line);
		std::string Prefix;
		Stream >> Prefix;

		if (Prefix == "newmtl") // 새 머티리얼 정의 시작
		{
			// newmtl을 만나면 이전 머티리얼 저장 (중복 체크)
			if (!CurrentMaterial.Name.empty())
			{
				auto It = std::find_if(OutMaterials.begin(), OutMaterials.end(),
					[&](const FObjMaterialInfo& Info) {
						return Info.Name == CurrentMaterial.Name;
					});

				if (It == OutMaterials.end()) // 없으면 추가
				{
					OutMaterials.Add(CurrentMaterial);
				}
			}
			// 새 머티리얼 객체를 초기화하고 이름을 저장
			CurrentMaterial = FObjMaterialInfo();
			Stream >> CurrentMaterial.Name; // 이름 저장
		}
		else if (Prefix == "Ka")
		{
			float R,G,B;
			Stream >> R >> G >> B;
			CurrentMaterial.AmbientColor = FVector(R, G, B);
		}
		else if (Prefix == "Kd")
		{
			float R, G, B;
			Stream >> R >> G >> B;
			CurrentMaterial.DiffuseColor = FVector(R, G, B);
		}
		else if (Prefix == "Ks")
		{
			float R, G, B;
			Stream >> R >> G >> B;
			CurrentMaterial.SpecularColor = FVector(R, G, B);
		}
		else if (Prefix == "Ns")
		{
			float Ns;
			Stream >> Ns;
			CurrentMaterial.SpecularExponent = Ns;
		}
		else if (Prefix == "map_Kd")
		{
			Stream >> CurrentMaterial.DiffuseTexturePathFileName;
		}
		else if (Prefix == "map_Ks")
		{
			Stream >> CurrentMaterial.SpecularTexturePathFileName;
		}
	}
	// 반복문을 나왔으면 마지막 라인까지 읽었다는 의미
	// newmtl을 만나지 못했으므로 마지막 머티리얼은 저장이 안됨
	// 여기서 처리해야 함
	if (!CurrentMaterial.Name.empty())
	{
		OutMaterials.Add(CurrentMaterial);
	}
	return true;
}
