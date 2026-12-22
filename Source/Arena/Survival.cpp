#include "Survival.h"
#include "Camera/CameraTypes.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Engine/Canvas.h"
#include "Engine/DirectionalLight.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Kismet/GameplayStatics.h"
#include "Materials/Material.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Misc/FileHelper.h"
#include "Serialization/Csv/CsvParser.h"
#include "TimerManager.h"

namespace Arena
{
    constexpr double HalfWidth = 1250;
    constexpr double HalfHeight = 720;
    constexpr double Range = 1050;
    const FLinearColor Cyan(0.03f, .85f, 1.f);

    // All dimensions are in centimetres. Primitives are visual only.
    UStaticMeshComponent* Block(AActor* Owner, FVector Position, FVector Size, FLinearColor Color)
    {
        auto* Mesh = NewObject<UStaticMeshComponent>(Owner);
        Mesh->SetCollisionEnabled(ECollisionEnabled::NoCollision);
        Mesh->SetStaticMesh(LoadObject<UStaticMesh>(nullptr, TEXT("/Engine/BasicShapes/Cube.Cube")));
        Mesh->SetupAttachment(Owner->GetRootComponent());
        Mesh->SetRelativeLocation(Position);
        Mesh->SetRelativeScale3D(Size / 100);
        Mesh->RegisterComponent();
        if (auto* Material = Mesh->CreateDynamicMaterialInstance(0,
            LoadObject<UMaterial>(nullptr, TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"))))
        {
            Material->SetVectorParameterValue(TEXT("Color"), Color);
        }
        return Mesh;
    }

    bool ReadTypes(TArray<FZombieType>& Types, FString& Error)
    {
        FString Source;
        const FString Path = FPaths::ProjectDir() / TEXT("Zombies.csv");
        FString Header;
        FString Body;
        if (!FFileHelper::LoadFileToString(Source, *Path) || !Source.Split(TEXT("\n"), &Header, &Body)
            || Header.TrimEnd() != TEXT("Name,Health,Speed,ContactDamage,Scale,Color"))
        {
            Error = TEXT("Cannot read Zombies.csv or missing header in row 1");
            return false;
        }
        const FCsvParser Parser(Source);
        const auto& Rows = Parser.GetRows();
        const TMap<FString,FLinearColor> Palette = {
            {TEXT("Green"), {.12f, .95f, .2f}}, {TEXT("Yellow"), {1.f, .77f, .03f}},
            {TEXT("Red"), {1.f, .035f, .03f}}, {TEXT("Purple"), {.55f, .1f, 1.f}}
        };
        TSet<FString> Names;
        for (int32 Index = 1; Index < Rows.Num(); ++Index)
        {
            const auto& Row = Rows[Index];
            FZombieType Type;
            auto Positive = [&Row](int32 Cell, float& Value)
            {
                const FString Token = FString(Row[Cell]).TrimStartAndEnd();
                return Token.IsNumeric() && LexTryParseString(Value, *Token) && FMath::IsFinite(Value) && Value > 0;
            };
            if (!Row.IsEmpty()) Type.Name = FString(Row[0]).TrimStartAndEnd();
            if (Row.Num() != 6 || Type.Name.IsEmpty()
                || Names.Contains(Type.Name.ToLower()) || !Positive(1, Type.Health)
                || !Positive(2, Type.Speed) || !Positive(3, Type.ContactDamage)
                || !Positive(4, Type.Scale) || !Palette.Contains(Row[5]))
            {
                Error = FString::Printf(TEXT("Invalid Zombies.csv row %d. Check name, positive stats and color."), Index + 1);
                return false;
            }
            Names.Add(Type.Name.ToLower());
            Type.Color = Palette.FindChecked(Row[5]);
            Types.Add(Type);
        }
        if (Types.IsEmpty()) Error = TEXT("Zombies.csv needs an enemy in row 2");
        return !Types.IsEmpty();
    }
}

void UActiveEnemies::Register(AZombie* Enemy)
{
    Enemies.AddUnique(Enemy);
}

void UActiveEnemies::Unregister(AZombie* Enemy)
{
    if (Enemies.RemoveSingleSwap(Enemy) && Enemies.IsEmpty() && !GetWorld()->bIsTearingDown)
    {
        OnCleared.Broadcast();
    }
}

ASurvivalMode::ASurvivalMode()
{
    DefaultPawnClass = ASurvivor::StaticClass();
    HUDClass = ASurvivalHUD::StaticClass();
}

void ASurvivalMode::BeginPlay()
{
    Super::BeginPlay();
    auto* World = GetWorld();
    auto* Floor = World->SpawnActor<AActor>();
    Floor->SetRootComponent(NewObject<USceneComponent>(Floor));
    Floor->GetRootComponent()->RegisterComponent();
    const FLinearColor Edge(.075f,.13f,.19f);
    Arena::Block(Floor, {0,0,-12}, {1550,2600,20}, {.025f,.045f,.08f});
    for (int Side : {-1,1})
    {
        Arena::Block(Floor, {Side*770.,0,25}, {32,2620,50}, Edge);
        Arena::Block(Floor, {0,Side*1300.,25}, {1560,32,50}, Edge);
    }
    for (int I = -5; I <= 5; ++I)
        Arena::Block(Floor, {0,I*240.,2}, {1500,4,2}, Edge);
    for (int I = -3; I <= 3; ++I)
        Arena::Block(Floor, {I*240.,0,2}, {4,2580,2}, Edge);

    auto* Sun = World->SpawnActor<ADirectionalLight>();
    Sun->GetLightComponent()->SetMobility(EComponentMobility::Movable);
    Sun->SetActorRotation(FRotator(-65,35,0));
    Sun->GetLightComponent()->SetIntensity(1.1f);

    if (!Arena::ReadTypes(Types, Error))
    {
        UE_LOG(LogTemp, Error, TEXT("%s"), *Error);
        return;
    }
    Delay = GetDefault<UWaveSettings>()->DelayBetweenWaves;
    World->GetSubsystem<UActiveEnemies>()->OnCleared.AddUObject(this, &ASurvivalMode::HandleCleared);
    SpawnWave();
}

void ASurvivalMode::SpawnWave()
{
    auto* PC = GetWorld()->GetFirstPlayerController();
    ASurvivor* Player = PC ? Cast<ASurvivor>(PC->GetPawn()) : nullptr;
    if (!Player || Player->Health <= 0) return;
    ++Wave;
    const int32 Count = Types.Num() + Wave - 1;
    for (int32 I = 0; I < Count; ++I)
    {
        // Keep the first Walker close for the targeting exercise.
        const double Angle = 2 * UE_DOUBLE_PI * I / Count;
        const FVector Position((I == 0 ? 440 : 620) * FMath::Cos(Angle), 980 * FMath::Sin(Angle), 0);
        auto* Enemy = GetWorld()->SpawnActor<AZombie>(Position, FRotator::ZeroRotator);
        Enemy->Initialize(Types[I % Types.Num()], Player);
    }
    UE_LOG(LogTemp, Display, TEXT("Wave %d: %d active at %.2fs"), Wave,
        GetWorld()->GetSubsystem<UActiveEnemies>()->Living().Num(), GetWorld()->GetTimeSeconds());
}

void ASurvivalMode::HandleCleared()
{
    UE_LOG(LogTemp, Display, TEXT("Cleared at %.2fs. Delay %.2fs"), GetWorld()->GetTimeSeconds(), Delay);
    GetWorldTimerManager().SetTimer(WaveTimer, this, &ASurvivalMode::SpawnWave, FMath::Max(0.1f, Delay));
}

void ASurvivalMode::EndPlay(EEndPlayReason::Type Reason)
{
    GetWorldTimerManager().ClearTimer(WaveTimer);
    if (auto* Registry = GetWorld()->GetSubsystem<UActiveEnemies>()) Registry->OnCleared.RemoveAll(this);
    Super::EndPlay(Reason);
}

AZombie::AZombie()
{
    PrimaryActorTick.bCanEverTick = true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
}

void AZombie::Initialize(const FZombieType& Type, ASurvivor* Player)
{
    Stats = Type;
    Health = Stats.Health;
    Target = Player;
    Arena::Block(this, {0,0,37}, {70,78,72}, Stats.Color);
    for (int Side : {-1,1})
    {
        Arena::Block(this, {38,Side*43.,35}, {68,16,20}, Stats.Color);
        Arena::Block(this, {16,Side*16.,75}, {12,14,5}, FLinearColor::Black);
    }
    SetActorScale3D(FVector(Stats.Scale));
    GetWorld()->GetSubsystem<UActiveEnemies>()->Register(this);
}

void AZombie::Hit(float Damage)
{
    Health -= Damage;
    if (Health <= 0) Destroy();
}

void AZombie::EndPlay(EEndPlayReason::Type Reason)
{
    if (auto* Registry = GetWorld()->GetSubsystem<UActiveEnemies>()) Registry->Unregister(this);
    Super::EndPlay(Reason);
}

void AZombie::Tick(float Seconds)
{
    Super::Tick(Seconds);
    if (!Target.IsValid() || Target->Health <= 0) return;
    const FVector Delta = Target->GetActorLocation() - GetActorLocation();
    const double Gap = Delta.Size() - (35 + 40 * Stats.Scale);
    if (Gap <= 1) Target->Hurt(Stats.ContactDamage);
    else
    {
        SetActorRotation(Delta.Rotation());
        AddActorWorldOffset(Delta.GetSafeNormal() * FMath::Min(Gap, double(Stats.Speed * Seconds)));
    }
}

ASurvivor::ASurvivor()
{
    PrimaryActorTick.bCanEverTick = true;
    SetRootComponent(CreateDefaultSubobject<USceneComponent>(TEXT("Root")));
}

void ASurvivor::CalcCamera(float DeltaTime, FMinimalViewInfo& View)
{
    // A fixed view keeps both targets on screen while the player moves.
    View.Location = FVector(0,0,2400);
    View.Rotation = FRotator(-90,0,0);
    View.ProjectionMode = ECameraProjectionMode::Orthographic;
    View.OrthoWidth = 3400;
    View.bAutoCalculateOrthoPlanes = false;
    View.bUpdateOrthoPlanes = false;
    View.OrthoNearClipPlane = 10;
    View.OrthoFarClipPlane = 4000;
    View.bConstrainAspectRatio = true;
    View.AspectRatio = 16.f/9;
}

void ASurvivor::BeginPlay()
{
    Super::BeginPlay();
    SetActorLocation(FVector::ZeroVector);
    Arena::Block(this, {0,0,40}, {80,80,76}, Arena::Cyan);
    Arena::Block(this, {0,0,82}, {44,44,10}, FLinearColor::White);
    GetWorldTimerManager().SetTimer(FireTimer, this, &ASurvivor::Fire, .35f, true, 1.5f);
}

void ASurvivor::Tick(float Seconds)
{
    Super::Tick(Seconds);
    auto* PC = Cast<APlayerController>(GetController());
    if (!PC) return;
    if (PC->WasInputKeyJustPressed(EKeys::R))
    {
        UGameplayStatics::OpenLevel(this, TEXT("/Engine/Maps/Entry"));
        return;
    }
    if (Health <= 0) return;
    const FVector Input(PC->IsInputKeyDown(EKeys::W) - PC->IsInputKeyDown(EKeys::S),
                        PC->IsInputKeyDown(EKeys::D) - PC->IsInputKeyDown(EKeys::A), 0);
    FVector Next = GetActorLocation() + Input.GetSafeNormal() * 520 * Seconds;
    Next.X = FMath::Clamp(Next.X, -Arena::HalfHeight, Arena::HalfHeight);
    Next.Y = FMath::Clamp(Next.Y, -Arena::HalfWidth, Arena::HalfWidth);
    SetActorLocation(Next);
}

AZombie* ASurvivor::ChooseTarget() const
{
    AZombie* Best = nullptr;
    for (AZombie* Enemy : GetWorld()->GetSubsystem<UActiveEnemies>()->Living())
    {
        if (GetDistanceTo(Enemy) > Arena::Range) continue;
        if (!Best || GetDistanceTo(Enemy) < GetDistanceTo(Best))
            Best = Enemy;
    }
    return Best;
}

void ASurvivor::Fire()
{
    if (Health <= 0) return;
    if (AZombie* Enemy = ChooseTarget())
    {
        LastShot = Enemy->GetActorLocation();
        ShotTime = GetWorld()->GetTimeSeconds();
        UE_LOG(LogTemp, Verbose, TEXT("Shot %s at %.0f HP"), *Enemy->Stats.Name, Enemy->Health);
        Enemy->Hit(25);
    }
}

void ASurvivor::Hurt(float Damage)
{
    const double Now = GetWorld()->GetTimeSeconds();
    if (Health <= 0 || Now < NextDamage) return;
    NextDamage = Now + .8;
    Health = FMath::Max(0.f, Health - Damage);
    OnHealthChanged.Broadcast(Health);
}

void ASurvivalHUD::HandleHealthChanged(float Health)
{
    DisplayHealth = Health;
    UE_LOG(LogTemp, Display, TEXT("Health changed: %.0f"), Health);
}

void ASurvivalHUD::EndPlay(EEndPlayReason::Type Reason)
{
    if (BoundPlayer.IsValid()) BoundPlayer->OnHealthChanged.RemoveAll(this);
    Super::EndPlay(Reason);
}

void ASurvivalHUD::DrawHUD()
{
    Super::DrawHUD();
    auto* Mode = GetWorld()->GetAuthGameMode<ASurvivalMode>();
    auto* Player = Cast<ASurvivor>(GetOwningPawn());
    if (!Mode || !Player) return;
    if (BoundPlayer.Get() != Player)
    {
        if (BoundPlayer.IsValid()) BoundPlayer->OnHealthChanged.RemoveAll(this);
        BoundPlayer = Player;
        DisplayHealth = Player->Health;
        Player->OnHealthChanged.AddUObject(this, &ASurvivalHUD::HandleHealthChanged);
    }

    const float Width = Canvas->SizeX;
    const float Height = Canvas->SizeY;
    const float S = Width / 1280;
    const FLinearColor Ink(.008f,.016f,.035f);
    const FLinearColor White = FLinearColor::White;
    DrawRect(Ink, 0, 0, Width, 58*S);
    DrawText(TEXT("SURVIVAL"), Arena::Cyan, 24*S, 15*S, nullptr, 1.7f*S);
    DrawText(FString::Printf(TEXT("HP  %.0f"), DisplayHealth), White, 205*S, 17*S, nullptr, 1.45f*S);
    DrawRect(FLinearColor(.2f,.24f,.3f), 298*S, 22*S, 240*S, 13*S);
    DrawRect(Arena::Cyan, 298*S, 22*S, 240*S*DisplayHealth/ASurvivor::MaxHealth, 13*S);
    DrawText(FString::Printf(TEXT("WAVE  %02d"), Mode->Wave), White, Width-180*S, 15*S, nullptr, 1.7f*S);
    DrawText(TEXT("WASD   MOVE       R   RESTART"), White, 24*S, Height-32*S, nullptr, 1.2f*S);

    if (GetWorld()->GetTimeSeconds() - Player->ShotTime < .18)
    {
        const FVector Start = Project(Player->GetActorLocation());
        const FVector End = Project(Player->LastShot);
        DrawLine(Start.X, Start.Y, End.X, End.Y, Arena::Cyan, 6*S);
        DrawLine(Start.X, Start.Y, End.X, End.Y, White, 2*S);
    }
    for (AZombie* Enemy : GetWorld()->GetSubsystem<UActiveEnemies>()->Living())
    {
        const FVector Pos = Project(Enemy->GetActorLocation());
        const float Y = Pos.Y - (24*Enemy->Stats.Scale + 23)*S;
        DrawRect(Ink, Pos.X-53*S, Y, 106*S, 24*S);
        DrawText(FString::Printf(TEXT("%s %.0f"), *Enemy->Stats.Name, Enemy->Health),
                 Enemy->Stats.Color, Pos.X-48*S, Y+2*S, nullptr, 1.15f*S);
    }

    FString Message = Mode->Error;
    const float Wait = GetWorldTimerManager().GetTimerRemaining(Mode->WaveTimer);
    if (Wait > 0) Message = FString::Printf(TEXT("Next wave in %.1f"), Wait);
    if (DisplayHealth <= 0) Message = TEXT("Game over    /    R to restart");
    if (!Message.IsEmpty())
    {
        float W, H;
        GetTextSize(Message, W, H, nullptr, 1.7f*S);
        DrawRect(Ink, (Width-W)/2-16*S, Height*.35f-9*S, W+32*S, H+18*S);
        DrawText(Message, White, (Width-W)/2, Height*.35f, nullptr, 1.7f*S);
    }
}
