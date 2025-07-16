// Copyright J2K2. All Rights Reserved.
// Published by J2K2. 2025.
#include "Core/CavePresetManager.h"
#include "Core/Noise/CavePreset.h"
#include "Core/Noise/DensityFunction.h"
#include "Engine/Engine.h"
#include "Engine/World.h"

UCavePresetManager::UCavePresetManager()
{
    // 기본값 설정
    bUseCavePresets = false;
    BlendingDuration = 2.0f;
    bIsBlending = false;
    BlendProgress = 0.0f;
    ActiveCavePreset = nullptr;
    PreviousPreset = nullptr;
    ActivePresetName = NAME_None;
}

void UCavePresetManager::SetActiveCavePreset(UCavePreset* NewPreset, bool bBlendTransition)
{
    if (!NewPreset)
    {
        UE_LOG(LogTemp, Warning, TEXT("UCavePresetManager::SetActiveCavePreset - NewPreset is null"));
        return;
    }

    // 블렌딩 전환 처리
    if (bBlendTransition && ActiveCavePreset && ActiveCavePreset != NewPreset)
    {
        StartBlending(NewPreset);
        return;
    }

    // 즉시 전환
    UCavePreset* OldPreset = ActiveCavePreset;
    ActiveCavePreset = NewPreset;
    bUseCavePresets = true;

    // ActivePresetName 업데이트
    ActivePresetName = NAME_None;
    if (NewPreset)
    {
        // PresetLibrary에서 해당 프리셋의 이름 찾기
        for (const auto& PresetPair : PresetLibrary)
        {
            if (PresetPair.Value == NewPreset)
            {
                ActivePresetName = PresetPair.Key;
                break;
            }
        }
    }

    // 블렌딩 상태 초기화
    if (bIsBlending)
    {
        CompleteBlending();
    }

    // 이벤트 호출
    OnPresetChanged();
    OnCavePresetChanged.Broadcast(ActiveCavePreset);

    UE_LOG(LogTemp, Log, TEXT("UCavePresetManager::SetActiveCavePreset - Changed from %s to %s (ActivePresetName: %s)"),
           OldPreset ? *OldPreset->GetName() : TEXT("None"),
           NewPreset ? *NewPreset->GetName() : TEXT("None"),
           *ActivePresetName.ToString());
}

void UCavePresetManager::SetActiveCavePresetByName(FName PresetName, bool bBlendTransition)
{
    if (UCavePreset** FoundPreset = PresetLibrary.Find(PresetName))
    {
        SetActiveCavePreset(*FoundPreset, bBlendTransition);
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("UCavePresetManager::SetActiveCavePresetByName - Preset '%s' not found in library"), *PresetName.ToString());
    }
}

TArray<FName> UCavePresetManager::GetAvailablePresetNames() const
{
    TArray<FName> PresetNames;
    PresetLibrary.GetKeys(PresetNames);
    return PresetNames;
}

void UCavePresetManager::AddPreset(FName PresetName, UCavePreset* Preset)
{
	if (!Preset)
	{
		UE_LOG(LogTemp, Warning, TEXT("UCavePresetManager::AddPreset - Preset is null"));
		return;
	}

	if (PresetLibrary.Contains(PresetName))
	{
		UE_LOG(LogTemp, Warning, TEXT("UCavePresetManager::AddPreset - Preset '%s' already exists, overwriting"), *PresetName.ToString());
	}

	PresetLibrary.Add(PresetName, Preset);
	UE_LOG(LogTemp, Log, TEXT("UCavePresetManager::AddPreset - Added preset '%s' to library (Total: %d)"), *PresetName.ToString(), PresetLibrary.Num());
	
	// ActiveCavePreset이 null인 경우 첫 번째 프리셋을 자동으로 설정
	if (!ActiveCavePreset)
	{
		UE_LOG(LogTemp, Log, TEXT("UCavePresetManager::AddPreset - No ActivePreset set, auto-setting '%s' as ActivePreset"), *PresetName.ToString());
		ActiveCavePreset = Preset;
		ActivePresetName = PresetName;
		bUseCavePresets = true;
		
		// 이벤트 호출
		OnPresetChanged();
		OnCavePresetChanged.Broadcast(ActiveCavePreset);
	}
}

void UCavePresetManager::RemovePreset(FName PresetName)
{
    if (PresetLibrary.Remove(PresetName) > 0)
    {
        // 제거된 프리셋이 현재 활성 프리셋인 경우 처리
        if (ActiveCavePreset && PresetLibrary.FindKey(ActiveCavePreset) == nullptr)
        {
            ActiveCavePreset = nullptr;
            bUseCavePresets = false;
            OnPresetChanged();
            OnCavePresetChanged.Broadcast(nullptr);
        }

        UE_LOG(LogTemp, Log, TEXT("UCavePresetManager::RemovePreset - Removed preset '%s'"), *PresetName.ToString());
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("UCavePresetManager::RemovePreset - Preset '%s' not found"), *PresetName.ToString());
    }
}

void UCavePresetManager::RefreshActivePreset()
{
    if (ActiveCavePreset)
    {
        // DensityFunction 캐시에서 제거하여 재생성 강제
        DensityFunctionCache.Remove(ActiveCavePreset);
        
        OnPresetChanged();
        OnCavePresetChanged.Broadcast(ActiveCavePreset);
        
        UE_LOG(LogTemp, Log, TEXT("UCavePresetManager::RefreshActivePreset - Refreshed active preset"));
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("UCavePresetManager::RefreshActivePreset - No active preset to refresh"));
    }
}

