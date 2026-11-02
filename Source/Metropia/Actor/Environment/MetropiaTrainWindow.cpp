#include "MetropiaTrainWindow.h"

#include "MetropiaTrainGlassPattern.h"
#include "Components/ArrowComponent.h"
#include "Components/BoxComponent.h"
#include "Components/SceneComponent.h"
#include "Engine/World.h"
#include "Materials/MaterialInterface.h"
#include "Math/RandomStream.h"
#include "ProceduralMeshComponent.h"
#include "Metropia/CollisionChannels.h"

namespace
{
	const TCHAR* const DefaultGlassMaterialPath = TEXT("/Game/Visual/Glass/MI_TrainGlass_Window.MI_TrainGlass_Window");

	struct FGlassMeshData
	{
		TArray<FVector> Vertices;
		TArray<int32> Triangles;
		TArray<FVector> Normals;
		TArray<FVector2D> UV0;
		TArray<FColor> Colors;
		TArray<FProcMeshTangent> Tangents;
		TArray<FVector> Hull;

		void Reset()
		{
			Vertices.Reset();
			Triangles.Reset();
			Normals.Reset();
			UV0.Reset();
			Colors.Reset();
			Tangents.Reset();
			Hull.Reset();
		}
	};

	// UE는 시계 방향이 앞면이므로, (B-A)x(C-A)가 원하는 법선과 같은 쪽을 보도록 감는 순서를 맞춘다.
	void AddTriangle(FGlassMeshData& Data, int32 A, int32 B, int32 C, const FVector& DesiredNormal)
	{
		const FVector Cross = FVector::CrossProduct(Data.Vertices[B] - Data.Vertices[A], Data.Vertices[C] - Data.Vertices[A]);
		if (FVector::DotProduct(Cross, DesiredNormal) >= 0.0)
		{
			Data.Triangles.Append({ A, B, C });
		}
		else
		{
			Data.Triangles.Append({ A, C, B });
		}
	}

