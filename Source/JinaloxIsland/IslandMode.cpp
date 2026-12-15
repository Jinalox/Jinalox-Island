#include "IslandMode.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Math/RotationMatrix.h"
#include "HarborData.h"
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
#include "Materials/MaterialInterface.h"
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
 Sun->SetRelativeRotation(FRotator(-13.,156.,0.));
 Sun->SetAtmosphereSunLight(true);
 Sun->SetLightColor(FLinearColor(1.f,.68f,.41f));Sun->SetIntensity(6.f);Attach(Sun);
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
 const FString Navy=TEXT("193349");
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
 // Materials and geometry are shared by each mesh section. FBX imports are
 // baked offline so a packaged game never needs editor modules or Blender.
 TMap<FString,Cape::HarborMesh> Buildings;
 for(const TCHAR* Name : {TEXT("Casa00"),TEXT("Casa01"),TEXT("Casa03"),TEXT("Campanile"),TEXT("Beacon")}){
  TArray<uint8> Bytes;
  const FString Path=FPaths::ProjectContentDir()/TEXT("HarborData")/(FString(Name)+TEXT(".jih"));
  Cape::HarborMesh Decoded;
  if(FFileHelper::LoadFileToArray(Bytes,*Path) && Cape::DecodeHarbor(Bytes.GetData(),Bytes.Num(),Decoded))
   Buildings.Add(Name,MoveTemp(Decoded));
  else UE_LOG(LogTemp,Warning,TEXT("Harbor asset missing or invalid: %s"),*Path);
 }
 auto Building=[&](const FString& Name,FVector Origin,double Yaw){
  const auto* Data=Buildings.Find(Name);
  if(!Data)return false;
  auto* Component=NewObject<UProceduralMeshComponent>(Land);
  Component->SetRelativeLocation(Origin);
  Component->SetRelativeRotation(FRotator(0,Yaw,0));
  Component->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Attach(Component);
  int32 Section=0;
  for(const auto& Part:*Data){
   TArray<FVector> Points,Normals;
   TArray<int32> Triangles;
   Points.Reserve(static_cast<int32>(Part.vertices.size()));
   Normals.Reserve(static_cast<int32>(Part.vertices.size()));
   for(const auto& V:Part.vertices){
    Points.Emplace(V.x*.1,V.y*.1,V.z*.1);
    Normals.Add(FVector(V.nx,V.ny,V.nz).GetSafeNormal());
   }
   Triangles.Append(Part.indices.data(),static_cast<int32>(Part.indices.size()));
   Component->CreateMeshSection(Section,Points,Triangles,Normals,TArray<FVector2D>(),TArray<FColor>(),TArray<FProcMeshTangent>(),false);
   Component->SetMaterial(Section++,Color(FColor(Part.red,Part.green,Part.blue).ToHex()));
  }
  return true;
 };
 auto WarmLight=[&](FVector Location,float Power,float Radius){
  auto* Glow=NewObject<UPointLightComponent>(Land);
  Glow->SetMobility(EComponentMobility::Movable);
  Glow->SetRelativeLocation(Location);
  Glow->SetCastShadows(false);
  Glow->SetLightColor(FLinearColor(1.f,.43f,.135f));
  Glow->SetIntensity(Power);
  Glow->SetAttenuationRadius(Radius);
  Attach(Glow);
 };
 auto Polar=[](double Radius,double Angle,double Z){
  return FVector(Radius*std::cos(Angle),Radius*std::sin(Angle),Z)*100.;
 };
 auto Beam=[&](FString Hex,FVector A,FVector B,double Diameter){
  const FVector Axis=B-A;
  Place(Pole,Hex,(A+B)*.5,{Diameter,Diameter,Axis.Size()*.01},FRotationMatrix::MakeFromZ(Axis).Rotator());
 };
 const TCHAR* Homes[]={TEXT("Casa01"),TEXT("Casa03"),TEXT("Casa00"),TEXT("Casa01"),TEXT("Casa00"),TEXT("Casa03"),TEXT("Casa01")};
 for(int i=-7;i<=7;++i){
  const double Angle=i*Cape::HouseStep;
  const double Yaw=FMath::RadiansToDegrees(Angle);
  const bool Tower=i==Cape::TowerSlot;
  const TCHAR* Home=Tower?TEXT("Campanile"):Homes[(i+7)%7];
  const auto Origin=Polar(Cape::HouseRadius,Angle,Cape::QuayHeight-.012);
  if(!Building(Home,Origin,Yaw)){
   Place(Box,TEXT("FCC38E"),Origin+FVector(0,0,350),{5,7,7},FRotator(0,Yaw,0));
  }
  WarmLight(Polar(149.55,Angle,Cape::QuayHeight+2.1),1650.f,470.f);
  if(Tower)WarmLight(Polar(148.9,Angle,Cape::QuayHeight+10.6),3500.f,500.f);
  if(i%2==0){
   // Sagging strings of lamps spanning the promenade above the race gates.
   const double WireAngle=Angle+.009;
   const auto Foot=Polar(161.95,WireAngle,Cape::QuayHeight);
   Beam(Navy,Foot,Foot+FVector(0,0,568),.085);
   FVector Prev=Polar(146.8,WireAngle,Cape::QuayHeight+5.68);
   for(int Bulb=1;Bulb<=15;++Bulb){
    double T=Bulb/15.;
    FVector Next=Polar(146.8+15.15*T,WireAngle,Cape::QuayHeight+5.68-3.7*T*(1.-T));
    Beam(Navy,Prev,Next,.018);
    Place(Ball,TEXT("FFDF85"),Next-FVector(0,0,7),{.114,.114,.16});
    if(Bulb==9)WarmLight(Next-FVector(0,0,20),2050.f,640.f);
    Prev=Next;
   }
  }
 }
 // A continuous paved apron covers the coarse terrain triangles near the shops.
 auto* Apron=NewObject<UProceduralMeshComponent>(Land);
 Attach(Apron);
 auto Pave=[&](int Section,double Inner,double Outer,const TCHAR* Hex){
  TArray<FVector> Strip,Up;
  TArray<int32> Indices;
  for(int i=0;i<=149;++i){
   const double A=(i-74.5)*.0062;
   Strip.Add(Polar(Inner,A,Cape::QuayHeight+.013));
   Strip.Add(Polar(Outer,A,Cape::QuayHeight+.013));
   Up.Add(FVector::UpVector);
   Up.Add(FVector::UpVector);
   int K=i*2;
   if(i)Indices.Append({K-2,K,K+1,K-2,K+1,K-1});
  }
  Apron->CreateMeshSection(Section,Strip,Indices,Up,TArray<FVector2D>(),TArray<FColor>(),TArray<FProcMeshTangent>(),false);
  Apron->SetMaterial(Section,Color(Hex));
 };
 Pave(0,141.5,150.7,TEXT("E9BD96"));
 Pave(1,150.7,150.96,TEXT("FFDFBA"));
 Pave(2,150.96,159.04,TEXT("CD967D"));
 Pave(3,159.04,159.30,TEXT("FFDFBA"));
 Pave(4,159.30,161.78,TEXT("E9BD96"));
 // Coping stones frame a low terraced seawall. The wall reaches below the tide.
 for(int i=-74;i<=74;++i){
  const double A=i*.0062;
  const FRotator Rot(0,FMath::RadiansToDegrees(A),0);
  Place(Box,TEXT("B48673"),Polar(162.35,A,1.52),{1.27,1.015,4.04},Rot);
  Place(Box,i%3?TEXT("FFD6AA"):TEXT("F3C89A"),Polar(162.35,A,3.61),{1.39,.997,.165},Rot);
  if(i%8==0){
   Place(Box,Navy,Polar(162.32,A,3.83),{.34,.34,.34},Rot);
   Place(Box,TEXT("FFD477"),Polar(162.32,A,4.15),{.28,.28,.36},Rot);
   Place(Box,Navy,Polar(162.32,A,4.37),{.43,.43,.09},Rot);
   WarmLight(Polar(161.82,A,4.14),600.f,290.f);
  }
 }
 // Small sailboats moored in the carved inlet. Sailcloth is double-sided.
 auto* Sails=NewObject<UProceduralMeshComponent>(Land);
 Attach(Sails);
 TArray<FVector> Cloth;
 TArray<int32> Faces;
 for(int i=-3;i<=3;++i){
  double A=i*.119+.048;
  FVector Center=Polar(176.+(i%2==0?9.:0.),A,.05);
  const FRotator Rotation(0,FMath::RadiansToDegrees(A)+63.+i*11.,0);
  auto Local=[&](double Along,double Up){return Center+Rotation.RotateVector(FVector(Along*100,0,Up*100));};
  Place(Ball,i%2?TEXT("B63229"):TEXT("086993"),Center,{7.7,2.41,1.22},Rotation);
  Place(Ball,TEXT("FFF2D6"),Local(0,.37),{7.18,2.24,.82},Rotation);
  Beam(Navy,Local(0,.61),Local(0,9.25),.085);
  Beam(Navy,Local(-3.53,.41),Local(0,8.92),.024);
  for(int Sign:{-1,1}){
   int32 K=Cloth.Num();
   Cloth.Add(Local(.14*Sign,1.31));
   Cloth.Add(Local(3.08*Sign,1.31));
   Cloth.Add(Local(.14*Sign,Sign==1?8.73:7.82));
   Faces.Append({K,K+1,K+2,K,K+2,K+1});
  }
 }
 Sails->CreateMeshSection(0,Cloth,Faces,TArray<FVector>(),TArray<FVector2D>(),TArray<FColor>(),TArray<FProcMeshTangent>(),false);
 Sails->SetMaterial(0,Color(TEXT("FFF1D4")));
 for(int i=0;i<12;i++){
  auto V=Ring(i);double Y=i*30.;
  for(double R:{.975,1.025}){
   Place(Pole,TEXT("123D57"),Ground(V*R,2.22),{.21,.21,4.72});
   Place(Ball,TEXT("FFBD33"),Ground(V*R,4.63),{.55,.55,.55});
  }
  Place(Box,i%3==0?TEXT("EA5237"):TEXT("028790"),Ground(V,4.25),{8.14,.24,.51},FRotator(0,Y,0));
 }
 const FVector BeaconBase=Ground(FVector2D(0,Cape::BeaconY),-.83);
 if(!Building(TEXT("Beacon"),BeaconBase,0))
  Place(Pole,TEXT("FFEDC2"),BeaconBase+FVector(0,0,730),{5,5,15});
 WarmLight(BeaconBase+FVector(0,0,1590),6800.f,950.f);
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
 if(PC->WasInputKeyJustPressed(EKeys::R)){Here=Ring(0);Heading=106.;Move=FVector2D::ZeroVector;Trip.gate=-1;}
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
 const auto Previous=Here;
 Here+=Move*Dt;
 Cape::KeepOutOfHarborWalls(Here.X,Here.Y);
 // Stop at the cove shoulders without snapping an approaching player inland.
 if((Here-Previous).Size()>1.7 || Cape::hill(Here.X,Here.Y)<.15){
  Here=Previous;
  Move=FVector2D::ZeroVector;
 }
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
