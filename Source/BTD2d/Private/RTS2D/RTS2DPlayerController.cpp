#include "RTS2D/RTS2DPlayerController.h"
#include "RTS2D/RTS2DPlayerState.h"

#include "Blueprint/UserWidget.h"
#include "Components/Button.h"
#include "EngineUtils.h"
#include "Engine/Texture2D.h"
#include "InputCoreTypes.h"
  #include "Kismet/GameplayStatics.h"
#include "Kismet/KismetSystemLibrary.h"
  #include "RTS2D/RTS2DBoard.h"
#include "RTS2D/RTS2DBuilding.h"
#include "RTS2D/RTS2DCameraPawn.h"
#include "RTS2D/RTS2DHUD.h"
#include "RTS2D/RTS2DLog.h"
  #include "RTS2D/RTS2DPathGrid.h"
#include "RTS2D/RTS2DResourceNode.h"
#include "RTS2D/RTS2DUnit.h"

static bool RTS2DIsWorkerUnit(const ARTS2DUnit* Unit, const ARTS2DPlayerState* PS)
{
	if (!IsValid(Unit))
	{
		return false;
	}
	if (Unit->GetDefRow().ToString().Contains(TEXT("Worker")))
	{
		return true;
	}
	if (PS)
	{
		FRTS2DFactionUnitDef UnitDef;
		if (ARTS2DPlayerState::LookupFactionUnit(PS->GetFaction(), Unit->GetUnitId(), UnitDef))
		{
			return UnitDef.bIsWorker;
		}
	}
	return false;
}

ARTS2DPlayerController::ARTS2DPlayerController()
{
	bShowMouseCursor = true;
	bEnableClickEvents = true;
	bEnableMouseOverEvents = true;
	DefaultMouseCursor = EMouseCursor::Default;
}

void ARTS2DPlayerController::BeginPlay()
{
	Super::BeginPlay();

	SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false));
	CameraPawn = Cast<ARTS2DCameraPawn>(GetPawn());

	bAwaitingFaction = false;
	if (FactionSelectWidgetClass)
	{
		FactionSelectWidget = CreateWidget<UUserWidget>(this, FactionSelectWidgetClass);
		if (FactionSelectWidget)
		{
			FactionSelectWidget->AddToViewport(100);
			bAwaitingFaction = true;
			BindFactionButtons();
		}
	}

	UE_LOG(LogRTS2D, Log, TEXT("RTS2D: controller ready on %s"), CameraPawn ? TEXT("camera pawn") : TEXT("no camera pawn"));
}

void ARTS2DPlayerController::BindFactionButtons()
{
	if (!FactionSelectWidget)
	{
		return;
	}

	if (UButton* Button = Cast<UButton>(FactionSelectWidget->GetWidgetFromName(TEXT("BtnArtifact"))))
	{
		Button->OnPressed.AddDynamic(this, &ARTS2DPlayerController::HandleFactionArtifact);
	}
	if (UButton* Button = Cast<UButton>(FactionSelectWidget->GetWidgetFromName(TEXT("BtnSporocae"))))
	{
		Button->OnPressed.AddDynamic(this, &ARTS2DPlayerController::HandleFactionSporocae);
	}
	if (UButton* Button = Cast<UButton>(FactionSelectWidget->GetWidgetFromName(TEXT("BtnReptiloid"))))
	{
		Button->OnPressed.AddDynamic(this, &ARTS2DPlayerController::HandleFactionReptiloid);
	}
	if (UButton* Button = Cast<UButton>(FactionSelectWidget->GetWidgetFromName(TEXT("BtnSydonian"))))
	{
		Button->OnPressed.AddDynamic(this, &ARTS2DPlayerController::HandleFactionSydonian);
	}
}

void ARTS2DPlayerController::HandleFactionArtifact()
{
	ChooseFaction(ERTS2DFaction::Artifact);
}

void ARTS2DPlayerController::HandleFactionSporocae()
{
	ChooseFaction(ERTS2DFaction::Sporocae);
}

void ARTS2DPlayerController::HandleFactionReptiloid()
{
	ChooseFaction(ERTS2DFaction::Reptiloid);
}

void ARTS2DPlayerController::HandleFactionSydonian()
{
	ChooseFaction(ERTS2DFaction::Sydonian);
}

void ARTS2DPlayerController::ChooseFaction(ERTS2DFaction NewFaction)
{
	if (!bAwaitingFaction)
	{
		return;
	}

	bAwaitingFaction = false;
	if (FactionSelectWidget)
	{
		FactionSelectWidget->RemoveFromParent();
		FactionSelectWidget = nullptr;
	}
	SetInputMode(FInputModeGameAndUI().SetHideCursorDuringCapture(false));
	ServerChooseFaction(NewFaction);
	UE_LOG(LogRTS2D, Log, TEXT("RTS2D: player chose faction %d"), static_cast<int32>(NewFaction));
}

void ARTS2DPlayerController::ServerChooseFaction_Implementation(ERTS2DFaction NewFaction)
{
	if (ARTS2DPlayerState* PS = GetPlayerState<ARTS2DPlayerState>())
	{
		PS->SetFaction(NewFaction);
	}
}

void ARTS2DPlayerController::RTS2DSetControl(float Percent)
{
	if (ARTS2DPlayerState* PS = GetPlayerState<ARTS2DPlayerState>())
	{
		PS->SetBoardControlOverride(Percent);
		UE_LOG(LogRTS2D, Log, TEXT("RTS2D: board control override %.2f"), Percent);
	}
}

void ARTS2DPlayerController::RTS2DAddBody(int32 Count)
{
	if (ARTS2DPlayerState* PS = GetPlayerState<ARTS2DPlayerState>())
	{
		PS->RegisterBodyConquered(Count);
		UE_LOG(LogRTS2D, Log, TEXT("RTS2D: body conquered x%d"), Count);
	}
}

void ARTS2DPlayerController::RTS2DAddSystem(int32 Count)
{
	if (ARTS2DPlayerState* PS = GetPlayerState<ARTS2DPlayerState>())
	{
		PS->RegisterSystemConquered(Count);
		UE_LOG(LogRTS2D, Log, TEXT("RTS2D: system conquered x%d"), Count);
	}
}

void ARTS2DPlayerController::RTS2DSetIntergalactic(int32 bPresent)
{
	if (ARTS2DPlayerState* PS = GetPlayerState<ARTS2DPlayerState>())
	{
		PS->SetIntergalacticPresence(bPresent != 0);
		UE_LOG(LogRTS2D, Log, TEXT("RTS2D: intergalactic presence %d"), bPresent);
	}
}