	/**
	 * 볼록 다각형(창문 평면 좌표)을 두께만큼 압출한 조각 메시를 만든다.
	 * 메시는 Centroid를 원점으로 한 로컬 좌표이며 UV는 창문 전체 기준이다 (UVTile이 켜져 있으면 그 타일 기준).
	 * bReverseWinding이면 삼각형을 법선과 반대 방향으로 감는다 (열차 유리 메시와 같은 방식).
	 */
	void BuildExtrudedPiece(const MetropiaGlass::FCell& Cell, const FVector2D& WindowSize, float Thickness, const MetropiaGlass::FUVTile& UVTile, bool bTangents, bool bReverseWinding, FGlassMeshData& Data)
	{
		Data.Reset();

		// bReverseWinding이면 법선과 반대 방향으로 감는다 (바깥에서 보면 뒷면으로 처리된다)
		auto AddTri = [&](int32 A, int32 B, int32 C, const FVector& Normal)
		{
			AddTriangle(Data, A, B, C, bReverseWinding ? -Normal : Normal);
		};

		const int32 N = Cell.Poly.Num();
		const float HalfT = Thickness * 0.5f;
		const FVector2D HalfSize = WindowSize * 0.5;

		// 노멀 맵을 쓰는 머티리얼을 위한 탄젠트. 탄젠트(U 방향)와 바이탄젠트(V가 커지는 방향)가 UV 매핑과 맞아야 한다.
		// UE는 바이탄젠트 = (법선 x 탄젠트) * (flip ? -1 : 1) 로 계산한다.
		auto AddTangent = [&](const FVector& Normal)
		{
			if (!bTangents)
			{
				return;
			}
			const FVector T(0.0, UVTile.bFlipU ? -1.0 : 1.0, 0.0);
			const FVector BDir(0.0, 0.0, UVTile.bFlipV ? 1.0 : -1.0);
			const bool bFlip = FVector::DotProduct(FVector::CrossProduct(Normal, T), BDir) < 0.0;
			Data.Tangents.Add(FProcMeshTangent(T, bFlip));
		};

		auto MakeUV = [&](const FVector2D& P)
		{
			return UVTile.Map((P.X + HalfSize.X) / WindowSize.X, (HalfSize.Y - P.Y) / WindowSize.Y);
		};

		// 앞면(+X, 바깥) 링
		for (int32 i = 0; i < N; ++i)
		{
			const FVector2D L = Cell.Poly[i] - Cell.Centroid;
			Data.Vertices.Add(FVector(HalfT, L.X, L.Y));
			Data.Normals.Add(FVector::XAxisVector);
			AddTangent(FVector::XAxisVector);
			Data.UV0.Add(MakeUV(Cell.Poly[i]));
		}
		// 뒷면(-X, 안쪽) 링
		for (int32 i = 0; i < N; ++i)
		{
			const FVector2D L = Cell.Poly[i] - Cell.Centroid;
			Data.Vertices.Add(FVector(-HalfT, L.X, L.Y));
			Data.Normals.Add(-FVector::XAxisVector);
			AddTangent(-FVector::XAxisVector);
			Data.UV0.Add(MakeUV(Cell.Poly[i]));
		}
		Data.Hull = Data.Vertices;

		for (int32 i = 1; i + 1 < N; ++i)
		{
			AddTri(0, i, i + 1, FVector::XAxisVector);
			AddTri(N, N + i, N + i + 1, -FVector::XAxisVector);
		}

		// 옆면: 모서리마다 정점을 따로 둬서 면 법선을 유지한다
		for (int32 i = 0; i < N; ++i)
		{
			const int32 j = (i + 1) % N;
			const FVector2D Edge = Cell.Poly[j] - Cell.Poly[i];
			const FVector2D Out2D = FVector2D(Edge.Y, -Edge.X).GetSafeNormal();
			const FVector SideNormal(0.0, Out2D.X, Out2D.Y);

			const FVector FrontI = Data.Vertices[i];
			const FVector FrontJ = Data.Vertices[j];
			const FVector BackJ = Data.Vertices[N + j];
			const FVector BackI = Data.Vertices[N + i];

			const int32 Base = Data.Vertices.Num();
			Data.Vertices.Add(FrontI);
			Data.Vertices.Add(FrontJ);
			Data.Vertices.Add(BackJ);
			Data.Vertices.Add(BackI);
			for (int32 k = 0; k < 4; ++k)
			{
				Data.Normals.Add(SideNormal);
				if (bTangents)
				{
					Data.Tangents.Add(FProcMeshTangent(FVector(0.0, Edge.X, Edge.Y).GetSafeNormal(), false));
				}
			}
			Data.UV0.Add(MakeUV(Cell.Poly[i]));
			Data.UV0.Add(MakeUV(Cell.Poly[j]));
			Data.UV0.Add(MakeUV(Cell.Poly[j]));
			Data.UV0.Add(MakeUV(Cell.Poly[i]));

			AddTri(Base, Base + 1, Base + 2, SideNormal);
			AddTri(Base, Base + 2, Base + 3, SideNormal);
		}

		Data.Colors.Init(FColor::White, Data.Vertices.Num());
	}

	/** 창 액터의 GlassLook 속성에서 UV 타일 매핑을 만든다. */
	MetropiaGlass::FUVTile MakeUVTile(const AMetropiaTrainWindow& Window)
	{
		MetropiaGlass::FUVTile Tile;
		if (Window.bOverrideGlassUV && Window.GlassUVCmPerUnit > 1.0f)
		{
			Tile.bEnabled = true;
			Tile.Min = Window.GlassUVMin;
			Tile.Size = FVector2D(Window.WindowSize.X / Window.GlassUVCmPerUnit, Window.WindowSize.Y / Window.GlassUVCmPerUnit);
			Tile.bFlipU = Window.bFlipGlassU;
			Tile.bFlipV = Window.bFlipGlassV;
		}
		return Tile;
	}
}


