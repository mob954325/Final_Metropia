#include "MetropiaSoundManifestImporter.h"

#if WITH_EDITOR

#include "Dom/JsonObject.h"
#include "Dom/JsonValue.h"
#include "Serialization/Csv/CsvParser.h"
#include "Serialization/JsonReader.h"
#include "Serialization/JsonSerializer.h"

namespace
{
	// 한 행에서 뽑아낸 원시 값. CSV와 JSON이 공유하는 중간 표현이다.
	struct FManifestRow
	{
		FString Id;
		FString Category;
		FString Volume;
		FString Pitch;
	};

	// id를 검증하고 SeenIds에 등록한다. 다른 필드가 잘못되어 이 행이 결국 버려지더라도,
	// 이 id는 "이미 나온 id"로 취급되어야 한다 — 그래야 뒤에 같은 id가 다시 나오면 중복으로 잡힌다.
	bool ValidateAndRegisterId(const FManifestRow& Row, int32 DisplayRowNumber, TSet<FName>& SeenIds, FName& OutId, FString& OutError)
	{
		const FString TrimmedId = Row.Id.TrimStartAndEnd();
		if (TrimmedId.IsEmpty())
		{
			OutError = FString::Printf(TEXT("%d행: id가 비어 있습니다."), DisplayRowNumber);
			return false;
		}

		OutId = FName(*TrimmedId);
		if (SeenIds.Contains(OutId))
		{
			OutError = FString::Printf(TEXT("%d행: id '%s'가 파일 안에서 중복됩니다."), DisplayRowNumber, *TrimmedId);
			return false;
		}

		SeenIds.Add(OutId);
		return true;
	}

	// 행 하나를 엔트리로 변환한다. 실패하면 OutError를 채우고 false를 돌려준다.
	bool BuildEntry(const FManifestRow& Row, FName Id, int32 DisplayRowNumber, FMetropiaSoundEntry& OutEntry, FString& OutError)
	{
		const FString IdString = Id.ToString();

		EMetropiaSoundCategory Category = EMetropiaSoundCategory::SFX;
		const FString TrimmedCategory = Row.Category.TrimStartAndEnd();
		if (!TrimmedCategory.IsEmpty() && !FMetropiaSoundManifestImporter::TryParseCategory(TrimmedCategory, Category))
		{
			OutError = FString::Printf(TEXT("%d행(%s): 알 수 없는 category '%s'. BGM/SFX/UI/AMB/System 중 하나여야 합니다."),
				DisplayRowNumber, *IdString, *TrimmedCategory);
			return false;
		}

		float Volume = 1.0f;
		const FString TrimmedVolume = Row.Volume.TrimStartAndEnd();
		if (!TrimmedVolume.IsEmpty())
		{
			Volume = FCString::Atof(*TrimmedVolume);
			if (Volume < 0.0f)
			{
				OutError = FString::Printf(TEXT("%d행(%s): volume은 0 이상이어야 합니다 (입력값 %s)."),
					DisplayRowNumber, *IdString, *TrimmedVolume);
				return false;
			}
		}

		float Pitch = 1.0f;
		const FString TrimmedPitch = Row.Pitch.TrimStartAndEnd();
		if (!TrimmedPitch.IsEmpty())
		{
			Pitch = FCString::Atof(*TrimmedPitch);
			if (Pitch < 0.0f)
			{
				OutError = FString::Printf(TEXT("%d행(%s): pitch는 0 이상이어야 합니다 (입력값 %s)."),
					DisplayRowNumber, *IdString, *TrimmedPitch);
				return false;
			}
		}

		OutEntry = FMetropiaSoundEntry();
		OutEntry.SoundId = Id;
		OutEntry.Category = Category;
		OutEntry.VolumeMultiplier = Volume;
		OutEntry.PitchMultiplier = Pitch;
		// Sound는 의도적으로 비워 둔다.
		return true;
	}

	// 한 행을 파싱해 결과에 반영한다. id 중복 여부는 다른 필드의 오류와 무관하게 먼저 검사한다.
	void AppendRow(
		const FManifestRow& Row,
		int32 DisplayRowNumber,
		TSet<FName>& SeenIds,
		FMetropiaSoundManifestParseResult& Result)
	{
		FName Id;
		FString Error;
		if (!ValidateAndRegisterId(Row, DisplayRowNumber, SeenIds, Id, Error))
		{
			Result.Errors.Add(Error);
			return;
		}

		FMetropiaSoundEntry Entry;
		if (!BuildEntry(Row, Id, DisplayRowNumber, Entry, Error))
		{
			Result.Errors.Add(Error);
			return;
		}

		Result.Entries.Add(Entry);
	}

