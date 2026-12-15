#pragma once
#include "CoreMinimal.h"
#include "GameFramework/Pawn.h"
#include "GameFramework/GameModeBase.h"
#include "GameFramework/HUD.h"
#include "LanternTrail.h"
#include "IslandMode.generated.h"

UCLASS()
class JINALOXISLAND_API AIslandWalker : public APawn
{
 GENERATED_BODY()
public:
 AIslandWalker();
 virtual void BeginPlay() override;
 virtual void Tick(float DeltaSeconds) override;
 Cape::Progress Trip;
 Cape::LanternTrail Trail;
 Cape::Descent Run;
 FString Notice;
 double NoticeTime=0.,SpeedKmh=0.;
 FVector2D Here=FVector2D(155.,0.);
 bool Board=false, Clean=false;
 int32 Near=-1;
private:
 UPROPERTY() TObjectPtr<class UCameraComponent> Eye;
 UPROPERTY() TArray<TObjectPtr<class UPointLightComponent>> LampLights;
 UPROPERTY() TArray<TObjectPtr<class UStaticMeshComponent>> Lenses;
 UPROPERTY() TObjectPtr<class UMaterialInterface> LitGlass;
 UPROPERTY() TObjectPtr<class USceneComponent> Deck;
 UPROPERTY() TObjectPtr<class UProceduralMeshComponent> Water;
 UPROPERTY() TObjectPtr<class UProceduralMeshComponent> Ripples;
 UPROPERTY() TArray<TObjectPtr<class UProceduralMeshComponent>> Fleet;
 bool SceneReady=false,CheckStartup=false;
 void AnimateHarbor(double Seconds);
 void UpdateTrail();
 void Roam(double Dt);
 FVector2D Move=FVector2D::ZeroVector;
 double Heading=106.,Tilt=-6.,JumpHeight=0.,UpSpeed=0.;
 void Generate();
};
UCLASS()
class JINALOXISLAND_API AIslandHUD : public AHUD
{
 GENERATED_BODY()
public:
 virtual void DrawHUD() override;
};
UCLASS()
class JINALOXISLAND_API AIslandMode : public AGameModeBase
{
 GENERATED_BODY()
public:
 AIslandMode();
};
