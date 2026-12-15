#include "IslandMode.h"
#include "Camera/CameraComponent.h"
#include "Components/PointLightComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Misc/FileHelper.h"
#include "Misc/Paths.h"
#include "Math/RotationMatrix.h"
#include "HarborData.h"
#include "CoastalArt.h"
#include "Misc/CommandLine.h"
#include "Misc/Parse.h"
#include "HAL/PlatformMisc.h"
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
FVector2D SiteXY(Cape::Site S){return {S.x,S.y};}
const TCHAR* LampNames[]={TEXT("Beacon Bluff"),TEXT("Wind Arch"),TEXT("Tide Garden")};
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
 CheckStartup=FParse::Param(FCommandLine::Get(),TEXT("IslandSmoke"));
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
  if(X-1<-41 && X-1>-151 && std::abs(Y-1)<8.)S=0;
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
 // Build each mesh once. Bucket by paint and reverse the winding at the
 // Unreal boundary so the C++ inspection mesh and the game share normals.
 auto MarineMesh=[&](const Cape::Marine::Mesh& Model){
  auto* Part=NewObject<UProceduralMeshComponent>(Land);
  Part->SetMobility(EComponentMobility::Movable);
  Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Attach(Part);
  struct FPaintBatch {
   TArray<FVector> Vertices,Normals;
   TArray<int32> Indices;
  };
  TMap<uint32,FPaintBatch> Groups;
  for(const auto& Face:Model){
   const auto Cross=Cape::Marine::normal(Face);
   const auto Normal=FVector(Cross.x,Cross.y,Cross.z).GetSafeNormal(1.e-20);
   auto& Group=Groups.FindOrAdd(Face.paint);
   const int32 K=Group.Vertices.Num();
   for(const auto& V:{Face.a,Face.b,Face.c}){
    Group.Vertices.Emplace(V.x*100.,V.y*100.,V.z*100.);
    Group.Normals.Add(Normal);
   }
   Group.Indices.Append({K,K+2,K+1});
  }
  int32 Section=0;
  for(const auto& Pair:Groups){
   const auto& Batch=Pair.Value;
   Part->CreateMeshSection(Section,Batch.Vertices,Batch.Indices,Batch.Normals,
     TArray<FVector2D>(),TArray<FColor>(),TArray<FProcMeshTangent>(),false);
   Part->SetMaterial(Section++,Color(FString::Printf(TEXT("%06X"),Pair.Key)));
  }
  return Part;
 };
 Water=MarineMesh(Cape::Marine::ocean());
 Water->SetCastShadow(false);
 Ripples=MarineMesh(Cape::Marine::glints());
 Ripples->SetCastShadow(false);
 for(int Slot=0;Slot<Cape::Marine::FleetSize;++Slot)
  Fleet.Add(MarineMesh(Cape::Marine::cutter(Slot)));
 AnimateHarbor(0.);
 FRandomStream Rand(182);
 for(int i=0;i<1700;i++){
  FVector2D V(Rand.FRandRange(-206,206),Rand.FRandRange(-206,206));
  double R=V.Size();
  if(R>201||std::abs(R-155)<11||V.X>107||V.Y>176||std::abs(V.Y)<22)continue;
  bool InGlade=false;
  for(const auto& Lamp:Cape::Lamps)if((V-SiteXY(Lamp)).Size()<9.)InGlade=true;
  if(InGlade)continue;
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
 int32 PlacedBuildings=0;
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
  ++PlacedBuildings;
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
  return Glow;
 };
 auto Polar=[](double Radius,double Angle,double Z){
  return FVector(Radius*std::cos(Angle),Radius*std::sin(Angle),Z)*100.;
 };
 auto Beam=[&](FString Hex,FVector A,FVector B,double Diameter){
  const FVector Axis=B-A;
  Place(Pole,Hex,(A+B)*.5,{Diameter,Diameter,Axis.Size()*.01},FRotationMatrix::MakeFromZ(Axis).Rotator());
 };
 // A separate root keeps the deck level when the player looks down.
 Deck=NewObject<USceneComponent>(Land);
 Attach(Deck);
 auto BoardPart=[&](FString Shape,FString Paint,FVector Offset,FVector Size,FRotator Turn){
  auto* Part=NewObject<UStaticMeshComponent>(Land);
  auto Path=FString::Printf(TEXT("/Engine/BasicShapes/%s.%s"),*Shape,*Shape);
  Part->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,*Path));
  Part->SetMaterial(0,Color(Paint));
  Part->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Part->SetupAttachment(Deck);
  Part->SetRelativeTransform(FTransform(Turn,Offset,Size));
  Part->RegisterComponent();
 };
 BoardPart(Box,TEXT("F3AE59"),{0,0,9},{.67,.235,.023},FRotator::ZeroRotator);
 BoardPart(Box,Navy,{0,0,10.4},{.67,.234,.008},FRotator::ZeroRotator);
 for(int End:{-1,1}){
  BoardPart(Ball,TEXT("E95B44"),{End*34.,0,11},{.25,.235,.035},FRotator(End*12.,0,0));
  BoardPart(Box,TEXT("FFE097"),{End*27.,0,10.9},{.027,.235,.005},FRotator::ZeroRotator);
  for(int SideSign:{-1,1})
   BoardPart(Pole,TEXT("FFD57E"),{End*23.,SideSign*9.,4.5},{.078,.078,.042},FRotator(0,0,90));
 }
 Deck->SetVisibility(false,true);
 // Brass studs mark the alley from the post to the inland trail.
 for(int i=0;i<=10;++i){
  const auto Way=SiteXY(Cape::Alley(140.+i));
  Place(Pole,TEXT("FFCF52"),Ground(Way,.021),{.26,.26,.022});
 }
 // Nell, the harbor postmaster, faces the arrival gate from a coral parcel box.
 const FVector Mail=Ground(SiteXY(Cape::Post));
 const FRotator Face(0,-45,0);
 auto Perch=[&](double X,double Y,double Z){return Mail+Face.RotateVector(FVector(X,Y,Z));};
 Place(Box,TEXT("D54939"),Perch(0,0,49),{.69,.72,.98},Face);
 Place(Box,Navy,Perch(0,0,100),{.79,.81,.08},Face);
 Place(Box,TEXT("FFDC88"),Perch(35,0,74),{.04,.54,.14},Face);
 Place(Box,Navy,Perch(38,0,74),{.04,.41,.06},Face);
 Place(Ball,TEXT("FFF9DF"),Perch(0,0,129),{.67,.53,.56},Face);
 Place(Ball,TEXT("FFF9DF"),Perch(17,0,158),{.46,.46,.46});
 Place(Ball,TEXT("FFA72B"),Perch(42,0,155),{.28,.19,.11},Face);
 for(int Sign:{-1,1}){
  Place(Ball,Navy,Perch(34,Sign*13,161),{.066,.066,.08});
  Place(Ball,TEXT("6C99A9"),Perch(-9,Sign*22,132),{.62,.15,.31},Face);
 }
 Place(Pole,Navy,Perch(18,0,179),{.39,.39,.14});
 Place(Ball,Navy,Perch(33,0,175),{.37,.38,.04},Face);
 Place(Ball,TEXT("FFCE59"),Perch(38,0,181),{.069,.07,.07});
 // Lantern posts. Each lens and light is independent of the shared scenery batches.
 for(int i=0;i<Cape::LampCount;++i){
  const FVector Foot=Ground(SiteXY(Cape::Lamps[i]));
  auto At=[&](double Z){return Foot+FVector(0,0,Z);};
  Place(Pole,TEXT("B67B50"),At(8),{1.8,1.8,.62});
  Place(Pole,Navy,At(149),{.22,.22,2.6});
  Place(Pole,TEXT("FFD580"),At(264),{.46,.46,.16});
  Place(Pole,Navy,At(279),{1.08,1.08,.16});
  Place(Cone,TEXT("D54939"),At(405),{1.72,1.72,.67});
  Place(Ball,TEXT("FFD580"),At(441),{.23,.23,.23});
  for(int j=0;j<4;++j){
   double A=j*Cape::Pi*.5;
   Place(Pole,Navy,At(330)+FVector(46*cos(A),46*sin(A),0),{.055,.055,.94});
  }
  auto* Lens=NewObject<UStaticMeshComponent>(Land);
  Lens->SetStaticMesh(LoadObject<UStaticMesh>(nullptr,TEXT("/Engine/BasicShapes/Sphere.Sphere")));
  Lens->SetCollisionEnabled(ECollisionEnabled::NoCollision);
  Lens->SetRelativeLocation(At(330));
  Lens->SetRelativeScale3D(FVector(.9,.9,1.02));
  Lens->SetMaterial(0,Color(TEXT("499CA5")));
  Attach(Lens);
  Lenses.Add(Lens);
  LampLights.Add(WarmLight(At(330),0.f,760.f));
 }
 LitGlass=Color(TEXT("FFF099"));
 // Gate pairs alternate colors. The center of each pair matches the scoring plane.
 for(int i=0;i<Cape::FlagCount;++i){
  const Cape::Site Mark=Cape::Flags[i];
  const FString Paint=i==Cape::FlagCount-1?TEXT("FFCE59"):i%2?TEXT("049EAE"):TEXT("F04A3B");
  for(int Sign:{-1,1}){
   const FVector Foot=Ground({Mark.x,Mark.y+Sign*Cape::Opening});
   Place(Pole,Navy,Foot+FVector(0,0,135),{.105,.105,3.25});
   Place(Ball,Paint,Foot+FVector(0,0,302),{.27,.27,.27});
   for(int Band=0;Band<4;Band++){
    Place(Box,Band==2?TEXT("FFF5C6"):Paint,Foot+FVector(0,Sign*34,271-26*Band),{.08,.68,.26});
   }
  }
 }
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
 SceneReady=Base && Buildings.Num()==5 && PlacedBuildings==16 && Deck && Eye
    && LampLights.Num()==Cape::LampCount && Lenses.Num()==Cape::LampCount
    && Fleet.Num()==Cape::Marine::FleetSize && Water->GetNumSections()>=7 && Ripples->GetNumSections()>0;
 UE_LOG(LogTemp,Display,TEXT("Cape Lantern scene %s | %d assets, %d buildings, %d boats, %d lanterns"),
        SceneReady?TEXT("ready"):TEXT("incomplete"),Buildings.Num(),PlacedBuildings,Fleet.Num(),LampLights.Num());
}

