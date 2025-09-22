#include "pch.h"
/*
 * @brief UObject에 대한 순회를 지원하는 오브젝트 반복자
 */
template<typename TObject>
class FObjectIterator
{
public:
	FObjectIterator()
	{
		CurrentIndex = 0;
		AdvanceToNextValidObject();
	}
	explicit operator bool() const
	{
		return CurrentObject != nullptr;
	}
	TObject& operator*() const
	{
		return *CurrentObject;
	}
	TObject* operator->() const
	{
		return CurrentObject;
	}
	// 전위 연산
	FObjectIterator& operator++() const
	{
		++CurrentIndex;
		AdvanceToNextValidObject();
		return *this;
	}
	// 후위 연산
	FObjectIterator operator++(int)
	{
		FObjectIterator Tmp = *this;
		++(*this);
		return Tmp;
	}
	bool operator==(const FObjectIterator& Other) const
	{
		return CurrentObject == Other.CurrentObject;
	}
	bool operator!=(const FObjectIterator& Other) const
	{
		return CurrentObject != Other.CurrentObject;
	}

private:
	int32 CurrentIndex;		// GObjects 배열의 현재 인덱스
	TObject* CurrentObject; // 현재 Object 
	
	void AdvanceToNextValidObject()
	{
		// GObjObjects
		// Obj->IsA<TObject>()
		CurrentObject = nullptr;
		while (CurrentIndex < GUObjectArray.size())
		{
			UObject* Obj = GUObjectArray[CurrentIndex];
			if(Obj && Obj->IsA)
		}
	}
};
