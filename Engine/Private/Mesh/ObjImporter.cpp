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
	FString CurrentMaterialName;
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
					// 형식: v/vt/vn (예: "10/5/12")
					// 첫번째 '/'와 두번째 '/'가 모두 존재하고, 서로 붙어있지 않음 (v//vn 아님)
					UVIndex = std::stoi(FaceData.substr(Pos + 1, Normal - Pos - 1));
					NormalIndex = std::stoi(FaceData.substr(Normal + 1));
				}
				else if (Pos != std::string::npos && Normal == std::string::npos)
				{
					// 형식: "v/vt" (예: "10/5")
					// 첫 번째 '/'는 있지만, 두 번째 '/'는 없음q
					UVIndex = std::stoi(FaceData.substr(Pos + 1));
				}
				else if (Pos != std::string::npos && Normal != std::string::npos && Normal == Pos + 1)
				{
					// 형식: "v//vn" (예: "10//12")
					// 두 '/'가 연달아 붙어있음. UV 정보가 생략된 경우
					NormalIndex = std::stoi(FaceData.substr(Normal + 1));
					UVIndex = 0; // UV 인덱스는 없으므로 0으로 설정
				}

				// .obj 파일의 인덱스는 1부터 시작하지만, c++ 배열은 0부터 시작
				// 따라서 파일에서 읽은 인덱스에 1을 빼서 0-based index화
				if (PosIndex == 0)
				{
					// 1-based 인덱스에서 0은 유효하지 않은 값이므로 에러 처리 후 건너뜁니다.
					UE_LOG("Error: Invalid PosIndex 0 found. Skipping.");
					continue;
				}

				// 파싱된 인덱스를 각 배열에 저장
				OutObjInfo.PositionIndices.Add(PosIndex - 1);

				// UV나 Normal 인덱스가 0이라는 것은 (파싱 과정에서 초기값 0이거나, v//vn 형식)
				// 해당 데이터가 없다는 의미. Add(0-1) 같은 음수 인덱싱을 방지하기 위해
				// 0보다 클 때만 1을 빼주고, 아니면 그냥 0을 저장하여 안전하게 처리
				OutObjInfo.UVIndices.Add(UVIndex > 0 ? UVIndex - 1 : 0);
				OutObjInfo.NormalIndices.Add(NormalIndex > 0 ? NormalIndex - 1 : 0);

			}
			// 이 'f' 라인의 모든 꼭짓점 처리가 끝나면, 전체 면 개수를 1증가시킴
			// 이 'FaceCount'는 'usemtl'이 호출될 때 현재 머티리얼 그룹이 몇번째 면부터 시작하는지
			// 기록하는 데 매우 중요한 값
			FaceCount++;
		}
	}
	return true;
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
	bool bFirstMaterial = true;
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
void FObjImporter::ConvertObjToStaticMesh(const FObjInfo& ObjInfo, FStaticMesh& OutStaticMesh)
{
	// 이미 처리한 정점을 추적하기 위한 맵입니다.
	// Key: "위치인덱스_UV인덱스_법선인덱스" 형태의 고유한 문자열 (예: "10_5_12")
	// Value: 최종적으로 만들어질 OutStaticMesh.Vertices 배열의 인덱스
	std::unordered_map<FString, uint32> VertexMap;

	// 모든 면의 모든 꼭짓점을 순회합니다. 모델에 100개의 삼각형이 있다면,
	// 이 루프는 300번 실행됩니다 (100개 면 * 면당 3개 꼭짓점).
	for (size_t Idx = 0; Idx < ObjInfo.PositionIndices.size(); ++Idx)
	{
		uint32 PosIndex = ObjInfo.PositionIndices[Idx];
		uint32 UVIndex = ObjInfo.UVIndices[Idx];
		uint32 NormalIndex = ObjInfo.NormalIndices[Idx];

		FString VertexKey = std::format("{}_{}_{}", PosIndex, UVIndex, NormalIndex);
		 
		uint32 VertexIndex;
		auto It = VertexMap.find(VertexKey);

		if (It != VertexMap.end())
		{
			// Already Vertex Exists
			VertexIndex = It->second;
		}
		else
		{
			FNormalVertex Vertex;
			//Vertex.Pos = ObjInfo.Positions[PosIndex];
			Vertex.Pos = { ObjInfo.Positions[PosIndex].X,-ObjInfo.Positions[PosIndex].Y,ObjInfo.Positions[PosIndex].Z };

			if (UVIndex < ObjInfo.UVs.size()) {
				Vertex.Tex = { ObjInfo.UVs[UVIndex].X, 1.0f - ObjInfo.UVs[UVIndex].Y };
			}
			else { Vertex.Tex = FVector2(0.0f, 0.0f); }

			if (NormalIndex < ObjInfo.Normals.size()) { Vertex.Normal = PositionToUEBasis(ObjInfo.Normals[NormalIndex]); }
			else { Vertex.Normal = FVector(0.0f, 0.0f, 1.0f); }

			Vertex.Color = { static_cast<float>(rand()) / RAND_MAX ,
				static_cast<float>(rand()) / RAND_MAX ,
				static_cast<float>(rand()) / RAND_MAX ,
				1.0f };
			VertexIndex = OutStaticMesh.Vertices.size();
			OutStaticMesh.Vertices.Add(Vertex);
			VertexMap[VertexKey] = VertexIndex;
		}

		// 실제 의미있는 인덱스 추가
		OutStaticMesh.Indices.Add(VertexIndex);
	}

	// Material Section 처리 (기존과 동일하지만 주석 추가)
	for (int32 Idx = 0; Idx < ObjInfo.MaterialGroups.Num(); ++Idx)
	{
		const auto& Group = ObjInfo.MaterialGroups[Idx];
		FMeshSection NewSection;
		NewSection.MaterialIndex = Group.MaterialIndex;

		// 하나의 면은 3개의 꼭짓점을 가지므로, 최종 버퍼 인덱스는 FaceIndex * 3
		NewSection.StartIndex = Group.FirstFaceIndex * 3; // 1개 면 = 3개 인덱스

		if (Idx + 1 < ObjInfo.MaterialGroups.Num())
		{
			// 다음 그룹이 있다면, 우리 섹션의 크기는
			// 다음 그룹의 시작 위치와 우리 그룹 시작 위치 차이
			// 다음 그룹까지의 면 개수 * 3
			NewSection.IndexCount = (ObjInfo.MaterialGroups[Idx + 1].FirstFaceIndex - Group.FirstFaceIndex) * 3;
		}
		else
		{
			// 이 그룹이 마지막 그룹이면, 자신의 시작 위치부터 버퍼의 맨끝까지 범위
			// 마지막 그룹 - 끝까지의 면 개수 * 3
			uint32 TotalFaces = ObjInfo.PositionIndices.size() / 3;
			NewSection.IndexCount = (TotalFaces - Group.FirstFaceIndex) * 3;
		}

		OutStaticMesh.Sections.Add(NewSection);
	}

	// Material 정보 복사 (기존과 동일)
	for (const FObjMaterialInfo& ObjMat : ObjInfo.Materials)
	{
		FStaticMaterial StaticMat;
		StaticMat.Name = ObjMat.Name;
		StaticMat.AmbientColor = ObjMat.AmbientColor;
		StaticMat.DiffuseColor = ObjMat.DiffuseColor;
		StaticMat.SpecularColor = ObjMat.SpecularColor;
		StaticMat.SpecularExponent = ObjMat.SpecularExponent;
		StaticMat.Alpha = ObjMat.Alpha;
		StaticMat.SpecularPath = ObjMat.SpecularTexturePathFileName;
		StaticMat.DiffusePath = ObjMat.DiffuseTexturePathFileName;

		if (!ObjMat.DiffuseTexturePathFileName.empty())
		{
			StaticMat.DiffusePath = ObjMat.DiffuseTexturePathFileName;
			StaticMat.bUseTexture = true;
		}
		//StaticMat.bUseTexture =
		//  
		//if (!ObjMat.DiffuseTexturePath.empty())
		//{
		//	//StaticMat.DiffuseSRV = UResourceManager::GetInstance().GetTexture(ObjMat.DiffuseTexturePath);
		//}
		//if (!ObjMat.NormalTexturePath.empty())
		//{
		//	//StaticMat.NormalSRV = UResourceManager::GetInstance().GetTexture(ObjMat.NormalTexturePath);
		//}

		OutStaticMesh.Materials.Add(StaticMat);
	}

	// If no material groups were defined in the OBJ (no 'usemtl'),
	// create a single default section covering the whole index range
	if (OutStaticMesh.Sections.IsEmpty() && !OutStaticMesh.Indices.IsEmpty())
	{
		FMeshSection DefaultSection;
		DefaultSection.StartIndex = 0;
		DefaultSection.IndexCount = static_cast<uint32>(OutStaticMesh.Indices.size());
		DefaultSection.MaterialIndex = -1; // no material -> render with vertex color
		OutStaticMesh.Sections.Add(DefaultSection);
	}

	UE_LOG("Vertex optimization: %d indices -> %d unique vertices", ObjInfo.PositionIndices.size(), OutStaticMesh.Vertices.size());
}