AMetropiaTrainWindow::AMetropiaTrainWindow()
{
	PrimaryActorTick.bCanEverTick = true;
	PrimaryActorTick.bStartWithTickEnabled = false; // 파편이 있는 동안에만 켠다

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	// 화살표는 진행 방향(창문 안쪽, 로컬 -X)을 향한다. 게임에서는 보이지 않는다.
	EntryStartPoint = CreateDefaultSubobject<UArrowComponent>(TEXT("EntryStartPoint"));
	EntryStartPoint->SetupAttachment(Root);
	EntryStartPoint->SetRelativeLocationAndRotation(FVector(260.0, 0.0, 20.0), FRotator(0.0, 180.0, 0.0));
	EntryStartPoint->ArrowColor = FColor(255, 140, 0);
	EntryStartPoint->ArrowSize = 2.0f;

	EntryLandingPoint = CreateDefaultSubobject<UArrowComponent>(TEXT("EntryLandingPoint"));
	EntryLandingPoint->SetupAttachment(Root);
	EntryLandingPoint->SetRelativeLocationAndRotation(FVector(-160.0, 0.0, 0.0), FRotator(0.0, 180.0, 0.0));
	EntryLandingPoint->ArrowColor = FColor(60, 220, 90);
	EntryLandingPoint->ArrowSize = 2.0f;

	Pane = CreateDefaultSubobject<UProceduralMeshComponent>(TEXT("Pane"));
	Pane->SetupAttachment(Root);
	Pane->bUseAsyncCooking = false;
	Pane->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Pane->SetCastShadow(false);

	PaneCollision = CreateDefaultSubobject<UBoxComponent>(TEXT("PaneCollision"));
	PaneCollision->SetupAttachment(Root);
	PaneCollision->SetCollisionProfileName(TEXT("BlockAll"));
	PaneCollision->SetCanEverAffectNavigation(false);

	GlassMaterial = TSoftObjectPtr<UMaterialInterface>(FSoftObjectPath(DefaultGlassMaterialPath));

	// 파편이 카메라, 조준, 사격, 몬스터 같은 게임플레이에 영향을 주지 않도록 무시할 채널
	PieceIgnoredChannels = { ECC_Pawn, ECC_Camera, ECC_Visibility, ECC_ItemTrace, ECC_MapNode, ECC_MouseAim, ECC_Projectile, ECC_EnemyCharacter };
}

FVector AMetropiaTrainWindow::GetEntryStartWorld() const
{
	return EntryStartPoint->GetComponentLocation();
}

FVector AMetropiaTrainWindow::GetEntryLandingWorld() const
{
	return EntryLandingPoint->GetComponentLocation();
}

void AMetropiaTrainWindow::BeginPlay()
{
	Super::BeginPlay();

	LoadedGlassMaterial = GlassMaterial.LoadSynchronous();
	if (!LoadedGlassMaterial)
	{
		UE_LOG(LogTemp, Warning, TEXT("MetropiaTrainWindow(%s): GlassMaterial is not set or failed to load."), *GetName());
	}

	// 깨지기 전 유리: 한 장의 판
	MetropiaGlass::FCell Whole;
	const FVector2D Half = WindowSize * 0.5;
	Whole.Poly = { FVector2D(-Half.X, -Half.Y), FVector2D(Half.X, -Half.Y), FVector2D(Half.X, Half.Y), FVector2D(-Half.X, Half.Y) };

	FGlassMeshData Data;
	BuildExtrudedPiece(Whole, WindowSize, GlassThickness, MakeUVTile(*this), bGlassTangents, bReverseWinding, Data);
	Pane->CreateMeshSection(0, Data.Vertices, Data.Triangles, Data.Normals, Data.UV0, Data.Colors, Data.Tangents, false);
	Pane->SetMaterial(0, LoadedGlassMaterial);

	PaneCollision->SetBoxExtent(FVector(GlassThickness * 0.5f, Half.X, Half.Y));

	bPaneVisible = !bStartWithPaneHidden;
	ApplyPaneVisibility();
}

void AMetropiaTrainWindow::ApplyPaneVisibility()
{
	Pane->SetVisibility(bPaneVisible);
	PaneCollision->SetCollisionEnabled((bPaneVisible && bPaneBlocksCollision) ? ECollisionEnabled::QueryAndPhysics : ECollisionEnabled::NoCollision);
}

void AMetropiaTrainWindow::SetIntactPaneVisible(bool bVisible)
{
	if (bBroken)
	{
		return;
	}
	bPaneVisible = bVisible;
	ApplyPaneVisibility();
}

UProceduralMeshComponent* AMetropiaTrainWindow::AcquirePiece(int32 PoolIndex)
{
	if (PiecePool.IsValidIndex(PoolIndex))
	{
		UProceduralMeshComponent* Existing = PiecePool[PoolIndex];
		Existing->DetachFromComponent(FDetachmentTransformRules::KeepWorldTransform); // 테두리 잔여 조각으로 쓰였다면 창문에서 떼어 낸다
		Existing->SetWorldScale3D(FVector::OneVector);
		return Existing;
	}

	UProceduralMeshComponent* Piece = NewObject<UProceduralMeshComponent>(this, NAME_None, RF_Transient);
	Piece->SetMobility(EComponentMobility::Movable);
	Piece->bUseAsyncCooking = false;
	Piece->bUseComplexAsSimpleCollision = false;
	Piece->SetCastShadow(false);
	Piece->SetCanEverAffectNavigation(false);
	Piece->SetCollisionProfileName(TEXT("PhysicsActor"));
	for (const TEnumAsByte<ECollisionChannel>& Channel : PieceIgnoredChannels)
	{
		Piece->SetCollisionResponseToChannel(Channel, ECR_Ignore);
	}
	Piece->SetEnableGravity(true);
	Piece->RegisterComponent();

	PiecePool.Add(Piece);
	PieceStates.Add(EPieceState::Inactive);
	PieceStateStartTime.Add(0.0);
	return Piece;
}