void ARTS2DPlayerController::SetupInputComponent()
{
	Super::SetupInputComponent();
	if (!InputComponent)
	{
		return;
	}

	InputComponent->BindKey(EKeys::LeftMouseButton, IE_Pressed, this, &ARTS2DPlayerController::HandleLeftPressed);
	InputComponent->BindKey(EKeys::LeftMouseButton, IE_Released, this, &ARTS2DPlayerController::HandleLeftReleased);
	InputComponent->BindKey(EKeys::RightMouseButton, IE_Pressed, this, &ARTS2DPlayerController::HandleRightPressed);
	InputComponent->BindKey(EKeys::MiddleMouseButton, IE_Pressed, this, &ARTS2DPlayerController::HandleResetCamera);
	InputComponent->BindAxisKey(EKeys::MouseWheelAxis, this, &ARTS2DPlayerController::HandleWheel);
	InputComponent->BindKey(EKeys::PageUp, IE_Pressed, this, &ARTS2DPlayerController::HandlePageUp);
	InputComponent->BindKey(EKeys::PageDown, IE_Pressed, this, &ARTS2DPlayerController::HandlePageDown);

	// SC2 command grid: row 1 Q W E R T, row 2 A S D F G, row 3 Z X C V B.
	const FKey CommandKeys[] = {
		EKeys::Q, EKeys::W, EKeys::E, EKeys::R, EKeys::T,
		EKeys::A, EKeys::S, EKeys::D, EKeys::F, EKeys::G,
		EKeys::Z, EKeys::X, EKeys::C, EKeys::V, EKeys::B };
	for (const FKey& Key : CommandKeys)
	{
		InputComponent->BindKey(Key, IE_Pressed, this, &ARTS2DPlayerController::HandleCommandKey);
	}
}

void ARTS2DPlayerController::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	if (bPlacingBuilding)
	{
		UpdateBuildingPlacement();
	}

	if (!CameraPawn)
	{
		CameraPawn = Cast<ARTS2DCameraPawn>(GetPawn());
	}
	if (!CameraPawn)
	{
		return;
	}

	FVector2D Pan = FVector2D::ZeroVector;
	if (IsInputKeyDown(EKeys::Up)) { Pan.Y += 1.f; }
	if (IsInputKeyDown(EKeys::Down)) { Pan.Y -= 1.f; }
	if (IsInputKeyDown(EKeys::Right)) { Pan.X += 1.f; }
	if (IsInputKeyDown(EKeys::Left)) { Pan.X -= 1.f; }

	// Edge scroll, except while the pointer sits over a HUD panel (the minimap lives in a corner).
	float MouseX = 0.f;
	float MouseY = 0.f;
	int32 ViewX = 0;
	int32 ViewY = 0;
	const bool bHasMouse = GetMousePosition(MouseX, MouseY);
	GetViewportSize(ViewX, ViewY);
	const bool bHasViewport = ViewX > 0 && ViewY > 0;
	const bool bOverHUD = Cast<ARTS2DHUD>(GetHUD()) && Cast<ARTS2DHUD>(GetHUD())->IsPointerOverHUD();
	if (bHasMouse && bHasViewport && !bOverHUD)
	{
		if (MouseX < EdgeScrollBand) { Pan.X -= 1.f; }
		else if (MouseX > ViewX - EdgeScrollBand) { Pan.X += 1.f; }
		if (MouseY < EdgeScrollBand) { Pan.Y += 1.f; }
		else if (MouseY > ViewY - EdgeScrollBand) { Pan.Y -= 1.f; }
	}

	CameraPawn->PanLocal(Pan.GetSafeNormal(), DeltaSeconds);

	if (bDragging)
	{
		DragCurrent = GetMouseScreenPosition();
	}
}

FVector2D ARTS2DPlayerController::GetMouseScreenPosition() const
{
	float X = 0.f;
	float Y = 0.f;
	GetMousePosition(X, Y);
	return FVector2D(X, Y);
}

bool ARTS2DPlayerController::GetCursorBoardPoint(FVector& OutPoint) const
{
	FVector WorldLocation = FVector::ZeroVector;
	FVector WorldDirection = FVector::ZeroVector;
	if (!DeprojectMousePositionToWorld(WorldLocation, WorldDirection))
	{
		return false;
	}
	if (FMath::IsNearlyZero(WorldDirection.Z))
	{
		return false;
	}

	const float T = -WorldLocation.Z / WorldDirection.Z;
	if (T <= 0.f)
	{
		return false;
	}
	OutPoint = WorldLocation + WorldDirection * T;
	OutPoint.Z = 0.f;
	return true;
}

void ARTS2DPlayerController::HandleLeftPressed()
{
	if (bAwaitingFaction)
	{
		return;
	}

  	if (bPlacingBuilding)
  	{
  		ConfirmBuildingPlacement();
  		return;
  	}

	bDragging = true;
	DragStart = GetMouseScreenPosition();
	DragCurrent = DragStart;
}

void ARTS2DPlayerController::HandleLeftReleased()
{
	if (bAwaitingFaction)
	{
		return;
	}

  	if (bPlacingBuilding)
  	{
  		return;
  	}

	if (!bDragging)
	{
		return;
	}
	bDragging = false;

	const bool bAdditive = IsInputKeyDown(EKeys::LeftShift) || IsInputKeyDown(EKeys::RightShift);
	const FVector2D Delta = DragCurrent - DragStart;
	if (Delta.Size() < 10.f)
	{
		SelectAtCursor(bAdditive);
	}
	else
	{
		MarqueeSelect(bAdditive);
	}
}

void ARTS2DPlayerController::SelectAtCursor(bool bAdditive)
{
	FVector Point = FVector::ZeroVector;
	if (!GetCursorBoardPoint(Point))
	{
		return;
	}

	TArray<AActor*> Ignore;
	Ignore.Add(this);
	TArray<AActor*> Overlaps;
	TArray<TEnumAsByte<EObjectTypeQuery>> Types;
	Types.Add(UEngineTypes::ConvertToObjectType(ECC_Pawn));

	UKismetSystemLibrary::SphereOverlapActors(this, Point + FVector(0.f, 0.f, 10.f), SelectionRadius, Types, AActor::StaticClass(), Ignore, Overlaps);

	ARTS2DUnit* ClosestUnit = nullptr;
	ARTS2DBuilding* ClosestBuilding = nullptr;
	float BestDistance = TNumericLimits<float>::Max();

	for (AActor* Actor : Overlaps)
	{
		const float Distance = FVector::Dist2D(Actor->GetActorLocation(), Point);
		if (Distance > BestDistance)
		{
			continue;
		}
		if (ARTS2DUnit* Unit = Cast<ARTS2DUnit>(Actor))
		{
			BestDistance = Distance;
			ClosestUnit = Unit;
			ClosestBuilding = nullptr;
		}
		else if (ARTS2DBuilding* Building = Cast<ARTS2DBuilding>(Actor))
		{
			BestDistance = Distance;
			ClosestBuilding = Building;
			ClosestUnit = nullptr;
		}
	}

	if (ClosestUnit)
	{
		if (!bAdditive)
		{
			ClearSelection();
		}
		AddToSelection(ClosestUnit);
	}
	else if (ClosestBuilding)
	{
		ClearSelection();
		SelectedBuilding = ClosestBuilding;
		UE_LOG(LogRTS2D, Log, TEXT("RTS2D: selected building %s"), *ClosestBuilding->GetDisplayName().ToString());
	}
	else if (!bAdditive)
	{
		ClearSelection();
	}
}

void ARTS2DPlayerController::AddToSelection(ARTS2DUnit* Unit)
{
	if (!Unit || SelectedUnits.Contains(Unit))
	{
		return;
	}
	SelectedUnits.Add(Unit);
	Unit->UnitSelected();
	UE_LOG(LogRTS2D, Log, TEXT("RTS2D: selection %d"), SelectedUnits.Num());
}

