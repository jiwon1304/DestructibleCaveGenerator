// Copyright J2K2. All Rights Reserved.
// Published by J2K2. 2025.
#pragma once

#include "CoreMinimal.h"
#include "UObject/Object.h"
#include "Engine/TimerHandle.h"
#include "CavePresetManager.generated.h"

class UCavePreset;
class UDensityFunction;

DECLARE_DYNAMIC_MULTICAST_DELEGATE_OneParam(FOnCavePresetChanged, UCavePreset*, NewPreset);

/**
 * CavePreset들을 관리하는 핵심 클래스
 * 프리셋 라이브러리, 활성 프리셋, 블렌딩 시스템을 담당
 */
UCLASS(BlueprintType, Blueprintable)
class DESTRUCTIBLECAVEGENERATOR_API UCavePresetManager : public UObject
{
    GENERATED_BODY()

public:
    UCavePresetManager();

    // === 프리셋 관리 ===
    
    /** 등록된 CavePreset들의 라이브러리 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cave Presets")
    TMap<FName, UCavePreset*> PresetLibrary;

    /** 현재 활성화된 프리셋의 이름 (Blueprint 에디터용) */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cave Presets",
              meta = (GetOptions = "GetAvailablePresetNames"))
    FName ActivePresetName;

    /** 현재 활성화된 CavePreset (내부 사용) */
    UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Cave Presets")
    UCavePreset* ActiveCavePreset = nullptr;

    /** CavePreset 시스템 사용 여부 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Cave Presets")
    bool bUseCavePresets = false;

    // === 블렌딩 시스템 ===
    
    /** 프리셋 전환 시 블렌딩 지속 시간 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Blending")
    float BlendingDuration = 2.0f;

    /** 현재 블렌딩 중인지 여부 */
    UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Blending")
    bool bIsBlending = false;

    // === Blueprint 인터페이스 ===
    
    /** 활성 CavePreset 설정 */
    UFUNCTION(BlueprintCallable, Category = "Cave Presets")
    void SetActiveCavePreset(UCavePreset* NewPreset, bool bBlendTransition = true);

    /** 이름으로 활성 CavePreset 설정 */
    UFUNCTION(BlueprintCallable, Category = "Cave Presets")
    void SetActiveCavePresetByName(FName PresetName, bool bBlendTransition = true);

    /** 현재 활성 CavePreset 반환 */
    UFUNCTION(BlueprintCallable, Category = "Cave Presets")
    UCavePreset* GetActiveCavePreset() const { return ActiveCavePreset; }

    /** 사용 가능한 프리셋 이름 목록 반환 */
    UFUNCTION(BlueprintCallable, Category = "Cave Presets")
    TArray<FName> GetAvailablePresetNames() const;

    /** 프리셋 라이브러리에 프리셋 추가 */
    UFUNCTION(BlueprintCallable, Category = "Cave Presets")
    void AddPreset(FName PresetName, UCavePreset* Preset);

    /** 프리셋 라이브러리에서 프리셋 제거 */
    UFUNCTION(BlueprintCallable, Category = "Cave Presets")
    void RemovePreset(FName PresetName);

    // === 런타임 프리셋 변경 ===
    
    /** 현재 활성 프리셋 새로고침 */
    UFUNCTION(BlueprintCallable, Category = "Cave Presets")
    void RefreshActivePreset();

    // === 내부 메서드 ===
    
    /** 현재 DensityFunction 반환 */
    UDensityFunction* GetCurrentDensityFunction();

    /** 프리셋 변경 시 호출되는 내부 메서드 */
    void OnPresetChanged();

    // === 이벤트 ===
    
    /** CavePreset 변경 시 브로드캐스트되는 이벤트 */
    UPROPERTY(BlueprintAssignable)
    FOnCavePresetChanged OnCavePresetChanged;

protected:
    // === 블렌딩 관련 ===
    
    /** 이전 프리셋 (블렌딩 용) */
    UPROPERTY()
    UCavePreset* PreviousPreset = nullptr;
    
    /** 블렌딩 진행률 (0.0 ~ 1.0) */
    float BlendProgress = 0.0f;
    
    /** 블렌딩 타이머 핸들 */
    FTimerHandle BlendTimerHandle;

    /** 블렌딩 업데이트 */
    void UpdateBlending(float DeltaTime);
    
    /** 블렌딩 완료 */
    void CompleteBlending();

    /** 블렌딩 시작 */
    void StartBlending(UCavePreset* NewPreset);

    // === DensityFunction 캐싱 ===
    
    /** DensityFunction 캐시 */
    UPROPERTY()
    TMap<UCavePreset*, UDensityFunction*> DensityFunctionCache;

    /** DensityFunction 생성 또는 캐시에서 가져오기 */
    UDensityFunction* GetOrCreateDensityFunction(UCavePreset* Preset);

public:
    /** 블렌딩 업데이트를 위한 Tick 함수 */
    void TickBlending(float DeltaTime);

    /** ActivePresetName이 변경될 때 호출되는 함수 */
    UFUNCTION()
    void OnActivePresetNameChanged();

protected:
    /** PostEditChangeProperty 오버라이드 */
    virtual void PostEditChangeProperty(FPropertyChangedEvent& PropertyChangedEvent) override;
};