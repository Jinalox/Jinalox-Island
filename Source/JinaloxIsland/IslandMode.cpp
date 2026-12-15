#include "IslandMode.h"
#include "Camera/CameraComponent.h"
#include "Components/DirectionalLightComponent.h"
#include "Components/SkyAtmosphereComponent.h"
#include "Components/SkyLightComponent.h"
#include "Components/ExponentialHeightFogComponent.h"
#include "Components/InstancedStaticMeshComponent.h"
#include "Engine/Canvas.h"
#include "Engine/Engine.h"
#include "Engine/StaticMesh.h"
#include "Engine/World.h"
#include "GameFramework/PlayerController.h"
#include "InputCoreTypes.h"
#include "Materials/MaterialInstanceDynamic.h"
#include "Modules/ModuleManager.h"
#include "ProceduralMeshComponent.h"

IMPLEMENT_PRIMARY_GAME_MODULE(FDefaultGameModuleImpl,JinaloxIsland,"JinaloxIsland");

namespace {
FVector2D Ring(int I){
 double A=I*Cape::Pi/6.;
 return FVector2D(std::cos(A),std::sin(A))*Cape::Road;
}
FVector Ground(FVector2D P,double H=0){return FVector(P.X,P.Y,Cape::hill(P.X,P.Y)+H)*100.;}
const TCHAR* Stops[]={TEXT("Harbor"),TEXT("Beacon"),TEXT("Meadow"),TEXT("Cove")};
}
AIslandMode::AIslandMode(){
 DefaultPawnClass=AIslandWalker::StaticClass();
 HUDClass=AIslandHUD::StaticClass();
}
AIslandWalker::AIslandWalker(){
 PrimaryActorTick.bCanEverTick=true;
 Eye=CreateDefaultSubobject<UCameraComponent>(TEXT("Eyes"));
 SetRootComponent(Eye);
 Eye->SetFieldOfView(88.f);
}
void AIslandWalker::BeginPlay(){
 Super::BeginPlay();
 SetActorLocation(Ground(Here,1.68));
 Generate();
}
void AIslandWalker::Generate(){
 // World-space components stay in place when the camera moves.
 AActor* Land=GetWorld()->SpawnActor<AActor>();
 auto* Root=NewObject<USceneComponent>(Land);
 Land->SetRootComponent(Root);Root->RegisterComponent();
 auto Attach=[&](USceneComponent* C){C->SetupAttachment(Root);C->RegisterComponent();};
 auto* Sky=NewObject<USkyAtmosphereComponent>(Land);Attach(Sky);
 auto* Sun=NewObject<UDirectionalLightComponent>(Land);
 Sun->SetMobility(EComponentMobility::Movable);
 Sun->SetRelativeRotation(FRotator(-21.,-58.,0.));
 Sun->SetAtmosphereSunLight(true);
 Sun->SetLightColor(FLinearColor(1.f,.77f,.55f));Sun->SetIntensity(6.f);Attach(Sun);
 auto* Fog=NewObject<UExponentialHeightFogComponent>(Land);
 Fog->SetFogDensity(.014f);Attach(Fog);
 auto* Fill=NewObject<USkyLightComponent>(Land);
 Fill->SetMobility(EComponentMobility::Movable);Fill->SetIntensity(1.1f);Attach(Fill);Fill->RecaptureSky();
 UMaterialInterface* Base=LoadObject<UMaterialInterface>(nullptr,TEXT("/Engine/BasicShapes/BasicShapeMaterial.BasicShapeMaterial"));
 TMap<FString,UMaterialInstanceDynamic*> Pal;
 auto Color=[&](FString Hex)->UMaterialInstanceDynamic*{
  if(auto* Existing=Pal.Find(Hex))return *Existing;
  if(!Base)return nullptr;
  auto* M=UMaterialInstanceDynamic::Create(Base,Land);
  auto C=FLinearColor::FromSRGBColor(FColor::FromHex(Hex));
  M->SetVectorParameterValue(TEXT("Color"),C);
  M->SetVectorParameterValue(TEXT("BaseColor"),C);
  Pal.Add(Hex,M);return M;
 };
 auto* Surface=NewObject<UProceduralMeshComponent>(Land);Attach(Surface);
 TArray<FVector> P,N;TArray<FVector2D> UV;
 TArray<int32> Idx[5];
 constexpr int W=245;
 for(int j=0;j<W;j++)for(int i=0;i<W;i++){
  double X=(i-122)*2.,Y=(j-122)*2.;
  P.Add(Ground({X,Y}));
  UV.Emplace(X*.1,Y*.1);
  N.Add(FVector(Cape::hill(X-1,Y)-Cape::hill(X+1,Y),Cape::hill(X,Y-1)-Cape::hill(X,Y+1),2.).GetSafeNormal());
  if(i==0||j==0)continue;
  double R=std::hypot(X-1,Y-1);
  double Z=Cape::hill(X-1,Y-1);
  int S=std::abs(R-Cape::Road)<4.?0:Z<2.5?1:Z>31.?4:Z>16.?3:2;
  int K=j*W+i;
  Idx[S].Append({K-W-1,K-1,K,K-W-1,K,K-W});
 }
 const TCHAR* Terrain[]={TEXT("E8B994"),TEXT("FFDF9A"),TEXT("82BA54"),TEXT("407C50"),TEXT("69737C")};
 for(int i=0;i<5;i++){
  Surface->CreateMeshSection(i,P,Idx[i],N,UV,TArray<FColor>(),TArray<FProcMeshTangent>(),false);
  Surface->SetMaterial(i,Color(Terrain[i]));
 }
 TMap<FString,UInstancedStaticMeshComponent*> Batches;
 auto Place=[&](FString Shape,FString Hex,FVector Pos,FVector Scale,FRotator Rot=FRotator::ZeroRotator){
  auto*& B=Batches.FindOrAdd(Shape+Hex);
  if(!B){
   B=NewObject<UInstancedStaticMeshComponent>(Land);
   auto Path=FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"),*Shape,*Shape);
   B->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*Path));
   B->SetCollisionEnabled(ECollisionEnabled::NoCollision);
   B->SetMaterial(0,Color(Hex));Attach(B);
  }
  B->AddInstance(FTransform(Rot,Pos,Scale));
 };
 const FString Box=TEXT("Cube"),Ball=TEXT("Sphere"),Pole=TEXT("Cylinder"),Cone=TEXT("Cone");
 Place(Box,TEXT("078CAA"),{0,0,-90},{4200,4200,1.8});
 FRandomStream Rand(182);
 for(int i=0;i<1700;i++){
  FVector2D V(Rand.FRandRange(-206,206),Rand.FRandRange(-206,206));
  double R=V.Size();
  if(R>201||std::abs(R-155)<11||V.X>107||V.Y>176||std::abs(V.Y)<22)continue;
  double H=Rand.FRandRange(2.4f,7.5f);
  Place(Pole,TEXT("75402E"),Ground(V,.33*H),{.34,.34,H*.8});
  Place(Ball,i%2?TEXT("227559"):TEXT("3A9057"),Ground(V,.77*H),{H*.96,H*.87,H*.76});
  Place(Ball,i%3?TEXT("6BA947"):TEXT("98C64B"),Ground(V,.96*H),{H*.73,H*.66,H*.57});
 }
 for(int i=0;i<15;i++){
  double A=(i-7)*.062;
  FVector2D V(143.*cos(A),143.*sin(A));
  double H=i==8?15.:Rand.FRandRange(5.f,8.f);
  auto At=[&](double D,double L,double Z){return Ground(V,Z)+FVector(cos(A)*D-sin(A)*L,sin(A)*D+cos(A)*L,0.)*100.;};
  double Y=FMath::RadiansToDegrees(A);
  FRotator Rot(0,Y,0);
  Place(Box,i%2?TEXT("FFA975"):TEXT("FFE2A5"),At(0,0,H*.5-1),{6.5,7.3,H+2},Rot);
  for(int Sign:{-1,1}){
   Place(Box,i==8?TEXT("197C7B"):TEXT("CC5336"),At(0,Sign*1.92,H+.62),{7.6,4.32,.29},FRotator(0,Y,Sign*21.));
   for(int J=0;J<2;J++){
    Place(Box,TEXT("FFCE60"),At(3.31,Sign*2.,1.55+2.67*J),{.12,1.38,1.68},Rot);
    for(double L:{-.9,.9})Place(Box,TEXT("187673"),At(3.4,Sign*2.+L,1.55+2.67*J),{.12,.38,1.72},Rot);
   }
  }
  Place(Box,TEXT("24435E"),At(3.34,0,1.18),{.2,1.43,2.7},Rot);
  for(int J=-6;J<=6;J++)Place(Box,J%2?TEXT("FFF6D8"):TEXT("C74737"),At(4,J*.47,2.88),{1.65,.47,.09},FRotator(-15.,Y,0));
  if(i==8){
   Place(Pole,TEXT("FFF3BE"),At(3.4,0,11.6),{4.,4.,.25},FRotator(90,Y,0));
   Place(Box,TEXT("283743"),At(3.56,0,12.3),{.11,.15,1.54},Rot);
   Place(Box,TEXT("283743"),At(3.56,.6,11.6),{.11,1.34,.15},Rot);
  }
 }
 for(int i=0;i<12;i++){
  auto V=Ring(i);double Y=i*30.;
  for(double R:{.975,1.025}){
   Place(Pole,TEXT("123D57"),Ground(V*R,2.22),{.21,.21,4.72});
   Place(Ball,TEXT("FFBD33"),Ground(V*R,4.63),{.55,.55,.55});
  }
  Place(Box,i%3==0?TEXT("EA5237"):TEXT("028790"),Ground(V,4.25),{8.14,.24,.51},FRotator(0,Y,0));
 }
 FVector2D Light(0,188);
 for(int j=0;j<5;j++)Place(Pole,j%2?TEXT("F04E33"):TEXT("FFE9CF"),Ground(Light,j*3.6+1.6),{7.-j*.59,7.-j*.59,3.7});
 Place(Pole,TEXT("FFDB68"),Ground(Light,19),{4.2,4.2,2.6});
 Place(Cone,TEXT("EB4326"),Ground(Light,21.4),{6.,6.,2.6});
 for(int j=0;j<21;j++){
  double A=j*Cape::Pi/20;
  Place(Ball,TEXT("54617B"),FVector(-3600,2760*cos(A),4270+2950*sin(A)),{18.,14.,14.});
  Place(Ball,TEXT("599B50"),FVector(-3600,2760*cos(A),4800+2950*sin(A)),{19.,13.,6.});
 }
}

