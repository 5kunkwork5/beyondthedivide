#include "RTS2D/RTS2DCameraPawn.h"

#include "Camera/CameraComponent.h"
#include "Components/SceneComponent.h"
#include "EngineUtils.h"
#include "RTS2D/RTS2DBoard.h"

ARTS2DCameraPawn::ARTS2DCameraPawn()
{
	PrimaryActorTick.bCanEverTick = false;

	Root = CreateDefaultSubobject<USceneComponent>(TEXT("Root"));
	SetRootComponent(Root);

	Camera = CreateDefaultSubobject<UCameraComponent>(TEXT("Camera"));
	Camera->SetupAttachment(Root);
	Camera->SetRelativeRotation(FRotator(-90.f, 0.f, 0.f));
	Camera->SetProjectionMode(ECameraProjectionMode::Orthographic);
	Camera->SetOrthoWidth(DefaultOrthoWidth);
	Camera->bUsePawnControlRotation = false;

	bUseControllerRotationYaw = false;
	bUseControllerRotationPitch = false;
	bUseControllerRotationRoll = false;
}

void ARTS2DCameraPawn::BeginPlay()
{
	Super::BeginPlay();
	HomeLocation = GetActorLocation();
	Camera->SetOrthoWidth(FMath::Clamp(DefaultOrthoWidth, MinOrthoWidth, MaxOrthoWidth));
}

float ARTS2DCameraPawn::GetOrthoWidth() const
{
	return Camera ? Camera->OrthoWidth : DefaultOrthoWidth;
}

void ARTS2DCameraPawn::PanLocal(const FVector2D& Pan, float DeltaSeconds)
{
	if (Pan.IsNearlyZero())
	{
		return;
	}

	FVector Right = Camera ? Camera->GetRightVector() : FVector(0.f, 1.f, 0.f);
	FVector Up = Camera ? Camera->GetUpVector() : FVector(1.f, 0.f, 0.f);
	Right.Z = 0.f;
	Up.Z = 0.f;
	Right.Normalize();
	Up.Normalize();

	const float Scale = PanSpeed * DeltaSeconds * (GetOrthoWidth() / DefaultOrthoWidth);
	const FVector Delta = (Right * Pan.X + Up * Pan.Y) * Scale;
	SetActorLocation(GetActorLocation() + Delta);
	ClampToBoard();
}

void ARTS2DCameraPawn::AddZoom(float Delta)
{
	if (FMath::IsNearlyZero(Delta) || !Camera)
	{
		return;
	}

	Camera->SetOrthoWidth(FMath::Clamp(Camera->OrthoWidth - Delta * 600.f, MinOrthoWidth, MaxOrthoWidth));
	ClampToBoard();
}

void ARTS2DCameraPawn::ResetView()
{
	SetActorLocation(HomeLocation);
	if (Camera)
	{
		Camera->SetOrthoWidth(FMath::Clamp(DefaultOrthoWidth, MinOrthoWidth, MaxOrthoWidth));
	}
	ClampToBoard();
}

void ARTS2DCameraPawn::FocusOn(const FVector& WorldLocation)
{
	const FVector Current = GetActorLocation();
	SetActorLocation(FVector(WorldLocation.X, WorldLocation.Y, Current.Z));
	ClampToBoard();
}

ARTS2DBoard* ARTS2DCameraPawn::FindBoard() const
{
	for (TActorIterator<ARTS2DBoard> It(GetWorld()); It; ++It)
	{
		return *It;
	}
	return nullptr;
}

void ARTS2DCameraPawn::ClampToBoard()
{
	const ARTS2DBoard* Board = FindBoard();
	if (!Board)
	{
		return;
	}

	const FVector2D Half = Board->GetHalfExtentXY();
	const FVector BoardOrigin = Board->GetActorLocation();
	const float HalfView = GetOrthoWidth() * 0.5f;
	const float MaxX = FMath::Max(0.f, Half.X - HalfView);
	const float MaxY = FMath::Max(0.f, Half.Y - HalfView);

	FVector Location = GetActorLocation();
	Location.X = FMath::Clamp(Location.X, BoardOrigin.X - MaxX, BoardOrigin.X + MaxX);
	Location.Y = FMath::Clamp(Location.Y, BoardOrigin.Y - MaxY, BoardOrigin.Y + MaxY);
	SetActorLocation(Location);
}