void ARTS2DPlayerController::ClearSelection()
{
	for (ARTS2DUnit* Unit : SelectedUnits)
	{
		if (IsValid(Unit))
		{
			Unit->UnitDeselected();
		}
	}
	SelectedUnits.Reset();
	SelectedBuilding = nullptr;
	CommandPage = 0;
	UE_LOG(LogRTS2D, Log, TEXT("RTS2D: selection 0"));
}

void ARTS2DPlayerController::PruneSelection()
{
	for (int32 Index = SelectedUnits.Num() - 1; Index >= 0; --Index)
	{
		if (!IsValid(SelectedUnits[Index]))
		{
			SelectedUnits.RemoveAt(Index);
		}
	}
	if (!IsValid(SelectedBuilding))
	{
		SelectedBuilding = nullptr;
	}
}

void ARTS2DPlayerController::MarqueeSelect(bool bAdditive)
{
	if (!bAdditive)
	{
		ClearSelection();
	}

	const FVector2D Min(FMath::Min(DragStart.X, DragCurrent.X), FMath::Min(DragStart.Y, DragCurrent.Y));
	const FVector2D Max(FMath::Max(DragStart.X, DragCurrent.X), FMath::Max(DragStart.Y, DragCurrent.Y));

	for (TActorIterator<ARTS2DUnit> It(GetWorld()); It; ++It)
	{
		ARTS2DUnit* Unit = *It;
		if (!Unit || Unit->GetTeam() != ERTS2DTeam::Player)
		{
			continue;
		}

		FVector2D Screen = FVector2D::ZeroVector;
		if (!ProjectWorldLocationToScreen(Unit->GetActorLocation(), Screen))
		{
			continue;
		}
		if (Screen.X >= Min.X && Screen.X <= Max.X && Screen.Y >= Min.Y && Screen.Y <= Max.Y)
		{
			AddToSelection(Unit);
		}
	}
}

void ARTS2DPlayerController::IssueOrderAtCursor()
{
	PruneSelection();

	FVector Point = FVector::ZeroVector;
	if (!GetCursorBoardPoint(Point))
	{
		return;
	}

	TArray<AActor*> Ignore;
	Ignore.Add(this);
	TArray<AActor*> Overlaps;
	TArray<TEnumAsByte<EObjectTypeQuery>> Types;
	Types.Add(UEngineTypes::ConvertToObjectType(ECC_Pawn));
	UKismetSystemLibrary::SphereOverlapActors(this, Point + FVector(0.f, 0.f, 10.f), SelectionRadius, Types, AActor::StaticClass(), Ignore, Overlaps);

	AActor* Target = nullptr;
	ERTS2DOrder OrderType = ERTS2DOrder::Move;
	float BestDistance = TNumericLimits<float>::Max();

	for (AActor* Actor : Overlaps)
	{
		const float Distance = FVector::Dist2D(Actor->GetActorLocation(), Point);
		if (Distance > BestDistance)
		{
			continue;
		}

		if (ARTS2DResourceNode* Node = Cast<ARTS2DResourceNode>(Actor))
		{
			BestDistance = Distance;
			Target = Node;
			OrderType = ERTS2DOrder::Harvest;
		}
		else if (ARTS2DUnit* Unit = Cast<ARTS2DUnit>(Actor))
		{
			if (Unit->GetTeam() != ERTS2DTeam::Player)
			{
				BestDistance = Distance;
				Target = Unit;
				OrderType = ERTS2DOrder::Attack;
			}
		}
		else if (ARTS2DBuilding* Building = Cast<ARTS2DBuilding>(Actor))
		{
			if (Building->GetTeam() != ERTS2DTeam::Player)
			{
				BestDistance = Distance;
				Target = Building;
				OrderType = ERTS2DOrder::Attack;
			}
		}
	}

	if (OrderType == ERTS2DOrder::Harvest && Target)
	{
		bool bHasWorker = false;
		const ARTS2DPlayerState* PS = GetPlayerState<ARTS2DPlayerState>();
		for (ARTS2DUnit* Unit : SelectedUnits)
		{
			if (RTS2DIsWorkerUnit(Unit, PS))
			{
				bHasWorker = true;
				break;
			}
		}
		if (!bHasWorker)
		{
			OrderType = ERTS2DOrder::Move;
			Target = nullptr;
		}
	}

	TArray<ARTS2DUnit*> Units;
	for (ARTS2DUnit* Unit : SelectedUnits)
	{
		if (IsValid(Unit))
		{
			Units.Add(Unit);
		}
	}
	if (Units.Num() == 0)
	{
		return;
	}

	ServerIssueOrder(Units, Point, Target, OrderType);
}

void ARTS2DPlayerController::ServerIssueOrder_Implementation(const TArray<ARTS2DUnit*>& Units, FVector Location, AActor* Target, ERTS2DOrder OrderType)
{
	UE_LOG(LogRTS2D, Log, TEXT("RTS2D: server order %d for %d units"), static_cast<int32>(OrderType), Units.Num());

	for (ARTS2DUnit* Unit : Units)
	{
		if (!IsValid(Unit) || Unit->GetTeam() != ERTS2DTeam::Player)
		{
			continue;
		}

		switch (OrderType)
		{
		case ERTS2DOrder::Attack:
			Unit->OrderAttack(Target);
			break;
		case ERTS2DOrder::Harvest:
			Unit->OrderHarvest(Target);
			break;
		case ERTS2DOrder::AttackMove:
			Unit->OrderAttackMove(Location);
			break;
		default:
			Unit->MoveUnitTo(Location);
			break;
		}
	}
}

void ARTS2DPlayerController::HandleRightPressed()
{
	if (bAwaitingFaction)
	{
		return;
	}

  	if (bPlacingBuilding)
  	{
  		CancelBuildingPlacement();
  		ShowToast(FText::FromString(TEXT("Placement cancelled")));
  		return;
  	}

	IssueOrderAtCursor();
}

void ARTS2DPlayerController::HandleWheel(float Value)
{
	if (!CameraPawn)
	{
		CameraPawn = Cast<ARTS2DCameraPawn>(GetPawn());
	}
	if (CameraPawn && !FMath::IsNearlyZero(Value))
	{
		CameraPawn->AddZoom(Value);
	}
}

void ARTS2DPlayerController::HandleResetCamera()
{
	if (CameraPawn)
	{
		CameraPawn->ResetView();
	}
}

void ARTS2DPlayerController::HandleTrainKey()
{
	TrainSelectedBuilding();
}