void AIslandWalker::AnimateHarbor(double Seconds){
 const double Tide=Cape::Marine::tide(Seconds)*100.;
 Water->SetRelativeLocation(FVector(0,0,Tide));
 Ripples->SetRelativeLocation(FVector(48.*sin(.73*Seconds),85.*sin(.51*Seconds),Tide));
 for(int32 i=0;i<Fleet.Num();++i){
  const auto Pose=Cape::Marine::mooring(i,Seconds);
  Fleet[i]->SetRelativeLocationAndRotation(
    FVector(Pose.location.x,Pose.location.y,Pose.location.z)*100.,
    FRotator(Pose.pitch,Pose.yaw,Pose.roll));
 }
}

void AIslandWalker::UpdateTrail(){
 const Cape::Site Pos={Here.X,Here.Y};
 if(Trail.talk(Pos)){
  Notice=Trail.delivered?TEXT("Nell: The boats are home! You earned the Lamplighter badge.")
                        :TEXT("Nell: Help the boats find home. Light all three lanterns!");
  NoticeTime=4.;
  return;
 }
 const int Lit=Trail.light(Pos);
 if(Lit<0)return;
 Lenses[Lit]->SetMaterial(0,LitGlass);
 LampLights[Lit]->SetIntensity(4200.f);
 Notice=Lit==Cape::Summit?TEXT("Wind Arch lit! Press F to line up for the downhill.")
                         :FString::Printf(TEXT("%s lit!   %d / 3 lanterns"),LampNames[Lit],Trail.count());
 NoticeTime=3.;
}