void AMetropiaTrainWindow::DeactivatePiece(int32 PoolIndex)
{
	UProceduralMeshComponent* Piece = PiecePool[PoolIndex];
	Piece->SetSimulatePhysics(false);
	Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Piece->SetVisibility(false);
	PieceStates[PoolIndex] = EPieceState::Inactive;
}

void AMetropiaTrainWindow::BreakGlass(const FVector& WorldImpactPoint, const FVector& WorldImpactDir, float Strength)
{
	if (bBroken)
	{
		return;
	}
	bBroken = true;

	const FVector WorldDir = WorldImpactDir.GetSafeNormal();
	const FTransform WindowXf = GetActorTransform();
	const FVector LocalImpact = WindowXf.InverseTransformPosition(WorldImpactPoint);
	const FVector2D Half = WindowSize * 0.5;
	const FVector2D Impact2D(FMath::Clamp(LocalImpact.Y, -Half.X * 0.95, Half.X * 0.95), FMath::Clamp(LocalImpact.Z, -Half.Y * 0.95, Half.Y * 0.95));

	const int32 Seed = GetUniqueID() * 31 + FMath::RandRange(0, 100000);
	FRandomStream Rand(Seed);

	TArray<FVector2D> Sites;
	TArray<MetropiaGlass::FCell> Cells;
	MetropiaGlass::GenerateRadialSites(Half, Impact2D, TargetPieceCount, Seed, Sites);
	MetropiaGlass::BuildVoronoiCells(Half, Sites, Cells);

	// 깨지기 전 판 숨김
	bPaneVisible = false;
	ApplyPaneVisibility();

	const FVector LocalDirInward = WindowXf.InverseTransformVectorNoScale(WorldDir);
	const double MaxDist = FVector2D::Distance(FVector2D::ZeroVector, Half) * 2.0;
	const double Now = GetWorld()->GetTimeSeconds();

	// 테두리에 닿은 조각 중 일부를 떨어뜨리지 않고 프레임에 남긴다. 구멍 중앙(충돌 지점 근처)과 너무 큰 조각은 남기지 않는다.
	const double WindowArea = WindowSize.X * WindowSize.Y;
	auto ShouldKeepAsRemnant = [&](const MetropiaGlass::FCell& Cell) -> bool
	{
		if (EdgeRemnantChance <= 0.0f || Cell.Area > WindowArea * RemnantMaxAreaRatio)
		{
			return false;
		}
		if (FVector2D::Distance(Cell.Centroid, Impact2D) <= RemnantImpactClearRadius)
		{
			return false;
		}
		bool bTouchesEdge = false;
		for (const FVector2D& P : Cell.Poly)
		{
			if (FMath::Abs(P.X) >= Half.X - 0.05 || FMath::Abs(P.Y) >= Half.Y - 0.05)
			{
				bTouchesEdge = true;
				break;
			}
		}
		return bTouchesEdge && Rand.FRand() < EdgeRemnantChance;
	};

	const MetropiaGlass::FUVTile UVTile = MakeUVTile(*this);
	FGlassMeshData Data;
	for (int32 i = 0; i < Cells.Num(); ++i)
	{
		const MetropiaGlass::FCell& Cell = Cells[i];
		UProceduralMeshComponent* Piece = AcquirePiece(i);

		BuildExtrudedPiece(Cell, WindowSize, GlassThickness, UVTile, bGlassTangents, bReverseWinding, Data);

		Piece->ClearAllMeshSections();
		Piece->ClearCollisionConvexMeshes();
		Piece->CreateMeshSection(0, Data.Vertices, Data.Triangles, Data.Normals, Data.UV0, Data.Colors, Data.Tangents, false);
		Piece->SetMaterial(0, LoadedGlassMaterial);

		const FVector PieceLocal(0.0, Cell.Centroid.X, Cell.Centroid.Y);

		if (ShouldKeepAsRemnant(Cell))
		{
			// 제자리에 남는 조각: 약간 기울여 깨진 느낌을 준다. 충돌과 물리가 없는 장식이라 콜리전 생성도 건너뛴다.
			const float Tilt = RemnantTiltDegrees;
			const FQuat TiltRotation(FRotator(Rand.FRandRange(-Tilt, Tilt), 0.0, Rand.FRandRange(-Tilt, Tilt)));
			Piece->SetWorldTransform(FTransform(WindowXf.GetRotation() * TiltRotation, WindowXf.TransformPosition(PieceLocal)));
			Piece->SetVisibility(true);
			Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
			Piece->SetSimulatePhysics(false);
			Piece->AttachToComponent(Root, FAttachmentTransformRules::KeepWorldTransform); // 열차와 함께 움직인다
			PieceStates[i] = EPieceState::Remnant;
			++RemnantCount;
			continue;
		}

		Piece->AddCollisionConvexMesh(Data.Hull);
		Piece->SetWorldTransform(FTransform(WindowXf.GetRotation(), WindowXf.TransformPosition(PieceLocal)));
		Piece->SetVisibility(true);
		Piece->SetCollisionEnabled(ECollisionEnabled::QueryAndPhysics);
		Piece->SetSimulatePhysics(true);

		// 충돌 지점에서 가까울수록 강하게, 면 방향으로 퍼지도록 속도를 준다
		const FVector2D FromImpact = Cell.Centroid - Impact2D;
		const double Dist = FromImpact.Size();
		const double Falloff = FMath::Lerp(1.0, 0.25, FMath::Clamp(Dist / MaxDist, 0.0, 1.0));
		const FVector2D Radial2D = FromImpact.GetSafeNormal();
		const FVector LocalVel =
			LocalDirInward * (300.0 * Strength * Falloff * Rand.FRandRange(0.7f, 1.3f)) +
			FVector(0.0, Radial2D.X, Radial2D.Y) * (120.0 * Strength * Falloff);

		Piece->SetPhysicsLinearVelocity(WindowXf.TransformVectorNoScale(LocalVel));
		Piece->SetPhysicsAngularVelocityInDegrees(Rand.GetUnitVector() * (240.0 * Falloff));

		PieceStates[i] = EPieceState::Simulating;
		PieceStateStartTime[i] = Now;
	}

	LivePieceCount = Cells.Num() - RemnantCount;
	if (PieceLifetime > 0.0f)
	{
		SetActorTickEnabled(true);
	}
}