	FMetropiaSoundManifestParseResult ParseCsv(const FString& Text)
	{
		FMetropiaSoundManifestParseResult Result;

		FString Buffer = Text;
		const FCsvParser Parser(MoveTemp(Buffer));
		const FCsvParser::FRows& Rows = Parser.GetRows();

		if (Rows.Num() == 0)
		{
			Result.Errors.Add(TEXT("빈 파일입니다."));
			return Result;
		}

		TMap<FString, int32> ColumnIndex;
		for (int32 Column = 0; Column < Rows[0].Num(); ++Column)
		{
			ColumnIndex.Add(FString(Rows[0][Column]).TrimStartAndEnd().ToLower(), Column);
		}

		if (!ColumnIndex.Contains(TEXT("id")))
		{
			Result.Errors.Add(TEXT("헤더에 id 컬럼이 없습니다."));
			return Result;
		}

		auto GetCell = [&ColumnIndex](const TArray<const TCHAR*>& Row, const TCHAR* Name) -> FString
		{
			const int32* Found = ColumnIndex.Find(FString(Name));
			if (!Found || !Row.IsValidIndex(*Found))
			{
				return FString();
			}
			return FString(Row[*Found]);
		};

		TSet<FName> SeenIds;
		for (int32 RowIndex = 1; RowIndex < Rows.Num(); ++RowIndex)
		{
			const TArray<const TCHAR*>& Row = Rows[RowIndex];

			// 완전히 빈 줄은 조용히 건너뛴다.
			bool bAllEmpty = true;
			for (const TCHAR* Cell : Row)
			{
				if (FString(Cell).TrimStartAndEnd().Len() > 0)
				{
					bAllEmpty = false;
					break;
				}
			}
			if (bAllEmpty)
			{
				continue;
			}

			FManifestRow ManifestRow;
			ManifestRow.Id = GetCell(Row, TEXT("id"));
			ManifestRow.Category = GetCell(Row, TEXT("category"));
			ManifestRow.Volume = GetCell(Row, TEXT("volume"));
			ManifestRow.Pitch = GetCell(Row, TEXT("pitch"));

			// 사람이 보는 행 번호는 헤더 포함 1-based다.
			AppendRow(ManifestRow, RowIndex + 1, SeenIds, Result);
		}

		return Result;
	}

	FString GetJsonField(const TSharedPtr<FJsonObject>& Object, const TCHAR* Name)
	{
		FString StringValue;
		if (Object->TryGetStringField(Name, StringValue))
		{
			return StringValue;
		}

		double NumberValue = 0.0;
		if (Object->TryGetNumberField(Name, NumberValue))
		{
			return FString::SanitizeFloat(NumberValue);
		}

		return FString();
	}

	FMetropiaSoundManifestParseResult ParseJson(const FString& Text)
	{
		FMetropiaSoundManifestParseResult Result;

		TArray<TSharedPtr<FJsonValue>> JsonArray;
		const TSharedRef<TJsonReader<>> Reader = TJsonReaderFactory<>::Create(Text);
		if (!FJsonSerializer::Deserialize(Reader, JsonArray))
		{
			Result.Errors.Add(TEXT("JSON 파싱에 실패했습니다. 최상위가 배열인지 확인하세요."));
			return Result;
		}

		TSet<FName> SeenIds;
		for (int32 Index = 0; Index < JsonArray.Num(); ++Index)
		{
			const TSharedPtr<FJsonObject>* Object = nullptr;
			if (!JsonArray[Index].IsValid() || !JsonArray[Index]->TryGetObject(Object) || !Object || !Object->IsValid())
			{
				Result.Errors.Add(FString::Printf(TEXT("%d번째 항목이 객체가 아닙니다."), Index + 1));
				continue;
			}

			FManifestRow ManifestRow;
			ManifestRow.Id = GetJsonField(*Object, TEXT("id"));
			ManifestRow.Category = GetJsonField(*Object, TEXT("category"));
			ManifestRow.Volume = GetJsonField(*Object, TEXT("volume"));
			ManifestRow.Pitch = GetJsonField(*Object, TEXT("pitch"));

			AppendRow(ManifestRow, Index + 1, SeenIds, Result);
		}

		return Result;
	}
}

FMetropiaSoundManifestParseResult FMetropiaSoundManifestImporter::ParseManifest(
	const FString& Text, EMetropiaSoundManifestFormat Format)
{
	return Format == EMetropiaSoundManifestFormat::CSV ? ParseCsv(Text) : ParseJson(Text);
}

FString FMetropiaSoundManifestImporter::ResolveExpectedAssetName(FName SoundId)
{
	return SoundId.ToString();
}

bool FMetropiaSoundManifestImporter::TryParseCategory(const FString& Text, EMetropiaSoundCategory& OutCategory)
{
	const FString Normalized = Text.TrimStartAndEnd().ToUpper();

	if (Normalized == TEXT("BGM")) { OutCategory = EMetropiaSoundCategory::BGM; return true; }
	if (Normalized == TEXT("SFX")) { OutCategory = EMetropiaSoundCategory::SFX; return true; }
	if (Normalized == TEXT("UI")) { OutCategory = EMetropiaSoundCategory::UI; return true; }
	if (Normalized == TEXT("AMB")) { OutCategory = EMetropiaSoundCategory::AMB; return true; }
	if (Normalized == TEXT("SYSTEM")) { OutCategory = EMetropiaSoundCategory::System; return true; }

	return false;
}

#endif