void AIslandWalker::Roam(double Dt){
 auto* PC=Cast<APlayerController>(GetController());
 if(!PC)return;
 float MX=0,MY=0;PC->GetInputMouseDelta(MX,MY);
 Heading=FRotator::NormalizeAxis(Heading+MX*.145);
 Tilt=FMath::Clamp(Tilt+MY*.145,-82.,82.);
 if(PC->WasInputKeyJustPressed(EKeys::B))Board=!Board;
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
 if(Board && !Brake && JumpHeight==0.){
  auto Height=[&](double X,double Y){return Cape::hill(Here.X+X,Here.Y+Y);};
  Move.X+=Dt*Cape::SlopeImpulse(Height(-1,0),Height(1,0));
  Move.Y+=Dt*Cape::SlopeImpulse(Height(0,-1),Height(0,1));
 }
 const auto Previous=Here;
 Here+=Move*Dt;
 Cape::KeepOutOfHarborWalls(Here.X,Here.Y);
 if((Here-Previous).Size()>1.7 || Cape::hill(Here.X,Here.Y)<.15){
  Here=Previous;
  Move=FVector2D::ZeroVector;
 }
 double Bound=Cape::coast(atan2(Here.Y,Here.X))-8.;
 if(Here.Size()>Bound)Here=Here.GetSafeNormal()*Bound;
 SpeedKmh=Dt>0.?(Here-Previous).Size()*3.6/Dt:0.;
 Near=-1;
 for(int I=0;I<12;I++)if((Here-Ring(I)).Size()<5.)Near=I;
 if(Near>=0&&Near%3==0&&PC->WasInputKeyJustPressed(EKeys::E))Trip.collect(Near/3);
 if(Near==0&&PC->WasInputKeyJustPressed(EKeys::T)){
  Trip.start();Board=true;NoticeTime=0.;
 }
 if(Trip.gate<0 && PC->WasInputKeyJustPressed(EKeys::Q))UpdateTrail();
 Trip.tick(Dt,Near);
}

