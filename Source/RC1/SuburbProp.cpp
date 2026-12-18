#include "SuburbProp.h"

#include "Components/StaticMeshComponent.h"
#include "Components/PointLightComponent.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Engine/StaticMesh.h"

namespace
{
	const FLinearColor Bark(0.28f, 0.18f, 0.1f);
	const FLinearColor White(0.9f, 0.9f, 0.88f);
	const FLinearColor Asphalt(0.08f, 0.08f, 0.09f);
	const FLinearColor Concrete(0.55f, 0.54f, 0.52f);
	const FLinearColor DarkMetal(0.12f, 0.12f, 0.13f);
	const FLinearColor Wood(0.45f, 0.3f, 0.16f);
	const FLinearColor LaneColor(0.9f, 0.75f, 0.1f);
}

void ASuburbProp::BuildParts()
{
	FRandomStream R(Seed);
	auto Leaf = [&R]() { return FLinearColor(R.FRandRange(0.1f, 0.2f), R.FRandRange(0.3f, 0.45f), R.FRandRange(0.06f, 0.12f)); };
	auto Surface = [this](UStaticMeshComponent* Part) { if (Part && SurfaceMaterial) Part->SetMaterial(0, SurfaceMaterial); };
	const TCHAR* BushPath = TEXT("/Game/StarterContent/Props/SM_Bush.SM_Bush");
	UStaticMesh* BushMesh = FindObject<UStaticMesh>(nullptr, BushPath);
	if (!BushMesh) BushMesh = LoadObject<UStaticMesh>(nullptr, BushPath, nullptr, LOAD_NoWarn | LOAD_Quiet);

	switch (Type)
	{
	case ESuburbPropType::Ground:
		Surface(Box(FVector(0, 0, -30.f), FVector(Size.X, Size.Y, 30.f), Color, true, false));
		break;

	case ESuburbPropType::Road:
	{
		Surface(Box(FVector(0, 0, -30.f), FVector(Size.X, Size.Y, 31.f), Asphalt, true, false));
		// Dashed center line along X. With a surface material it is the same material with its "Paint" turned on
		// (M_WorldTiled_MS), so the line looks like paint on the same asphalt. Its colour is the material's PaintColor.
		UMaterialInstanceDynamic* Paint = nullptr;
		if (SurfaceMaterial)
		{
			Paint = UMaterialInstanceDynamic::Create(SurfaceMaterial, this);
			Paint->SetScalarParameterValue(TEXT("Paint"), 1.f);
		}
		for (float X = -Size.X * 0.5f + 150.f; X < Size.X * 0.5f - 150.f; X += 600.f)
		{
			UStaticMeshComponent* Line = Box(FVector(X, 0, 1.f), FVector(300.f, 15.f, 0.5f), LaneColor, false, false);
			if (Line && Paint)
			{
				Line->SetMaterial(0, Paint);
			}
		}
		// Curbs.
		for (int32 S = -1; S <= 1; S += 2)
		{
			Box(FVector(0, S * (Size.Y * 0.5f - 10.f), 0.f), FVector(Size.X, 20.f, 15.f), Concrete, true, false);
		}
		break;
	}

	case ESuburbPropType::Sidewalk:
		Surface(Box(FVector(0, 0, -30.f), FVector(Size.X, Size.Y, 45.f), Concrete, true, false));
		for (float X = -Size.X * 0.5f + 150.f; X < Size.X * 0.5f; X += 150.f)
		{
			Box(FVector(X, 0, 15.f), FVector(2.f, Size.Y, 0.3f), Concrete * 0.8f, false, false);
		}
		break;

	case ESuburbPropType::Driveway:
		Surface(Box(FVector(0, 0, -30.f), FVector(Size.X, Size.Y, 31.f), Concrete * 0.92f, true, false));
		break;

	case ESuburbPropType::Path:
		Surface(Box(FVector(0, 0, -30.f), FVector(Size.X, Size.Y, 32.f), Color, true, false));
		break;

	case ESuburbPropType::Tree:
	{
		const float H = R.FRandRange(260.f, 380.f);
		Cyl(FVector::ZeroVector, 40.f, H, Bark, true, true);
		const int32 Blobs = R.RandRange(3, 5);
		for (int32 i = 0; i < Blobs; ++i)
		{
			const float S = R.FRandRange(200.f, 300.f);
			const FVector P(R.FRandRange(-90.f, 90.f), R.FRandRange(-90.f, 90.f), H + R.FRandRange(0.f, 150.f));
			// Leafy Starter Content bush clumps make the crown; plain blobs if Starter Content is missing.
			if (!MeshPart(BushMesh, P - FVector(0, 0, S * 0.45f), FRotator(0.f, R.FRandRange(0.f, 360.f), 0.f), FVector(S / 115.f, S / 115.f, S * 0.85f / 138.f), false, true))
			{
				Ball(P, FVector(S, S, S * 0.85f), Leaf(), false, true);
			}
		}
		break;
	}

	case ESuburbPropType::PineTree:
	{
		const float H = R.FRandRange(0.9f, 1.3f);
		Cyl(FVector::ZeroVector, 32.f, 120.f * H, Bark, true, true);
		if (BushMesh)
		{
			// Tiers of bush clumps narrowing to the top.
			const int32 Tiers = 5;
			for (int32 i = 0; i < Tiers; ++i)
			{
				const float T = float(i) / (Tiers - 1);
				const float Wd = FMath::Lerp(250.f, 70.f, T) * H;
				MeshPart(BushMesh, FVector(0, 0, (70.f + i * 78.f) * H), FRotator(0.f, R.FRandRange(0.f, 360.f), 0.f),
					FVector(Wd / 115.f, Wd / 115.f, 125.f * H / 138.f), false, true);
			}
			break;
		}
		const FLinearColor Needle(0.07f, 0.22f, 0.11f);
		Cone(FVector(0, 0, 90.f * H), 240.f * H, 220.f * H, Needle, false, true);
		Cone(FVector(0, 0, 210.f * H), 180.f * H, 190.f * H, Needle * 1.1f, false, true);
		Cone(FVector(0, 0, 320.f * H), 120.f * H, 160.f * H, Needle * 1.2f, false, true);
		break;
	}

	case ESuburbPropType::Bush:
	{
		const int32 Blobs = R.RandRange(2, 3);
		for (int32 i = 0; i < Blobs; ++i)
		{
			const float S = R.FRandRange(80.f, 130.f);
			const FVector P(R.FRandRange(-40.f, 40.f), R.FRandRange(-40.f, 40.f), 0.f);
			if (!MeshPart(BushMesh, P, FRotator(0.f, R.FRandRange(0.f, 360.f), 0.f), FVector(S / 115.f, S / 115.f, S * 0.8f / 138.f), i == 0, false))
			{
				Ball(P + FVector(0, 0, S * 0.35f), FVector(S, S, S * 0.8f), Leaf(), i == 0, false);
			}
		}
		break;
	}

	case ESuburbPropType::Hedge:
		if (BushMesh)
		{
			// Row of overlapping bush clumps; an invisible box keeps the hedge solid.
			if (UStaticMeshComponent* Block = Box(FVector::ZeroVector, FVector(Size.X, 70.f, 110.f), FLinearColor::Black, true, false))
			{
				Block->SetVisibility(false);
			}
			const int32 N = FMath::Max(1, FMath::CeilToInt(Size.X / 75.f));
			for (int32 i = 0; i < N; ++i)
			{
				const float X = -Size.X * 0.5f + (i + 0.5f) * Size.X / N;
				MeshPart(BushMesh, FVector(X, R.FRandRange(-6.f, 6.f), -5.f), FRotator(0.f, R.FRandRange(0.f, 360.f), 0.f),
					FVector(R.FRandRange(0.85f, 1.05f), 0.7f, R.FRandRange(0.8f, 0.95f)), false, true);
			}
			break;
		}
		Box(FVector::ZeroVector, FVector(Size.X, 70.f, 110.f), FLinearColor(0.12f, 0.32f, 0.1f), true, true);
		break;

	case ESuburbPropType::Fence:
	{
		// White picket fence along X. Raccoons can squeeze under the bottom gap.
		const int32 Posts = FMath::Max(2, FMath::RoundToInt(Size.X / 200.f) + 1);
		const float Step = Size.X / (Posts - 1);
		for (int32 i = 0; i < Posts; ++i)
		{
			Box(FVector(-Size.X * 0.5f + i * Step, 0, 0), FVector(10.f, 10.f, 120.f), Color, true, false);
		}
		Box(FVector(0, 0, 35.f), FVector(Size.X, 5.f, 8.f), Color, true, false);
		Box(FVector(0, 0, 95.f), FVector(Size.X, 5.f, 8.f), Color, true, false);
		for (float X = -Size.X * 0.5f + 10.f; X < Size.X * 0.5f - 5.f; X += 16.f)
		{
			Box(FVector(X, 3.f, 20.f), FVector(9.f, 2.f, 95.f), Color, true, false);
		}
		break;
	}

	case ESuburbPropType::LampPost:
		Box(FVector::ZeroVector, FVector(30.f, 30.f, 15.f), Concrete, true, false);
		Cyl(FVector(0, 0, 15.f), 12.f, 420.f, DarkMetal, true, true);
		Box(FVector(60.f, 0, 425.f), FVector(130.f, 8.f, 8.f), DarkMetal, false, false);
		if (UStaticMeshComponent* Head = Box(FVector(115.f, 0, 410.f), FVector(40.f, 26.f, 14.f), FLinearColor(1.f, 0.9f, 0.6f), false, false))
		{
			// Glowing lamp head, if Tools/night_lighting.py made the emissive material.
			const TCHAR* GlowPath = TEXT("/Game/Suburb/Materials/M_LampGlow.M_LampGlow");
			UMaterialInterface* Glow = FindObject<UMaterialInterface>(nullptr, GlowPath);
			if (!Glow) Glow = LoadObject<UMaterialInterface>(nullptr, GlowPath, nullptr, LOAD_NoWarn | LOAD_Quiet);
			if (Glow)
			{
				Head->SetMaterial(0, Glow);
			}
		}
		{
			UPointLightComponent* Light = NewObject<UPointLightComponent>(this, NAME_None, RF_Transactional);
			Light->CreationMethod = EComponentCreationMethod::UserConstructionScript;
			Light->SetMobility(EComponentMobility::Movable);
			Light->SetupAttachment(Root);
			Light->SetRelativeLocation(FVector(115.f, 0, 395.f));
			Light->SetIntensityUnits(ELightUnits::Candelas);
			Light->SetIntensity(60.f);
			Light->SetAttenuationRadius(1400.f);
			Light->SetLightColor(FLinearColor(1.f, 0.78f, 0.5f));
			Light->SetCastShadows(true);
			Light->RegisterComponent();
		}
		break;

	case ESuburbPropType::Mailbox:
		Box(FVector::ZeroVector, FVector(10.f, 10.f, 100.f), Wood, true, false);
		Box(FVector(0, 0, 100.f), FVector(48.f, 24.f, 24.f), Color, true, false);
		Box(FVector(10.f, 13.f, 112.f), FVector(4.f, 2.f, 22.f), FLinearColor(0.8f, 0.1f, 0.1f), false, false);
		break;

	case ESuburbPropType::TrashCan:
		TrashCan(FVector::ZeroVector, Color);
		break;

	case ESuburbPropType::Car:
		Car(FVector::ZeroVector, 0.f, Color);
		break;

	case ESuburbPropType::Hydrant:
		Cyl(FVector::ZeroVector, 26.f, 60.f, FLinearColor(0.75f, 0.1f, 0.08f), true, true);
		Ball(FVector(0, 0, 62.f), FVector(28.f), FLinearColor(0.75f, 0.1f, 0.08f), false, false);
		AddPart(CylinderMesh, FVector(0, 0, 40.f), FVector(12.f, 12.f, 44.f), FLinearColor(0.75f, 0.1f, 0.08f), FRotator(90.f, 0.f, 0.f), false, false);
		break;

	case ESuburbPropType::PicnicTable:
		Box(FVector(0, 0, 72.f), FVector(180.f, 75.f, 6.f), Wood, true, true);
		for (int32 S = -1; S <= 1; S += 2)
		{
			Box(FVector(0, S * 65.f, 42.f), FVector(180.f, 25.f, 5.f), Wood, true, false);
			Box(FVector(S * 70.f, 0, 0), FVector(8.f, 150.f, 42.f), Wood * 0.8f, true, false);
			Box(FVector(S * 70.f, 0, 42.f), FVector(8.f, 40.f, 30.f), Wood * 0.8f, true, false);
		}
		break;

	case ESuburbPropType::Flowers:
	{
		Box(FVector::ZeroVector, FVector(Size.X, Size.Y, 15.f), FLinearColor(0.25f, 0.16f, 0.1f), false, false);
		const int32 Count = FMath::Clamp(FMath::RoundToInt(Size.X * Size.Y / 2500.f), 4, 30);
		for (int32 i = 0; i < Count; ++i)
		{
			const FVector P(R.FRandRange(-0.42f, 0.42f) * Size.X, R.FRandRange(-0.42f, 0.42f) * Size.Y, 24.f);
			Ball(P, FVector(R.FRandRange(14.f, 22.f)), FLinearColor::MakeFromHSV8(static_cast<uint8>(R.RandRange(0, 255)), 180, 230), false, false);
		}
		break;
	}
	}
}
