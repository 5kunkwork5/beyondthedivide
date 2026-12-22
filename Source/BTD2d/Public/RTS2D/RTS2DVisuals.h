// Shared helper: paints a flat quad with an unlit masked texture for 2D sprites.

#pragma once

#include "CoreMinimal.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Texture2D.h"
#include "Materials/MaterialInterface.h"
#include "Materials/MaterialInstanceDynamic.h"

namespace RTS2DVisuals
{
	inline void ApplySprite(UStaticMeshComponent* Mesh, UTexture2D* Texture, UObject* Outer, float SizeUU, const FLinearColor& Tint = FLinearColor::White)
	{
		if (!Mesh)
		{
			return;
		}

		const float Scale = FMath::Max(0.01f, SizeUU) / 100.f;
		Mesh->SetRelativeScale3D(FVector(Scale, Scale, 1.f));

		if (!Texture)
		{
			return;
		}

		UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/RTS2D/Art/M_RTS2DSprite.M_RTS2DSprite"));
		if (!Base)
		{
			return;
		}

		UMaterialInstanceDynamic* Instance = UMaterialInstanceDynamic::Create(Base, Outer);
		if (Instance)
		{
			Instance->SetTextureParameterValue(TEXT("Texture"), Texture);
			Instance->SetVectorParameterValue(TEXT("Tint"), Tint);
			Mesh->SetMaterial(0, Instance);
		}
	}

	/** White translucent wireframe material over a sprite silhouette (Footprint=false) or a footprint outline quad (Footprint=true). */
	inline UMaterialInstanceDynamic* ApplyWireframeMaterial(UStaticMeshComponent* Mesh, UTexture2D* Texture, UObject* Outer, float SizeUU, const FLinearColor& Tint, bool bFootprint)
	{
		if (!Mesh)
		{
			return nullptr;
		}

		const float Scale = FMath::Max(0.01f, SizeUU) / 100.f;
		Mesh->SetRelativeScale3D(FVector(Scale, Scale, 1.f));

		UMaterialInterface* Base = LoadObject<UMaterialInterface>(nullptr, TEXT("/Game/RTS2D/Art/M_RTS2DWireframe.M_RTS2DWireframe"));
		if (!Base)
		{
			return nullptr;
		}

		UMaterialInstanceDynamic* Instance = UMaterialInstanceDynamic::Create(Base, Outer);
		if (Instance)
		{
			if (Texture)
			{
				Instance->SetTextureParameterValue(TEXT("Texture"), Texture);
			}
			Instance->SetVectorParameterValue(TEXT("Tint"), Tint);
			Instance->SetScalarParameterValue(TEXT("Footprint"), bFootprint ? 1.f : 0.f);
			Mesh->SetMaterial(0, Instance);
		}
		return Instance;
	}
}