void AIslandWalker::Tick(float DeltaSeconds){
 Super::Tick(DeltaSeconds);
 AnimateHarbor(GetWorld()->GetTimeSeconds());
 if(CheckStartup && GetController()){
  CheckStartup=false;
  const bool Passed=SceneReady && IsLocallyControlled() && !GetActorLocation().ContainsNaN()
                  && (Here-Ring(0)).Size()<1.;
  UE_LOG(LogTemp,Display,TEXT("ISLAND_SMOKE_%s"),Passed?TEXT("PASS"):TEXT("FAIL"));
  FPlatformMisc::RequestExit(false,TEXT("JinaloxIsland.Smoke"));
  return;
 }
 auto* PC=Cast<APlayerController>(GetController());if(!PC)return;
 const double Dt=FMath::Min(.08,double(DeltaSeconds));
 NoticeTime-=DeltaSeconds;
 if(PC->WasInputKeyJustPressed(EKeys::P))Clean=!Clean;
 const bool ReturnHome=PC->WasInputKeyJustPressed(EKeys::R);
 const bool Stage=!ReturnHome && Trip.gate<0 && Trail.burning(Cape::Summit)
                  && PC->WasInputKeyJustPressed(EKeys::F);
 if(ReturnHome || Stage){
  Run.reset();
  Move=FVector2D::ZeroVector;
  Near=-1;
  JumpHeight=UpSpeed=NoticeTime=SpeedKmh=0.;
  if(ReturnHome){
   Here=Ring(0);Heading=106.;Tilt=-6.;Trip.gate=-1;Near=0;
  }else{
   Run.stage();Board=true;
  }
 }
 double Bank=0.;
 if(Run.active()){
  const int Steer=PC->IsInputKeyDown(EKeys::A)-PC->IsInputKeyDown(EKeys::D);
  // Require a fresh push after staging, even when arriving with W held.
  Run.ride(DeltaSeconds,!Stage && PC->WasInputKeyJustPressed(EKeys::W),Steer,PC->IsInputKeyDown(EKeys::LeftControl));
  Here=SiteXY(Run.pos);
  Heading=180.;
  const double Drop=Cape::hill(Here.X,Here.Y)-Cape::hill(Here.X-10.,Here.Y);
  Tilt=FMath::RadiansToDegrees(atan2(-Drop,10.))-5.;
  Bank=-Run.side*.42;
  SpeedKmh=Run.speed*3.6;
  if(!Run.active()){
   Move=FVector2D(-Run.speed,Run.side);
   NoticeTime=6.;
   Notice=FString::Printf(TEXT("%s   %.2f s   |   +%d s   |   Best %.2f s   [F] Retry"),
    Run.missed==0?TEXT("Clean sweep!"):TEXT("Finish"),Run.score(),Run.missed*Cape::Penalty,Run.best);
  }
 }else if(!ReturnHome)Roam(Dt);
 SetActorLocationAndRotation(Ground(Here,1.68+JumpHeight),FRotator(Tilt,Heading,Bank));
 if(Deck->IsVisible()!=Board)Deck->SetVisibility(Board,true);
 if(Board){
  const double Rad=FMath::DegreesToRadians(Heading);
  const FVector2D Nose(cos(Rad),sin(Rad)),Right(-sin(Rad),cos(Rad));
  auto Slope=[&](FVector2D Axis){
   auto Ahead=Here+Axis*.5,Behind=Here-Axis*.5;
   return FMath::RadiansToDegrees(atan(Cape::hill(Ahead.X,Ahead.Y)-Cape::hill(Behind.X,Behind.Y)));
  };
  Deck->SetWorldLocationAndRotation(Ground(Here,JumpHeight+.035),FRotator(Slope(Nose),Heading,-Slope(Right)));
 }
 const bool Zoom=!Run.active() && PC->IsInputKeyDown(EKeys::RightMouseButton);
 Eye->SetFieldOfView(Zoom?52.f:88.f+float(FMath::Min(SpeedKmh*.1,7.)));
}

