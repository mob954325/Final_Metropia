#include "MetropiaTrainGlassPattern.h"
#include "Math/RandomStream.h"

namespace MetropiaGlass
{
	void GenerateRadialSites(const FVector2D& HalfSize, const FVector2D& Center, int32 Count, int32 Seed, TArray<FVector2D>& OutSites)
	{
		OutSites.Reset();
		if (Count <= 0)
		{
			return;
		}

		FRandomStream Rand(Seed);

		const double Area = 4.0 * HalfSize.X * HalfSize.Y;
		const double MinSep = 0.25 * FMath::Sqrt(Area / Count);
		const double MinSepSq = MinSep * MinSep;

		// 중심에서 가장 먼 모서리까지의 거리
		double MaxR = 0.0;
		for (int32 Sx = -1; Sx <= 1; Sx += 2)
		{
			for (int32 Sy = -1; Sy <= 1; Sy += 2)
			{
				MaxR = FMath::Max(MaxR, FVector2D::Distance(Center, FVector2D(Sx * HalfSize.X, Sy * HalfSize.Y)));
			}
		}

		OutSites.Add(Center);

		const int32 MaxAttempts = Count * 60;
		for (int32 Attempt = 0; Attempt < MaxAttempts && OutSites.Num() < Count; ++Attempt)
		{
			const double R = MaxR * FMath::Pow(Rand.FRand(), 1.6);
			const double Theta = Rand.FRand() * UE_DOUBLE_TWO_PI;
			const FVector2D P = Center + FVector2D(FMath::Cos(Theta), FMath::Sin(Theta)) * R;

			if (FMath::Abs(P.X) >= HalfSize.X || FMath::Abs(P.Y) >= HalfSize.Y)
			{
				continue;
			}

			bool bTooClose = false;
			for (const FVector2D& Existing : OutSites)
			{
				if (FVector2D::DistSquared(Existing, P) < MinSepSq)
				{
					bTooClose = true;
					break;
				}
			}
			if (!bTooClose)
			{
				OutSites.Add(P);
			}
		}
	}

	// N * p <= D 를 만족하는 쪽을 남긴다 (Sutherland-Hodgman, 볼록 다각형 전용)
	static void ClipHalfPlane(const TArray<FVector2D>& In, const FVector2D& N, double D, TArray<FVector2D>& Out)
	{
		Out.Reset();
		const int32 Num = In.Num();
		for (int32 i = 0; i < Num; ++i)
		{
			const FVector2D& A = In[i];
			const FVector2D& B = In[(i + 1) % Num];
			const double Da = FVector2D::DotProduct(N, A) - D;
			const double Db = FVector2D::DotProduct(N, B) - D;
			const bool bAIn = Da <= 0.0;
			const bool bBIn = Db <= 0.0;

			if (bAIn)
			{
				Out.Add(A);
			}
			if (bAIn != bBIn)
			{
				const double T = Da / (Da - Db);
				Out.Add(A + (B - A) * T);
			}
		}
	}

	static double MaxDistSqFrom(const TArray<FVector2D>& Poly, const FVector2D& P)
	{
		double Max = 0.0;
		for (const FVector2D& V : Poly)
		{
			Max = FMath::Max(Max, FVector2D::DistSquared(V, P));
		}
		return Max;
	}

	void BuildVoronoiCells(const FVector2D& HalfSize, const TArray<FVector2D>& Sites, TArray<FCell>& OutCells)
	{
		OutCells.Reset();
		OutCells.Reserve(Sites.Num());

		TArray<FVector2D> Poly;
		TArray<FVector2D> Clipped;
		TArray<TPair<double, int32>> Order;

		for (int32 i = 0; i < Sites.Num(); ++i)
		{
			const FVector2D& Si = Sites[i];

			Poly.Reset();
			Poly.Add(FVector2D(-HalfSize.X, -HalfSize.Y));
			Poly.Add(FVector2D(HalfSize.X, -HalfSize.Y));
			Poly.Add(FVector2D(HalfSize.X, HalfSize.Y));
			Poly.Add(FVector2D(-HalfSize.X, HalfSize.Y));

			Order.Reset();
			for (int32 j = 0; j < Sites.Num(); ++j)
			{
				if (j != i)
				{
					Order.Emplace(FVector2D::DistSquared(Si, Sites[j]), j);
				}
			}
			Order.Sort([](const TPair<double, int32>& A, const TPair<double, int32>& B) { return A.Key < B.Key; });

			double MaxR2 = MaxDistSqFrom(Poly, Si);
			for (const TPair<double, int32>& O : Order)
			{
				// 다음 이웃이 셀의 최대 반경의 2배보다 멀면 더 이상 셀에 영향이 없다
				if (O.Key > 4.0 * MaxR2)
				{
					break;
				}

				const FVector2D& Sj = Sites[O.Value];
				const double Dist = FMath::Sqrt(O.Key);
				const FVector2D N = (Sj - Si) / Dist;
				const double D = FVector2D::DotProduct(N, (Si + Sj) * 0.5);

				ClipHalfPlane(Poly, N, D, Clipped);
				Swap(Poly, Clipped);
				if (Poly.Num() < 3)
				{
					break;
				}
				MaxR2 = MaxDistSqFrom(Poly, Si);
			}

			if (Poly.Num() < 3)
			{
				continue;
			}

			// 면적과 무게중심
			double A2 = 0.0;
			FVector2D C = FVector2D::ZeroVector;
			for (int32 k = 0; k < Poly.Num(); ++k)
			{
				const FVector2D& P0 = Poly[k];
				const FVector2D& P1 = Poly[(k + 1) % Poly.Num()];
				const double Cross = P0.X * P1.Y - P1.X * P0.Y;
				A2 += Cross;
				C += (P0 + P1) * Cross;
			}
			if (A2 < UE_KINDA_SMALL_NUMBER)
			{
				continue;
			}

			FCell& Cell = OutCells.AddDefaulted_GetRef();
			Cell.Poly = Poly;
			Cell.Area = A2 * 0.5;
			Cell.Centroid = C / (3.0 * A2);
		}
	}
}
