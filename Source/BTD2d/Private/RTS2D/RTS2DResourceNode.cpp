#include "RTS2D/RTS2DResourceNode.h"

#include "Components/SceneComponent.h"
#include "Components/StaticMeshComponent.h"
#include "Components/SphereComponent.h"
#include "Engine/StaticMesh.h"
#include "RTS2D/RTS2DLog.h"
#include "RTS2D/RTS2DVisuals.h"
#include "UObject/ConstructorHelpers.h"

ARTS2DResourceNode::ARTS2DResourceNode()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	Body = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("Body"));
	Body->SetupAttachment(Root);
	Body->SetRelativeLocation(FVector(0.f, 0.f, 5.f));
	Body->SetCollisionEnabled(ECollisionEnabled::NoCollision);
	Body->SetGenerateOverlapEvents(false);
	Body->SetCastShadow(false);

	static ConstructorHelpers::FObjectFinder<UStaticMesh> PlaneMesh(TEXT("/Engine/BasicShapes/Plane.Plane"));
	if (PlaneMesh.Succeeded())
	{
		Body->SetStaticMesh(PlaneMesh.Object);
	}

	PickSphere = CreateDefaultSubobject<USphereComponent>(TEXT("PickSphere"));
	PickSphere->SetupAttachment(Root);
	PickSphere->InitSphereRadius(150.f);
	PickSphere->SetCollisionEnabled(ECollisionEnabled::QueryOnly);
	PickSphere->SetCollisionObjectType(ECC_Pawn);
	PickSphere->SetCollisionResponseToAllChannels(ECR_Block);
	PickSphere->SetGenerateOverlapEvents(false);

	bReplicates = true;
}

void ARTS2DResourceNode::BeginPlay()
{
	Super::BeginPlay();
	RTS2DVisuals::ApplySprite(Body, BodyTexture, this, BodySize);
	UE_LOG(LogRTS2D, Log, TEXT("RTS2D: resource node with %d %s"), Amount, *Resource.ToString());
}

int32 ARTS2DResourceNode::Extract(int32 Want)
{
	if (!HasAuthority() || Amount <= 0 || Want <= 0)
	{
		return 0;
	}

	const int32 Taken = FMath::Min(Want, Amount);
	Amount -= Taken;
	UE_LOG(LogRTS2D, Log, TEXT("RTS2D: node extracted %d (%d left)"), Taken, Amount);
	return Taken;
}