void AIslandHUD::DrawHUD(){
 Super::DrawHUD();
 const auto* W=Cast<AIslandWalker>(GetOwningPawn());
 if(!W||W->Clean||!Canvas||!GEngine)return;
 const auto& T=W->Trip;
 const auto& Trail=W->Trail;
 const auto& Run=W->Run;
 float S=FMath::Clamp(Canvas->SizeX/1440.f,.62f,1.9f);
 int N=0;for(int I=0;I<4;I++)N+=(T.stamps>>I)&1;
 auto Line=[&](FString Text,float Y){
  DrawRect(FLinearColor(.01f,.029f,.054f,.81f),23*S,Y,700*S,39*S);
  DrawText(Text,FLinearColor::White,37*S,Y+9*S,GEngine->GetMediumFont(),S);
 };
 auto Bearing=[&](FVector2D Target){
  auto D=Target-W->Here;
  double Angle=FRotator::NormalizeAxis(FMath::RadiansToDegrees(atan2(D.Y,D.X))-W->GetActorRotation().Yaw);
  if(FMath::Abs(Angle)<3.)return FString::Printf(TEXT("Ahead %.0f m"),D.Size());
  return FString::Printf(TEXT("%s %.0f deg   %.0f m"),Angle>0?TEXT("Right"):TEXT("Left"),FMath::Abs(Angle),D.Size());
 };
 if(Run.active()){
  Line(FString::Printf(TEXT("WIND ARCH    /    %.2f s     |     %d clean in a row     |     %.0f km/h"),Run.score(),Run.streak,W->SpeedKmh),22*S);
  const auto Goal=Cape::Flags[Run.passed];
  const double Shift=Goal.y-Run.pos.y;
  Line(FString::Printf(TEXT("Gate %d / %d     %s    %.0f m     |     Misses %d  (+%d s)"),
    Run.passed+1,Cape::FlagCount,Shift>1.?TEXT("Left"):Shift< -1.?TEXT("Right"):TEXT("Straight"),
    Run.pos.x-Goal.x,Run.missed,Run.missed*Cape::Penalty),66*S);
  if(Run.phase==Cape::Heat::Ready)Line(TEXT("[W] Push off. Thread the flags for a speed boost."),110*S);
  Line(TEXT("A / D Carve    Ctrl Slow    F Restart    R Leave"),Canvas->SizeY-64*S);
  return;
 }
 Line(FString::Printf(TEXT("%s   /   %s   %.0f km/h    |    Passport %d / 4    |    Lap best %.1f s"),
  Trail.delivered?TEXT("LAMPLIGHTER"):TEXT("CAPE LANTERN"),W->Board?TEXT("Skate"):TEXT("Walk"),W->SpeedKmh,N,T.best),22*S);
 if(T.gate>0){
  Line(FString::Printf(TEXT("Gate %d / 12    %s    |    %.1f seconds"),T.gate,*Bearing(Ring(T.gate%12)),T.elapsed),66*S);
 }else{
  const Cape::Site Here={W->Here.X,W->Here.Y};
  if(!Trail.delivered){
   int I=Trail.next(Here);
   const auto Target=I<0?Cape::Post:Cape::Lamps[I];
   const auto Way=Cape::Guide(Here,Target);
   const bool ViaAlley=Cape::Distance(Way,Target)>.01;
   const FString Action=Cape::Distance(Here,Target)<=Cape::Reach
    ?FString(I<0?TEXT("[Q] Talk to Nell"):TEXT("[Q] Light lantern")):Bearing(SiteXY(Way));
   Line(FString::Printf(TEXT("Lantern Trail  %d / 3    |    %s    %s"),Trail.count(),ViaAlley?TEXT("Brass alley"):I<0?TEXT("Harbor post"):LampNames[I],*Action),66*S);
  }
  if(W->Near>=0&&W->Near%3==0){
   int I=W->Near/3;
   Line(FString::Printf(TEXT("%s    %s      %s"),Stops[I],T.stamps&(1<<I)?TEXT("Stamped"):TEXT("[E] Stamp passport"),I==0?TEXT("[T] Start time trial"):TEXT("")),110*S);
  }
  if(W->NoticeTime>0.)Line(W->Notice,154*S);
  if(Trail.burning(Cape::Summit))Line(FString::Printf(TEXT("[F] Wind Arch downhill    |    Best %.2f s"),Run.best),Canvas->SizeY-108*S);
 }
 Line(TEXT("WASD Move   B Board   Ctrl Brake   Space Hop   R Harbor   P Hide HUD"),Canvas->SizeY-64*S);
}