UDensityFunction* UCavePresetManager::GetCurrentDensityFunction()
{
    if (!bUseCavePresets || !ActiveCavePreset)
    {
        return nullptr;
    }

    // 블렌딩 중인 경우 특별 처리 (Phase 2에서 구현 예정)
    if (bIsBlending)
    {
        // 현재는 Active 프리셋만 반환, 추후 블렌딩 로직 구현
        return GetOrCreateDensityFunction(ActiveCavePreset);
    }

    return GetOrCreateDensityFunction(ActiveCavePreset);
}

void UCavePresetManager::OnPresetChanged()
{
    // 청크 재생성이 필요함을 알리는 로직
    // TerrainManager에서 이 이벤트를 받아 청크를 재생성해야 함
    UE_LOG(LogTemp, Log, TEXT("UCavePresetManager::OnPresetChanged - Preset changed, chunks need regeneration"));
}

UDensityFunction* UCavePresetManager::GetOrCreateDensityFunction(UCavePreset* Preset)
{
    if (!Preset)
    {
        return nullptr;
    }

    // 캐시에서 확인
    if (UDensityFunction** CachedFunction = DensityFunctionCache.Find(Preset))
    {
        return *CachedFunction;
    }

    // 새로 생성
    UDensityFunction* NewFunction = Preset->CreateDensityFunction();
    if (NewFunction)
    {
        DensityFunctionCache.Add(Preset, NewFunction);
        UE_LOG(LogTemp, Log, TEXT("UCavePresetManager::GetOrCreateDensityFunction - Created and cached DensityFunction for preset '%s'"), *Preset->GetName());
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("UCavePresetManager::GetOrCreateDensityFunction - Failed to create DensityFunction for preset '%s'"), *Preset->GetName());
    }

    return NewFunction;
}

void UCavePresetManager::StartBlending(UCavePreset* NewPreset)
{
    if (!NewPreset)
    {
        return;
    }

    // 블렌딩 상태 설정
    PreviousPreset = ActiveCavePreset;
    ActiveCavePreset = NewPreset;
    bIsBlending = true;
    BlendProgress = 0.0f;

    UE_LOG(LogTemp, Log, TEXT("UCavePresetManager::StartBlending - Started blending from '%s' to '%s'"), 
           PreviousPreset ? *PreviousPreset->GetName() : TEXT("None"),
           NewPreset ? *NewPreset->GetName() : TEXT("None"));

    // 타이머 시작 (World가 있는 경우에만)
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().SetTimer(
            BlendTimerHandle,
            [this]() { TickBlending(GetWorld()->GetDeltaSeconds()); },
            0.016f, // ~60fps
            true
        );
    }
}

void UCavePresetManager::TickBlending(float DeltaTime)
{
    if (!bIsBlending)
    {
        return;
    }

    BlendProgress += DeltaTime / BlendingDuration;

    if (BlendProgress >= 1.0f)
    {
        CompleteBlending();
    }
    else
    {
        // 블렌딩 진행 중 이벤트 (필요시)
        OnPresetChanged();
    }
}

void UCavePresetManager::CompleteBlending()
{
    bIsBlending = false;
    BlendProgress = 1.0f;
    PreviousPreset = nullptr;

    // 타이머 정리
    if (UWorld* World = GetWorld())
    {
        World->GetTimerManager().ClearTimer(BlendTimerHandle);
    }

    // 최종 이벤트 호출
    OnPresetChanged();
    OnCavePresetChanged.Broadcast(ActiveCavePreset);

    UE_LOG(LogTemp, Log, TEXT("UCavePresetManager::CompleteBlending - Blending completed"));
}

void UCavePresetManager::UpdateBlending(float DeltaTime)
{
    // TickBlending과 동일한 기능 (호환성을 위해 유지)
    TickBlending(DeltaTime);
}

void UCavePresetManager::PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent)
{
    Super::PostEditChangeProperty(PropertyChangedEvent);

    if (PropertyChangedEvent.Property != nullptr)
    {
        FName PropertyName = PropertyChangedEvent.Property->GetFName();
        
        // ActivePresetName이 변경된 경우 해당 프리셋으로 전환
        if (PropertyName == GET_MEMBER_NAME_CHECKED(UCavePresetManager, ActivePresetName))
        {
            OnActivePresetNameChanged();
        }
    }
}

void UCavePresetManager::OnActivePresetNameChanged()
{
    if (ActivePresetName == NAME_None)
    {
        UE_LOG(LogTemp, Log, TEXT("UCavePresetManager::OnActivePresetNameChanged - ActivePresetName is None"));
        return;
    }

    // ActivePresetName에 해당하는 프리셋으로 전환
    if (UCavePreset** FoundPreset = PresetLibrary.Find(ActivePresetName))
    {
        if (*FoundPreset != ActiveCavePreset)
        {
            UE_LOG(LogTemp, Log, TEXT("UCavePresetManager::OnActivePresetNameChanged - Switching to preset '%s'"), *ActivePresetName.ToString());
            SetActiveCavePreset(*FoundPreset, false); // Blueprint 에디터에서는 블렌딩 없이 즉시 전환
        }
    }
    else
    {
        UE_LOG(LogTemp, Warning, TEXT("UCavePresetManager::OnActivePresetNameChanged - Preset '%s' not found in library"), *ActivePresetName.ToString());
        // 유효하지 않은 이름인 경우 현재 ActiveCavePreset의 이름으로 되돌림
        if (ActiveCavePreset)
        {
            for (const auto& PresetPair : PresetLibrary)
            {
                if (PresetPair.Value == ActiveCavePreset)
                {
                    ActivePresetName = PresetPair.Key;
                    break;
                }
            }
        }
        else
        {
            ActivePresetName = NAME_None;
        }
    }
}