// Copyright J2K2. All Rights Reserved.
// Published by J2K2. 2025.
#include "Editor/DensityFunctionDetailsCustomization.h"
#include "Editor/CavePreviewGenerator.h"
#include "Core/Noise/DensityFunction.h"

#if WITH_EDITOR

#include "DetailLayoutBuilder.h"
#include "DetailWidgetRow.h"
#include "Widgets/Text/STextBlock.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Input/SButton.h"
#include "Brushes/SlateImageBrush.h"

TSharedRef<IDetailCustomization> FDensityFunctionDetailsCustomization::MakeInstance()
{
    return MakeShareable(new FDensityFunctionDetailsCustomization);
}

void FDensityFunctionDetailsCustomization::CustomizeDetails(IDetailLayoutBuilder& DetailBuilder)
{
    TArray<TWeakObjectPtr<UObject>> Objects;
    DetailBuilder.GetObjectsBeingCustomized(Objects);

    if (Objects.Num() != 1)
    {
        return; // Only support single selection
    }

    TWeakObjectPtr<UDensityFunction> DensityFunction = Cast<UDensityFunction>(Objects[0].Get());
    if (!DensityFunction.IsValid())
    {
        return;
    }

    IDetailCategoryBuilder& PreviewCategory = DetailBuilder.EditCategory("Preview", FText::GetEmpty(), ECategoryPriority::Important);

    // Create a brush from the generated texture
    TSharedPtr<FSlateBrush> PreviewBrush = MakeShareable(new FSlateImageBrush((UObject*)nullptr, FVector2D(256, 256)));
    if (DensityFunction.IsValid())
    {
        UTexture2D* PreviewTexture = FCavePreviewGenerator::GeneratePreview(DensityFunction.Get(), 256, 256);
        if (PreviewTexture)
        {
            PreviewBrush->SetResourceObject(PreviewTexture);
        }
    }

    PreviewCategory.AddCustomRow(FText::FromString(TEXT("Noise Preview")))
    .ValueContent()
    [
        SNew(SVerticalBox)
        + SVerticalBox::Slot()
        .AutoHeight()
        .HAlign(HAlign_Center)
        [
            SNew(SBox)
            .WidthOverride(256)
            .HeightOverride(256)
            [
                SNew(SImage)
                .Image(PreviewBrush.Get())
            ]
        ]
        + SVerticalBox::Slot()
        .AutoHeight()
        .HAlign(HAlign_Center)
        .Padding(0, 5)
        [
            SNew(SButton)
            .Text(FText::FromString(TEXT("Refresh Preview")))
            .OnClicked_Lambda([&DetailBuilder]()
            {
                DetailBuilder.ForceRefreshDetails();
                return FReply::Handled();
            })
        ]
    ];
}

#endif // WITH_EDITOR
