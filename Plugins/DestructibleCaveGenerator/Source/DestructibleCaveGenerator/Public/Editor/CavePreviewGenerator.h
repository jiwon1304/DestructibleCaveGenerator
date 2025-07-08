// Copyright J2K2. All Rights Reserved.

#pragma once

#include "CoreMinimal.h"

#if WITH_EDITOR

#include "Core/Noise/DensityFunction.h"
#include "TextureResource.h"
#include "Engine/Texture2D.h"

class FCavePreviewGenerator
{
public:
	static UTexture2D* GeneratePreview(UDensityFunction* Function, int32 Width, int32 Height, float ZSlice = 0.0f)
	{
		if (!Function)
		{
			return nullptr;
		}

		// Create a transient texture
		UTexture2D* PreviewTexture = UTexture2D::CreateTransient(Width, Height, PF_B8G8R8A8);
		if (!PreviewTexture)
		{
			return nullptr;
		}

		TArray<FColor> Pixels;
		Pixels.SetNum(Width * Height);

		for (int32 y = 0; y < Height; ++y)
		{
			for (int32 x = 0; x < Width; ++x)
			{
				// We need a valid DensityContext, create one from integer pixel coordinates.
				FDensityContext Context(x, y, static_cast<int32>(ZSlice));
				float Value = Function->Evaluate(Context);

				// Map the value [-1, 1] to a grayscale color [0, 255]
				uint8 Grayscale = FMath::Clamp((Value + 1.0f) * 0.5f * 255.0f, 0.0f, 255.0f);
				Pixels[y * Width + x] = FColor(Grayscale, Grayscale, Grayscale);
			}
		}

		// Update the texture data
		void* TextureData = PreviewTexture->GetPlatformData()->Mips[0].BulkData.Lock(LOCK_READ_WRITE);
		FMemory::Memcpy(TextureData, Pixels.GetData(), Pixels.Num() * sizeof(FColor));
		PreviewTexture->GetPlatformData()->Mips[0].BulkData.Unlock();
		PreviewTexture->UpdateResource();

		return PreviewTexture;
	}
};

#endif // WITH_EDITOR
