#pragma once

#include "CoreMinimal.h"
#include "Engine/DeveloperSettings.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "GameFramework/Pawn.h"
#include "Subsystems/WorldSubsystem.h"
#include "Survival.generated.h"

UCLASS(Config=Game, DefaultConfig, meta=(DisplayName="Zombie Waves"))
class UWaveSettings : public UDeveloperSettings
{
    GENERATED_BODY()
public:
    virtual FName GetCategoryName() const override { return TEXT("Game"); }

    UPROPERTY(Config, EditAnywhere, Category="Timing", meta=(ClampMin="0.1", Units="s"))
    float DelayBetweenWaves = 5.f;
};

struct FZombieType
{
    FString Name;
    float Health = 0, Speed = 0, ContactDamage = 0, Scale = 1;
    FLinearColor Color;
};

class AZombie;
class ASurvivor;

UCLASS()
class UActiveEnemies : public UWorldSubsystem
{
    GENERATED_BODY()
public:
    void Register(AZombie* Enemy);
    void Unregister(AZombie* Enemy);
    const TArray<TObjectPtr<AZombie>>& Living() const { return Enemies; }
    FSimpleMulticastDelegate OnCleared;
private:
    UPROPERTY()
    TArray<TObjectPtr<AZombie>> Enemies;
};

UCLASS()
class AZombie : public AActor
{
    GENERATED_BODY()
public:
    AZombie();
    void Initialize(const FZombieType& Type, ASurvivor* Player);
    void Hit(float Damage);
    virtual void Tick(float Seconds) override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    FZombieType Stats;
    float Health = 0;
private:
    TWeakObjectPtr<ASurvivor> Target;
};

DECLARE_MULTICAST_DELEGATE_OneParam(FOnHealthChanged, float);

UCLASS()
class ASurvivor : public APawn
{
    GENERATED_BODY()
public:
    ASurvivor();
    virtual void CalcCamera(float DeltaTime, FMinimalViewInfo& View) override;
    virtual void BeginPlay() override;
    virtual void Tick(float Seconds) override;
    void Hurt(float Damage);
    AZombie* ChooseTarget() const;
    static constexpr float MaxHealth = 100;
    float Health = MaxHealth;
    FOnHealthChanged OnHealthChanged;
    FVector LastShot;
    double ShotTime = -1;
private:
    void Fire();
    FTimerHandle FireTimer;
    double NextDamage = 0;
};

UCLASS()
class ASurvivalMode : public AGameModeBase
{
    GENERATED_BODY()
public:
    ASurvivalMode();
    virtual void BeginPlay() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
    int32 Wave = 0;
    FString Error;
    FTimerHandle WaveTimer;
private:
    void SpawnWave();
    void HandleCleared();
    TArray<FZombieType> Types;
    float Delay = 0;
};

UCLASS()
class ASurvivalHUD : public AHUD
{
    GENERATED_BODY()
public:
    virtual void DrawHUD() override;
    virtual void EndPlay(const EEndPlayReason::Type Reason) override;
private:
    void HandleHealthChanged(float Health);
    TWeakObjectPtr<ASurvivor> BoundPlayer;
    float DisplayHealth = 0;
};