void AIslandWalker::Tick(float DeltaSeconds){
 Super::Tick(DeltaSeconds);
 auto* PC=Cast<APlayerController>(GetController());if(!PC)return;
 double Dt=FMath::Min(.08,double(DeltaSeconds));
 float MX=0,MY=0;PC->GetInputMouseDelta(MX,MY);
 Heading=FRotator::NormalizeAxis(Heading+MX*.145);
 Tilt=FMath::Clamp(Tilt+MY*.145,-82.,82.);
 if(PC->WasInputKeyJustPressed(EKeys::B))Board=!Board;
 if(PC->WasInputKeyJustPressed(EKeys::P))Clean=!Clean;
 if(PC->WasInputKeyJustPressed(EKeys::R)){Here=Ring(0);Heading=90.;Move=FVector2D::ZeroVector;Trip.gate=-1;}
 if(PC->WasInputKeyJustPressed(EKeys::SpaceBar)&&JumpHeight<=0)UpSpeed=Board?5.:3.8;
 UpSpeed-=12.*Dt;JumpHeight=FMath::Max(0.,JumpHeight+UpSpeed*Dt);
 if(JumpHeight<=0)UpSpeed=0;
 double A=FMath::DegreesToRadians(Heading);
 FVector2D Forward(cos(A),sin(A)),Side(-sin(A),cos(A));
 double W=PC->IsInputKeyDown(EKeys::W)-PC->IsInputKeyDown(EKeys::S);
 double D=PC->IsInputKeyDown(EKeys::D)-PC->IsInputKeyDown(EKeys::A);
 FVector2D Wish=(Forward*W+Side*D).GetSafeNormal();
 bool Brake=PC->IsInputKeyDown(EKeys::LeftControl);
 double Speed=Board?14.:(PC->IsInputKeyDown(EKeys::LeftShift)?6.:3.2);
 if(Brake)Wish=FVector2D::ZeroVector;
 double Response=Brake?11.:(Board?(Wish.IsNearlyZero()?.65:3.3):13.);
 Move+=(Wish*Speed-Move)*(1.-exp(-Dt*Response));
 Here+=Move*Dt;
 double Bound=Cape::coast(atan2(Here.Y,Here.X))-8.;
 if(Here.Size()>Bound)Here=Here.GetSafeNormal()*Bound;
 SetActorLocationAndRotation(Ground(Here,1.68+JumpHeight),FRotator(Tilt,Heading,0));
 Eye->SetFieldOfView(PC->IsInputKeyDown(EKeys::RightMouseButton)?52.f:88.f);
 Near=-1;
 for(int I=0;I<12;I++)if((Here-Ring(I)).Size()<5.)Near=I;
 if(Near>=0&&Near%3==0&&PC->WasInputKeyJustPressed(EKeys::E))Trip.collect(Near/3);
 if(Near==0&&PC->WasInputKeyJustPressed(EKeys::T)){Trip.start();Board=true;}
 Trip.tick(Dt,Near);
}
void AIslandHUD::DrawHUD(){
 Super::DrawHUD();
 const auto* W=Cast<AIslandWalker>(GetOwningPawn());
 if(!W||W->Clean||!Canvas||!GEngine)return;
 auto& T=W->Trip;
 float S=FMath::Clamp(Canvas->SizeX/1440.f,.75f,1.9f);
 int N=0;for(int I=0;I<4;I++)N+=(T.stamps>>I)&1;
 auto Line=[&](FString Text,float Y){
  DrawRect(FLinearColor(.01f,.029f,.054f,.81f),23*S,Y,610*S,39*S);
  DrawText(Text,FLinearColor::White,37*S,Y+9*S,GEngine->GetMediumFont(),S);
 };
 Line(FString::Printf(TEXT("CAPE LANTERN    /    %s     |     Passport %d / 4     |     Best %.1f s"),W->Board?TEXT("Skate"):TEXT("Walk"),N,T.best),22*S);
 if(T.gate>0){
  auto D=Ring(T.gate%12)-W->Here;
  double Angle=FRotator::NormalizeAxis(FMath::RadiansToDegrees(atan2(D.Y,D.X))-W->GetActorRotation().Yaw);
  Line(FString::Printf(TEXT("Gate %d / 12    %s %.0f m    |    %.1f seconds"),T.gate,Angle>11?TEXT("Right"):Angle< -11?TEXT("Left"):TEXT("Ahead"),D.Size(),T.elapsed),66*S);
 } else if(W->Near>=0&&W->Near%3==0){
  int I=W->Near/3;
  Line(FString::Printf(TEXT("%s    %s      %s"),Stops[I],T.stamps&(1<<I)?TEXT("Stamped"):TEXT("[E] Stamp passport"),I==0?TEXT("[T] Start time trial"):TEXT("")),66*S);
 } else if(N==4)Line(TEXT("All four stamps found. Return to the harbor for a timed lap."),66*S);
 Line(TEXT("WASD Move   B Board   Ctrl Brake   Space Hop   R Harbor   P Hide HUD"),Canvas->SizeY-64*S);
}
