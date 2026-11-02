#pragma once

#include "CoreMinimal.h"

/**
 * 유리 파편 패턴 생성 유틸 (충돌 지점 중심 방사형 Voronoi).
 * 모든 좌표는 창문 로컬 평면 좌표 (X = 로컬 Y, Y = 로컬 Z), 원점은 창문 중심이다.
 */
namespace MetropiaGlass
{
	/**
	 * 열차 유리는 아틀라스 텍스처(T_M_sb_Window_D/N/ORM)의 판마다 다른 작은 타일을 쓴다.
	 *   t = (localY + 폭/2) / 폭,  s = (높이/2 - localZ) / 높이   (s = 0 이 위쪽)
	 *   u = bFlipU ? (Min.X + Size.X) - t * Size.X : Min.X + t * Size.X
	 *   v = bFlipV ? (Min.Y + Size.Y) - s * Size.Y : Min.Y + s * Size.Y
	 */
	struct FUVTile
	{
		bool bEnabled = false;
		FVector2D Min = FVector2D::ZeroVector;
		FVector2D Size = FVector2D(1.0, 1.0);
		bool bFlipU = false;
		bool bFlipV = false;

		FVector2D Map(double T, double S) const
		{
			if (!bEnabled)
			{
				return FVector2D(T, S); // 판 전체를 UV 0~1로
			}
			const double U = bFlipU ? (Min.X + Size.X) - T * Size.X : Min.X + T * Size.X;
			const double V = bFlipV ? (Min.Y + Size.Y) - S * Size.Y : Min.Y + S * Size.Y;
			return FVector2D(U, V);
		}
	};

	struct FCell
	{
		TArray<FVector2D> Poly; // 볼록 다각형, 반시계 방향
		FVector2D Centroid = FVector2D::ZeroVector;
		double Area = 0.0;
	};

	/**
	 * 충돌 지점(Center) 근처가 촘촘하고 멀수록 성긴 방사형 사이트를 생성한다.
	 * Count보다 적게 만들어질 수 있다 (최소 간격 거절 샘플링).
	 */
	METROPIA_API void GenerateRadialSites(const FVector2D& HalfSize, const FVector2D& Center, int32 Count, int32 Seed, TArray<FVector2D>& OutSites);

	/** 사각형(±HalfSize)을 사이트 기준으로 Voronoi 분할한다. */
	METROPIA_API void BuildVoronoiCells(const FVector2D& HalfSize, const TArray<FVector2D>& Sites, TArray<FCell>& OutCells);
}