void AMetropiaTrainWindow::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	const double Now = GetWorld()->GetTimeSeconds();
	int32 Live = 0;

	for (int32 i = 0; i < PiecePool.Num(); ++i)
	{
		if (PieceStates[i] == EPieceState::Simulating)
		{
			if (PieceLifetime > 0.0f && Now - PieceStateStartTime[i] >= PieceLifetime)
			{
				if (FadeDuration <= 0.0f)
				{
					DeactivatePiece(i);
					continue;
				}

				// 물리를 멈추고 제자리에서 작아지게 한다 (시뮬레이션 중인 바디의 스케일을 바꾸면 물리 상태가 다시 만들어지기 때문)
				UProceduralMeshComponent* Piece = PiecePool[i];
				Piece->SetSimulatePhysics(false);
				Piece->SetCollisionEnabled(ECollisionEnabled::NoCollision);
				PieceStates[i] = EPieceState::Fading;
				PieceStateStartTime[i] = Now;
			}
		}
		else if (PieceStates[i] == EPieceState::Fading)
		{
			const double T = (Now - PieceStateStartTime[i]) / FadeDuration;
			if (T >= 1.0)
			{
				DeactivatePiece(i);
				continue;
			}
			const double Scale = 1.0 - FMath::SmoothStep(0.0, 1.0, T);
			PiecePool[i]->SetWorldScale3D(FVector(Scale));
		}

		if (PieceStates[i] == EPieceState::Simulating || PieceStates[i] == EPieceState::Fading)
		{
			++Live;
		}
	}

	LivePieceCount = Live;
	if (Live == 0)
	{
		SetActorTickEnabled(false);
	}
}

void AMetropiaTrainWindow::ClearPiecesImmediately()
{
	for (int32 i = 0; i < PiecePool.Num(); ++i)
	{
		// 테두리에 남은 잔여 조각은 수명이 없으므로 여기서 지우지 않는다.
		if (PieceStates[i] == EPieceState::Simulating || PieceStates[i] == EPieceState::Fading)
		{
			DeactivatePiece(i);
		}
	}
	LivePieceCount = 0;
	SetActorTickEnabled(false);
}