void ARTS2DPlayerController::TrainSelectedBuilding()
{
	PruneSelection();
		ARTS2DPlayerState* PS = GetPlayerState<ARTS2DPlayerState>();
		if (SelectedBuilding && SelectedBuilding->CanTrain() && PS)
	{
			TArray<FName> Units;
			PS->GetTrainableUnits(SelectedBuilding->GetBuildingId(), Units);
			if (Units.Num() > 0)
			{
				ServerTrain(SelectedBuilding, Units[0]);
				return;
			}
	}
		ShowToast(FText::FromString(TEXT("Select a production building to train")));
		UE_LOG(LogRTS2D, Warning, TEXT("RTS2D: no trainable building selected"));
}

	void ARTS2DPlayerController::ServerTrain_Implementation(ARTS2DBuilding* Building, FName UnitId)
{
	if (IsValid(Building))
	{
			Building->TrainUnit(UnitId);
	}
}

	void ARTS2DPlayerController::ChangeCommandPage(int32 Delta)
	{
		CommandPage = FMath::Max(0, CommandPage + Delta);
		UE_LOG(LogRTS2D, Log, TEXT("RTS2D: command page %d"), CommandPage);
	}

	void ARTS2DPlayerController::HandlePageUp()
	{
		ChangeCommandPage(-1);
	}

	void ARTS2DPlayerController::HandlePageDown()
	{
		ChangeCommandPage(1);
	}

	ARTS2DBoard* ARTS2DPlayerController::FindBoard() const
	{
		if (!GetWorld())
		{
			return nullptr;
		}
		for (TActorIterator<ARTS2DBoard> It(GetWorld()); It; ++It)
		{
			return *It;
		}
		return nullptr;
	}

	bool ARTS2DPlayerController::FindPlacement(const FVector& Cursor, FVector& OutLocation, float& OutHalfExtent) const
	{
		OutLocation = Cursor;
		OutHalfExtent = 0.f;

		ARTS2DBoard* Board = FindBoard();
		ARTS2DPlayerState* PS = GetPlayerState<ARTS2DPlayerState>();
		FRTS2DBuildingDef Def;
		if (!Board || !PS || !ARTS2DPlayerState::LookupBuilding(PS->GetFaction(), PendingBuildingId, Def))
		{
			return false;
		}

		const float Cell = FMath::Max(1.f, Board->CellSize);
		const int32 Size = FMath::Max(1, FMath::RoundToInt(Def.FootprintUU / Cell));
		const FIntPoint CursorCell = Board->WorldToCell(Cursor);
		const FIntPoint Min = CursorCell - FIntPoint(Size / 2, Size / 2);
		OutLocation = Board->CellToWorld(Min) + FVector((Size - 1) * Cell * 0.5f, (Size - 1) * Cell * 0.5f, 0.f);
		OutHalfExtent = Size * Cell * 0.5f;

		if (!Board->IsAreaBuildable(OutLocation, OutHalfExtent))
		{
			return false;
		}
		if (URTS2DPathGrid* Grid = GetWorld()->GetSubsystem<URTS2DPathGrid>())
		{
			for (int32 Y = Min.Y; Y < Min.Y + Size; ++Y)
			{
				for (int32 X = Min.X; X < Min.X + Size; ++X)
				{
					if (!Grid->IsWalkable(FIntPoint(X, Y)))
					{
						return false;
					}
				}
			}
		}
		return true;
	}

	void ARTS2DPlayerController::BeginBuildingPlacement(FName InBuildingId)
	{
		if (bAwaitingFaction || InBuildingId.IsNone())
		{
			return;
		}

		ARTS2DPlayerState* PS = GetPlayerState<ARTS2DPlayerState>();
		FRTS2DBuildingDef Def;
		if (!PS || !ARTS2DPlayerState::LookupBuilding(PS->GetFaction(), InBuildingId, Def))
		{
			ShowToast(FText::FromString(TEXT("Unknown building")));
			return;
		}
		const FText LockReason = PS->GetBuildingLockReason(InBuildingId);
		if (!LockReason.IsEmpty())
		{
			ShowToast(LockReason);
			UE_LOG(LogRTS2D, Warning, TEXT("RTS2D: build %s refused: %s"), *InBuildingId.ToString(), *LockReason.ToString());
			return;
		}
		if (!PS->CanAfford(Def.Cost))
		{
			ShowToast(FText::FromString(TEXT("Not enough resources")));
			UE_LOG(LogRTS2D, Warning, TEXT("RTS2D: build %s refused, missing %s"), *InBuildingId.ToString(), *ARTS2DPlayerState::FormatCost(Def.Cost).ToString());
			return;
		}

		CancelBuildingPlacement();
		PendingBuildingId = InBuildingId;
		bPlacingBuilding = true;

		FVector Cursor;
		if (!GetCursorBoardPoint(Cursor))
		{
			Cursor = GetPawn() ? GetPawn()->GetActorLocation() : FVector::ZeroVector;
		}
		FVector Location;
		float Half = 0.f;
		FindPlacement(Cursor, Location, Half);

		UClass* SpawnClass = PlaceableBuildingClass ? PlaceableBuildingClass.Get() : ARTS2DBuilding::StaticClass();
		const FTransform SpawnTransform(FRotator::ZeroRotator, Location);
		ARTS2DBuilding* Preview = GetWorld()->SpawnActorDeferred<ARTS2DBuilding>(SpawnClass, SpawnTransform, this, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (Preview)
		{
			Preview->bIsPreview = true;
			Preview->BuildingId = InBuildingId;
			Preview->Team = ERTS2DTeam::Player;
			UGameplayStatics::FinishSpawningActor(Preview, SpawnTransform);
			PreviewBuilding = Preview;
		}

		UE_LOG(LogRTS2D, Log, TEXT("RTS2D: placing %s, click to confirm, right click to cancel"), *InBuildingId.ToString());
	}

	void ARTS2DPlayerController::CancelBuildingPlacement()
	{
		if (PreviewBuilding)
		{
			PreviewBuilding->Destroy();
			PreviewBuilding = nullptr;
		}
		bPlacingBuilding = false;
		PendingBuildingId = NAME_None;
	}

	void ARTS2DPlayerController::UpdateBuildingPlacement()
	{
		FVector Cursor;
		if (!GetCursorBoardPoint(Cursor))
		{
			return;
		}

		FVector Location;
		float Half = 0.f;
		const bool bValid = FindPlacement(Cursor, Location, Half);
		if (PreviewBuilding)
		{
			PreviewBuilding->SetActorLocation(Location);
			PreviewBuilding->ApplyPreviewVisuals(Half, bValid);
		}
	}

	void ARTS2DPlayerController::ConfirmBuildingPlacement()
	{
		FVector Cursor;
		FVector Location;
		float Half = 0.f;
		if (!GetCursorBoardPoint(Cursor) || !FindPlacement(Cursor, Location, Half))
		{
			ShowToast(FText::FromString(TEXT("Cannot build there")));
			UE_LOG(LogRTS2D, Warning, TEXT("RTS2D: placement refused at cursor"));
			return;
		}

		const FName BuildingId = PendingBuildingId;
		ServerPlaceBuilding(BuildingId, Location);
  		TArray<ARTS2DUnit*> Workers;
  		ARTS2DPlayerState* PS = GetPlayerState<ARTS2DPlayerState>();
  		for (ARTS2DUnit* Unit : SelectedUnits)
  		{
  			if (RTS2DIsWorkerUnit(Unit, PS))
  			{
  				Workers.Add(Unit);
  			}
  		}
  		if (Workers.Num() > 0)
  		{
  			ServerIssueOrder(Workers, Location, nullptr, ERTS2DOrder::Move);
  		}
		CancelBuildingPlacement();
	}

	void ARTS2DPlayerController::ServerPlaceBuilding_Implementation(FName InBuildingId, FVector Location)
	{
		ARTS2DPlayerState* PS = GetPlayerState<ARTS2DPlayerState>();
		ARTS2DBoard* Board = FindBoard();
		FRTS2DBuildingDef Def;
		if (!PS || !Board || !ARTS2DPlayerState::LookupBuilding(PS->GetFaction(), InBuildingId, Def))
		{
			UE_LOG(LogRTS2D, Warning, TEXT("RTS2D: place %s refused, unknown row"), *InBuildingId.ToString());
			return;
		}
		const FText LockReason = PS->GetBuildingLockReason(InBuildingId);
		if (!LockReason.IsEmpty())
		{
			UE_LOG(LogRTS2D, Warning, TEXT("RTS2D: place %s refused: %s"), *InBuildingId.ToString(), *LockReason.ToString());
			return;
		}

		const float Cell = FMath::Max(1.f, Board->CellSize);
		const int32 Size = FMath::Max(1, FMath::RoundToInt(Def.FootprintUU / Cell));
		const FIntPoint Min = Board->WorldToCell(Location) - FIntPoint(Size / 2, Size / 2);
		const FVector Snapped = Board->CellToWorld(Min) + FVector((Size - 1) * Cell * 0.5f, (Size - 1) * Cell * 0.5f, 0.f);
		const float Half = Size * Cell * 0.5f;

		if (!Board->IsAreaBuildable(Snapped, Half))
		{
			UE_LOG(LogRTS2D, Warning, TEXT("RTS2D: place %s refused, blocked cells"), *InBuildingId.ToString());
			return;
		}
		if (URTS2DPathGrid* Grid = GetWorld()->GetSubsystem<URTS2DPathGrid>())
		{
			for (int32 Y = Min.Y; Y < Min.Y + Size; ++Y)
			{
				for (int32 X = Min.X; X < Min.X + Size; ++X)
				{
					if (!Grid->IsWalkable(FIntPoint(X, Y)))
					{
						UE_LOG(LogRTS2D, Warning, TEXT("RTS2D: place %s refused, occupied cell (%d, %d)"), *InBuildingId.ToString(), X, Y);
						return;
					}
				}
			}
		}
		if (!PS->SpendResources(Def.Cost))
		{
			UE_LOG(LogRTS2D, Warning, TEXT("RTS2D: place %s refused, missing %s"), *InBuildingId.ToString(), *ARTS2DPlayerState::FormatCost(Def.Cost).ToString());
			return;
		}

		UClass* SpawnClass = PlaceableBuildingClass ? PlaceableBuildingClass.Get() : ARTS2DBuilding::StaticClass();
		const FTransform SpawnTransform(FRotator::ZeroRotator, Snapped);
		ARTS2DBuilding* Building = GetWorld()->SpawnActorDeferred<ARTS2DBuilding>(SpawnClass, SpawnTransform, this, nullptr, ESpawnActorCollisionHandlingMethod::AlwaysSpawn);
		if (!Building)
		{
			UE_LOG(LogRTS2D, Error, TEXT("RTS2D: failed to spawn %s"), *InBuildingId.ToString());
			PS->RefundResources(Def.Cost);
			return;
		}

		Building->BuildingId = InBuildingId;
		Building->Team = ERTS2DTeam::Player;
  		Building->BeginConstruction();
		UGameplayStatics::FinishSpawningActor(Building, SpawnTransform);
		Building->BlockFootprint(Snapped, Half);
  		UE_LOG(LogRTS2D, Log, TEXT("RTS2D: construction started %s at (%.0f, %.0f), cost %s"),
			*InBuildingId.ToString(), Snapped.X, Snapped.Y, *ARTS2DPlayerState::FormatCost(Def.Cost).ToString());
	}

	void ARTS2DPlayerController::RTS2DPlaceBuilding(FName BuildingId, float X, float Y)
	{
		ServerPlaceBuilding(BuildingId, FVector(X, Y, 0.f));
	}

  	void ARTS2DPlayerController::RTS2DGrantResource(FName Resource, float Amount)
  	{
  		if (ARTS2DPlayerState* PS = GetPlayerState<ARTS2DPlayerState>())
  		{
  			PS->AddResource(Resource, Amount);
  			UE_LOG(LogRTS2D, Log, TEXT("RTS2D: granted %.2f %s (now %.2f)"), Amount, *Resource.ToString(), PS->GetStockpile(Resource));
  		}
  	}

  	void ARTS2DPlayerController::RTS2DSetResource(FName Resource, float Amount)
  	{
  		if (ARTS2DPlayerState* PS = GetPlayerState<ARTS2DPlayerState>())
  		{
  			PS->SetStockpile(Resource, Amount);
  			UE_LOG(LogRTS2D, Log, TEXT("RTS2D: set %s to %.2f"), *Resource.ToString(), Amount);
  		}
  	}

  	void ARTS2DPlayerController::RTS2DQueueResearch(FName ResearchId)
  	{
  		PruneSelection();
  		ARTS2DBuilding* Target = SelectedBuilding;
  		if (!IsValid(Target))
  		{
  			ARTS2DPlayerState* PS = GetPlayerState<ARTS2DPlayerState>();
  			if (PS)
  			{
  				for (TActorIterator<ARTS2DBuilding> It(GetWorld()); It; ++It)
  				{
  					if (IsValid(*It) && It->Team == ERTS2DTeam::Player && PS->CanHostResearch(It->GetBuildingId(), ResearchId))
  					{
  						Target = *It;
  						break;
  					}
  				}
  			}
  		}
  		if (IsValid(Target))
  		{
  			ServerStartResearch(Target, ResearchId);
  		}
  		else
  		{
  			UE_LOG(LogRTS2D, Warning, TEXT("RTS2D: no selected or owned building hosts research %s"), *ResearchId.ToString());
  		}
  	}

  	void ARTS2DPlayerController::RTS2DSetProductionShare(int32 Column, int32 Group, FName Resource)
  	{
  		PruneSelection();
  		if (IsValid(SelectedBuilding))
  		{
  			ServerSetProductionShareFocus(SelectedBuilding, Column, Group, Resource);
  		}
  	}

  	void ARTS2DPlayerController::RTS2DSetProductionShareEven(int32 Column, int32 Group)
  	{
  		PruneSelection();
  		if (IsValid(SelectedBuilding))
  		{
  			ServerSetProductionShareEven(SelectedBuilding, Column, Group);
  		}
  	}

  	void ARTS2DPlayerController::ServerStartResearch_Implementation(ARTS2DBuilding* Building, FName ResearchId)
  	{
  		if (IsValid(Building))
  		{
  			Building->StartResearch(ResearchId);
  		}
  	}

  	void ARTS2DPlayerController::ServerSetProductionShareFocus_Implementation(ARTS2DBuilding* Building, int32 Column, int32 Group, FName Resource)
  	{
  		if (IsValid(Building))
  		{
  			Building->SetProductionShareFocus(Column, Group, Resource);
  		}
  	}

  	void ARTS2DPlayerController::ServerSetProductionShareEven_Implementation(ARTS2DBuilding* Building, int32 Column, int32 Group)
  	{
  		if (IsValid(Building))
  		{
  			Building->SetProductionShareEven(Column, Group);
  		}
  	}

void ARTS2DPlayerController::HandleCommandKey(FKey Key)
{
	if (bAwaitingFaction)
	{
		return;
	}

	static const TMap<FKey, int32> SlotByKey = {
		{ EKeys::Q, 0 }, { EKeys::W, 1 }, { EKeys::E, 2 }, { EKeys::R, 3 }, { EKeys::T, 4 },
		{ EKeys::A, 5 }, { EKeys::S, 6 }, { EKeys::D, 7 }, { EKeys::F, 8 }, { EKeys::G, 9 },
		{ EKeys::Z, 10 }, { EKeys::X, 11 }, { EKeys::C, 12 }, { EKeys::V, 13 }, { EKeys::B, 14 } };

	if (const int32* Slot = SlotByKey.Find(Key))
	{
		ExecuteSlot(*Slot);
	}
}

void ARTS2DPlayerController::GatherSelectedUnits(TArray<ARTS2DUnit*>& OutUnits) const
{
	OutUnits.Reset();
	for (ARTS2DUnit* Unit : SelectedUnits)
	{
		if (IsValid(Unit))
		{
			OutUnits.Add(Unit);
		}
	}
}

void ARTS2DPlayerController::BuildCommandList(TArray<FRTS2DCommand>& OutCommands) const
{
	OutCommands.Reset();

	auto Icon = [](const TCHAR* Path) -> UTexture2D*
	{
		return LoadObject<UTexture2D>(nullptr, Path);
	};
	TArray<FRTS2DCommand> All;
	auto Add = [&All](FName Id, const FString& Label, UTexture2D* InIcon, bool bEnabled, const FString& Reason, TArray<FRTS2DResourceAmount> Costs = TArray<FRTS2DResourceAmount>())
	{
		FRTS2DCommand Command;
		Command.Id = Id;
		Command.Label = FText::FromString(Label);
		Command.Icon = InIcon;
		Command.bEnabled = bEnabled;
		Command.DisabledReason = FText::FromString(Reason);
		Command.Costs = MoveTemp(Costs);
		All.Add(Command);
	};

	const ARTS2DPlayerState* PS = GetPlayerState<ARTS2DPlayerState>();
	auto CanAfford = [PS](const TArray<FRTS2DResourceAmount>& Costs)
	{
		return PS && PS->CanAfford(Costs);
	};
	ARTS2DBuilding* Building = GetSelectedBuilding();

	if (GetSelectedCount() > 0)
	{
		Add(TEXT("Move"), TEXT("Move"), Icon(TEXT("/Game/RTS2D/UI/Icons/T_Ico_Move.T_Ico_Move")), true, TEXT(""));
		Add(TEXT("Attack"), TEXT("Attack"), Icon(TEXT("/Game/RTS2D/UI/Icons/T_Ico_Attack.T_Ico_Attack")), true, TEXT(""));
		Add(TEXT("Stop"), TEXT("Stop"), Icon(TEXT("/Game/RTS2D/UI/Icons/T_Ico_Stop.T_Ico_Stop")), true, TEXT(""));
		Add(TEXT("AttackMove"), TEXT("Attack-Move"), Icon(TEXT("/Game/RTS2D/UI/Icons/T_Ico_AttackMove.T_Ico_AttackMove")), true, TEXT(""));

		bool bWorker = false;
		for (const ARTS2DUnit* Unit : SelectedUnits)
		{
			if (RTS2DIsWorkerUnit(Unit, PS))
			{
				bWorker = true;
				break;
			}
		}
		if (bWorker)
		{
			Add(TEXT("Harvest"), TEXT("Harvest"), Icon(TEXT("/Game/RTS2D/UI/Icons/T_Ico_Harvest.T_Ico_Harvest")), true, TEXT(""));
		}
		if (bWorker && PS)
		{
			TArray<FName> BuildingIds;
			PS->GetFactionBuildings(BuildingIds);
			for (const FName& BuildingId : BuildingIds)
			{
				FRTS2DBuildingDef Def;
				if (!ARTS2DPlayerState::LookupBuilding(PS->GetFaction(), BuildingId, Def))
				{
					continue;
				}
				const FText LockReason = PS->GetBuildingLockReason(BuildingId);
				const bool bAfford = CanAfford(Def.Cost);
				const FString Reason = !LockReason.IsEmpty() ? LockReason.ToString() : (bAfford ? TEXT("") : TEXT("Not enough resources"));
				Add(FName(*FString::Printf(TEXT("Build:%s"), *BuildingId.ToString())),
					FString::Printf(TEXT("Build %s"), *Def.DisplayName.ToString()),
					Def.Sprite.LoadSynchronous(), LockReason.IsEmpty() && bAfford, Reason, Def.Cost);
			}
		}
	}

  	if (IsValid(Building) && PS)
  	{
  		const bool bOperational = Building->IsOperational();
  		const FString InactiveReason = Building->IsUpkeepDelinquent() ? TEXT("Upkeep unpaid") : TEXT("Building inactive");
  		if (Building->CanTrain())
  		{
  			for (const FName& UnitId : Building->GetProducedUnits())
  			{
  				FRTS2DFactionUnitDef Def;
  				if (!ARTS2DPlayerState::LookupFactionUnit(PS->GetFaction(), UnitId, Def))
  				{
  					continue;
  				}
  				const FText LockReason = PS->GetUnitLockReason(UnitId);
				const TArray<FRTS2DResourceAmount> Cost = Building->GetTrainCostFor(UnitId);
				const bool bAfford = CanAfford(Cost);
  				const FString Reason = !LockReason.IsEmpty() ? LockReason.ToString()
					: (!bOperational ? InactiveReason : (bAfford ? TEXT("") : TEXT("Not enough resources")));
  				Add(FName(*FString::Printf(TEXT("Train:%s"), *UnitId.ToString())),
  					FString::Printf(TEXT("Train %s"), *Def.DisplayName.ToString()),
  					Def.Sprite.LoadSynchronous(), LockReason.IsEmpty() && bAfford && bOperational, Reason, Cost);
  			}

  			Add(TEXT("Rally"), TEXT("Set Rally"), Icon(TEXT("/Game/RTS2D/UI/Icons/T_Ico_Rally.T_Ico_Rally")), true, TEXT(""));

  			if (Building->GetQueueCount() > 0)
  			{
  				Add(TEXT("Cancel"), TEXT("Cancel"), Icon(TEXT("/Game/RTS2D/UI/Icons/T_Ico_Cancel.T_Ico_Cancel")), true, TEXT(""));
  			}
  		}

  		if (!Building->IsUnderConstruction())
  		{
  			TArray<FName> ResearchIds;
  			PS->GetAvailableResearch(Building->GetBuildingId(), ResearchIds);
  			for (const FName& ResearchId : ResearchIds)
  			{
  				FRTS2DResearchDef ResearchDef;
  				if (!ARTS2DPlayerState::LookupResearch(ResearchId, ResearchDef))
  				{
  					continue;
  				}
  				FString Reason;
  				bool bEnabled = true;
  				if (Building->IsResearchQueued(ResearchId))
  				{
  					bEnabled = false;
  					Reason = TEXT("Research in progress");
  				}
  				else
  				{
  					const FText LockReason = PS->GetResearchLockReason(ResearchId, Building->GetBuildingId());
					const bool bAfford = CanAfford(ResearchDef.Cost);
  					if (!LockReason.IsEmpty())
  					{
  						bEnabled = false;
  						Reason = LockReason.ToString();
  					}
  					else if (!bOperational)
  					{
  						bEnabled = false;
  						Reason = InactiveReason;
  					}
  					else if (!bAfford)
  					{
  						bEnabled = false;
						Reason = TEXT("Not enough resources");
  					}
  				}
  				Add(FName(*FString::Printf(TEXT("Research:%s"), *ResearchId.ToString())),
  					FString::Printf(TEXT("Research %s"), *ResearchDef.DisplayName.ToString()),
					Building->BodyTexture, bEnabled, Reason, ResearchDef.Cost);
  			}

  			const FRTS2DBuildingDef& BuildingDef = Building->GetBuildingDef();
  			const TArray<FRTS2DResourceRate>* Columns[3] = { &BuildingDef.ResourcesProduced, &BuildingDef.ResourcesHarvested, &BuildingDef.ResourcesProcessed };
  			for (int32 ColumnIndex = 0; ColumnIndex < 3; ++ColumnIndex)
  			{
  				TArray<int32> Groups;
  				for (const FRTS2DResourceRate& Entry : *Columns[ColumnIndex])
  				{
  					if (Entry.SharedGroup >= 0 && !Groups.Contains(Entry.SharedGroup))
  					{
  						Groups.Add(Entry.SharedGroup);
  					}
  				}
  				for (const int32 GroupId : Groups)
  				{
  					Add(FName(*FString::Printf(TEXT("ShareEven:%d:%d"), ColumnIndex, GroupId)),
  						FString::Printf(TEXT("Split Even %d"), GroupId), Building->BodyTexture, bOperational, bOperational ? TEXT("") : InactiveReason);
  					for (const FRTS2DResourceRate& Entry : *Columns[ColumnIndex])
  					{
  						if (Entry.SharedGroup != GroupId)
  						{
  							continue;
  						}
  						Add(FName(*FString::Printf(TEXT("ShareFocus:%d:%d:%s"), ColumnIndex, GroupId, *Entry.Resource.ToString())),
  							FString::Printf(TEXT("Focus %s"), *ARTS2DPlayerState::GetResourceDisplayName(Entry.Resource).ToString()), Building->BodyTexture, bOperational, bOperational ? TEXT("") : InactiveReason);
  					}
  				}
  			}
  		}
  	}

	static const TCHAR* SlotKeys[] = {
		TEXT("Q"), TEXT("W"), TEXT("E"), TEXT("R"), TEXT("T"),
		TEXT("A"), TEXT("S"), TEXT("D"), TEXT("F"), TEXT("G"),
		TEXT("Z"), TEXT("X"), TEXT("C") };
	const int32 PageSize = 13;
	const int32 PageCount = FMath::Max(1, FMath::DivideAndRoundUp(All.Num(), PageSize));
	const int32 Page = FMath::Clamp(CommandPage, 0, PageCount - 1);
	const int32 Start = Page * PageSize;

	for (int32 Index = 0; Index < PageSize && Start + Index < All.Num(); ++Index)
	{
		FRTS2DCommand Command = All[Start + Index];
		Command.SlotIndex = Index;
		Command.HotkeyText = FText::FromString(SlotKeys[Index]);
		OutCommands.Add(Command);
	}

	if (PageCount > 1)
	{
		FRTS2DCommand Prev;
		Prev.Id = TEXT("PagePrev");
		Prev.Label = FText::FromString(TEXT("Prev Page"));
		Prev.HotkeyText = FText::FromString(TEXT("PgUp"));
		Prev.SlotIndex = 13;
		Prev.bEnabled = Page > 0;
		Prev.DisabledReason = FText::FromString(TEXT("First page"));
		OutCommands.Add(Prev);

		FRTS2DCommand Next;
		Next.Id = TEXT("PageNext");
		Next.Label = FText::FromString(TEXT("Next Page"));
		Next.HotkeyText = FText::FromString(TEXT("PgDn"));
		Next.SlotIndex = 14;
		Next.bEnabled = Page + 1 < PageCount;
		Next.DisabledReason = FText::FromString(TEXT("Last page"));
		OutCommands.Add(Next);
	}
}

bool ARTS2DPlayerController::ExecuteSlot(int32 SlotIndex)
{
	TArray<FRTS2DCommand> Commands;
	BuildCommandList(Commands);

	for (const FRTS2DCommand& Command : Commands)
	{
		if (Command.SlotIndex != SlotIndex)
		{
			continue;
		}

		if (!Command.bEnabled)
		{
			ShowToast(Command.DisabledReason.IsEmpty() ? FText::FromString(TEXT("Unavailable")) : Command.DisabledReason);
			UE_LOG(LogRTS2D, Warning, TEXT("RTS2D: command %s refused"), *Command.Id.ToString());
			return false;
		}

		UE_LOG(LogRTS2D, Log, TEXT("RTS2D: command %s (slot %d)"), *Command.Id.ToString(), SlotIndex);
		return ExecuteCommandById(Command.Id);
	}

	return false;
}

bool ARTS2DPlayerController::ExecuteCommandById(FName Id)
{
	if (Id == TEXT("Move") || Id == TEXT("Harvest"))
	{
		IssueOrderAtCursor();
		return true;
	}

	if (Id == TEXT("Attack"))
	{
		FVector Point = FVector::ZeroVector;
		AActor* Target = FindHostileUnderCursor(Point);
		if (!Target)
		{
			ShowToast(FText::FromString(TEXT("No enemy under cursor")));
			return false;
		}

		TArray<ARTS2DUnit*> Units;
		GatherSelectedUnits(Units);
		if (Units.Num() == 0)
		{
			return false;
		}
		ServerIssueOrder(Units, Point, Target, ERTS2DOrder::Attack);
		return true;
	}

	if (Id == TEXT("AttackMove"))
	{
		FVector Point = FVector::ZeroVector;
		if (!GetCursorBoardPoint(Point))
		{
			return false;
		}
		IssueAttackMoveToWorld(Point);
		return true;
	}

	if (Id == TEXT("Stop"))
	{
		TArray<ARTS2DUnit*> Units;
		GatherSelectedUnits(Units);
		if (Units.Num() == 0)
		{
			return false;
		}
		ServerStop(Units);
		return true;
	}

	if (Id == TEXT("Rally"))
	{
		FVector Point = FVector::ZeroVector;
		PruneSelection();
		if (!SelectedBuilding || !GetCursorBoardPoint(Point))
		{
			ShowToast(FText::FromString(TEXT("Select a building first")));
			return false;
		}
		ServerSetRally(SelectedBuilding, Point);
		return true;
	}

	if (Id == TEXT("Cancel"))
	{
		PruneSelection();
		if (!SelectedBuilding)
		{
			return false;
		}
		ServerCancelProduction(SelectedBuilding);
		return true;
	}

	const FString CommandId = Id.ToString();
	if (CommandId.StartsWith(TEXT("Build:")))
	{
		BeginBuildingPlacement(FName(*CommandId.RightChop(6)));
		return true;
	}

	if (CommandId.StartsWith(TEXT("Train:")))
	{
		PruneSelection();
		if (!IsValid(SelectedBuilding))
		{
			return false;
		}
		ServerTrain(SelectedBuilding, FName(*CommandId.RightChop(6)));
		return true;
	}

  	if (CommandId.StartsWith(TEXT("Research:")))
  	{
  		PruneSelection();
  		if (!IsValid(SelectedBuilding))
  		{
  			return false;
  		}
  		ServerStartResearch(SelectedBuilding, FName(*CommandId.RightChop(9)));
  		return true;
  	}

  	if (CommandId.StartsWith(TEXT("ShareFocus:")))
  	{
  		FString Rest = CommandId.RightChop(11);
  		int32 First = INDEX_NONE;
  		if (!Rest.FindChar(TEXT(':'), First))
  		{
  			return false;
  		}
  		const int32 ColumnIndex = FCString::Atoi(*Rest.Left(First));
  		Rest = Rest.RightChop(First + 1);
  		int32 Second = INDEX_NONE;
  		if (!Rest.FindChar(TEXT(':'), Second))
  		{
  			return false;
  		}
  		const int32 GroupId = FCString::Atoi(*Rest.Left(Second));
  		const FName Resource(*Rest.RightChop(Second + 1));
  		PruneSelection();
  		if (!IsValid(SelectedBuilding))
  		{
  			return false;
  		}
  		ServerSetProductionShareFocus(SelectedBuilding, ColumnIndex, GroupId, Resource);
  		return true;
  	}

  	if (CommandId.StartsWith(TEXT("ShareEven:")))
  	{
  		FString Rest = CommandId.RightChop(10);
  		int32 First = INDEX_NONE;
  		if (!Rest.FindChar(TEXT(':'), First))
  		{
  			return false;
  		}
  		const int32 ColumnIndex = FCString::Atoi(*Rest.Left(First));
  		const int32 GroupId = FCString::Atoi(*Rest.RightChop(First + 1));
  		PruneSelection();
  		if (!IsValid(SelectedBuilding))
  		{
  			return false;
  		}
  		ServerSetProductionShareEven(SelectedBuilding, ColumnIndex, GroupId);
  		return true;
  	}

	if (Id == TEXT("PageNext"))
	{
		ChangeCommandPage(1);
		return true;
	}

	if (Id == TEXT("PagePrev"))
	{
		ChangeCommandPage(-1);
		return true;
	}

	return false;
}

AActor* ARTS2DPlayerController::FindHostileUnderCursor(FVector& OutPoint)
{
	if (!GetCursorBoardPoint(OutPoint))
	{
		return nullptr;
	}

	TArray<AActor*> Ignore;
	Ignore.Add(this);
	TArray<AActor*> Overlaps;
	TArray<TEnumAsByte<EObjectTypeQuery>> Types;
	Types.Add(UEngineTypes::ConvertToObjectType(ECC_Pawn));
	UKismetSystemLibrary::SphereOverlapActors(this, OutPoint + FVector(0.f, 0.f, 10.f), SelectionRadius, Types, AActor::StaticClass(), Ignore, Overlaps);

	AActor* Best = nullptr;
	float BestDistance = TNumericLimits<float>::Max();
	for (AActor* Actor : Overlaps)
	{
		bool bHostile = false;
		if (const ARTS2DUnit* Unit = Cast<ARTS2DUnit>(Actor))
		{
			bHostile = Unit->GetTeam() != ERTS2DTeam::Player;
		}
		else if (const ARTS2DBuilding* InBuilding = Cast<ARTS2DBuilding>(Actor))
		{
			bHostile = InBuilding->GetTeam() != ERTS2DTeam::Player;
		}

		if (!bHostile)
		{
			continue;
		}

		const float Distance = FVector::Dist2D(Actor->GetActorLocation(), OutPoint);
		if (Distance < BestDistance)
		{
			BestDistance = Distance;
			Best = Actor;
		}
	}
	return Best;
}

void ARTS2DPlayerController::SelectInWorldRect(FVector2D Min, FVector2D Max, bool bAdditive)
{
	PruneSelection();
	if (!bAdditive)
	{
		ClearSelection();
	}

	for (TActorIterator<ARTS2DUnit> It(GetWorld()); It; ++It)
	{
		ARTS2DUnit* Unit = *It;
		if (!IsValid(Unit) || Unit->GetTeam() != ERTS2DTeam::Player)
		{
			continue;
		}

		const FVector Location = Unit->GetActorLocation();
		if (Location.X < Min.X || Location.X > Max.X || Location.Y < Min.Y || Location.Y > Max.Y)
		{
			continue;
		}

		AddToSelection(Unit);
	}
	UE_LOG(LogRTS2D, Log, TEXT("RTS2D: minimap selection %d"), SelectedUnits.Num());
}

void ARTS2DPlayerController::IssueAttackMoveToWorld(const FVector& WorldLocation)
{
	PruneSelection();

	TArray<ARTS2DUnit*> Units;
	GatherSelectedUnits(Units);
	if (Units.Num() == 0)
	{
		ShowToast(FText::FromString(TEXT("No units selected")));
		return;
	}

	ServerIssueOrder(Units, WorldLocation, nullptr, ERTS2DOrder::AttackMove);
}

void ARTS2DPlayerController::FocusBoardPoint(const FVector2D& World)
{
	if (!CameraPawn)
	{
		CameraPawn = Cast<ARTS2DCameraPawn>(GetPawn());
	}
	if (CameraPawn)
	{
		CameraPawn->FocusOn(FVector(World.X, World.Y, CameraPawn->GetActorLocation().Z));
	}
}

void ARTS2DPlayerController::ShowToast(const FText& Message, float Seconds)
{
	ToastText = Message;
	ToastExpireTime = (GetWorld() ? GetWorld()->GetTimeSeconds() : 0.f) + Seconds;
}

FText ARTS2DPlayerController::GetToast() const
{
	if (GetWorld() && GetWorld()->GetTimeSeconds() < ToastExpireTime)
	{
		return ToastText;
	}
	return FText::GetEmpty();
}

void ARTS2DPlayerController::ServerStop_Implementation(const TArray<ARTS2DUnit*>& Units)
{
	UE_LOG(LogRTS2D, Log, TEXT("RTS2D: server stop for %d units"), Units.Num());
	for (ARTS2DUnit* Unit : Units)
	{
		if (IsValid(Unit) && Unit->GetTeam() == ERTS2DTeam::Player)
		{
			Unit->StopMovement();
		}
	}
}

void ARTS2DPlayerController::ServerSetRally_Implementation(ARTS2DBuilding* Building, FVector WorldLocation)
{
	if (IsValid(Building))
	{
		Building->SetRallyLocation(WorldLocation);
	}
}

void ARTS2DPlayerController::ServerCancelProduction_Implementation(ARTS2DBuilding* Building)
{
	if (IsValid(Building))
	{
		Building->CancelProduction();
	}
}
