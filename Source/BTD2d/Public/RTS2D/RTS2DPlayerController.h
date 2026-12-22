// Mouse and touch RTS controller: selection, camera and server-authoritative orders.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/PlayerController.h"
#include "RTS2D/RTS2DTypes.h"
#include "RTS2DPlayerController.generated.h"

class ARTS2DUnit;
class ARTS2DBuilding;
	class ARTS2DBoard;
class ARTS2DCameraPawn;
	class UUserWidget;

UCLASS()
class BTD2D_API ARTS2DPlayerController : public APlayerController
{
	GENERATED_BODY()

public:
	ARTS2DPlayerController();

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Selection")
	float SelectionRadius = 150.f;

	const TArray<TObjectPtr<ARTS2DUnit>>& GetSelectedUnits() const { return SelectedUnits; }

	UFUNCTION(BlueprintPure, Category = "Selection")
	int32 GetSelectedCount() const { return SelectedUnits.Num(); }

	UFUNCTION(BlueprintPure, Category = "Selection")
	ARTS2DBuilding* GetSelectedBuilding() const { return SelectedBuilding; }

	/** Analytic cursor pick: camera ray against the Z = 0 board plane. */
	UFUNCTION(BlueprintPure, Category = "Selection")
	bool GetCursorBoardPoint(FVector& OutPoint) const;

	UFUNCTION(BlueprintCallable, Category = "Selection")
	void SelectAtCursor(bool bAdditive);

	UFUNCTION(BlueprintCallable, Category = "Commands")
	void IssueOrderAtCursor();

	UFUNCTION(BlueprintCallable, Category = "Commands")
	void TrainSelectedBuilding();

	/** Enters placement mode for a building row; refused with a toast when locked or unaffordable. */
	UFUNCTION(BlueprintCallable, Category = "Commands")
	void BeginBuildingPlacement(FName InBuildingId);

	UFUNCTION(BlueprintCallable, Category = "Commands")
	void CancelBuildingPlacement();

	UFUNCTION(BlueprintPure, Category = "Commands")
	bool IsPlacingBuilding() const { return bPlacingBuilding; }

	UFUNCTION(BlueprintPure, Category = "Commands")
	FName GetPendingBuildingId() const { return PendingBuildingId; }

	/** Class spawned for placed buildings; defaults to the plain building actor. */
	UPROPERTY(EditDefaultsOnly, Category = "Commands")
	TSubclassOf<ARTS2DBuilding> PlaceableBuildingClass;

	/** Console hook for tests: places a building at a world point through the same validated path. */
	UFUNCTION(Exec)
	void RTS2DPlaceBuilding(FName BuildingId, float X, float Y);

  	UFUNCTION(Exec)
  	void RTS2DGrantResource(FName Resource, float Amount);

  	UFUNCTION(Exec)
  	void RTS2DSetResource(FName Resource, float Amount);

  	UFUNCTION(Exec)
  	void RTS2DQueueResearch(FName ResearchId);

  	UFUNCTION(Exec)
  	void RTS2DSetProductionShare(int32 Column, int32 Group, FName Resource);

  	UFUNCTION(Exec)
  	void RTS2DSetProductionShareEven(int32 Column, int32 Group);

	/** Marquee state, for the HUD's screen-space selection rectangle. */
	UFUNCTION(BlueprintPure, Category = "Selection")
	bool IsMarqueeActive() const { return bDragging; }

	UFUNCTION(BlueprintPure, Category = "Selection")
	FVector2D GetMarqueeStart() const { return DragStart; }

	UFUNCTION(BlueprintPure, Category = "Selection")
	FVector2D GetMarqueeCurrent() const { return DragCurrent; }

	/** The command card's contents for the current selection, at fixed SC2 grid slots. */
	UFUNCTION(BlueprintCallable, Category = "Commands")
	void BuildCommandList(TArray<FRTS2DCommand>& OutCommands) const;

	/** Runs the command sitting in SlotIndex, or reports why it cannot run. */
	UFUNCTION(BlueprintCallable, Category = "Commands")
	bool ExecuteSlot(int32 SlotIndex);

	UFUNCTION(BlueprintCallable, Category = "Commands")
	void ChangeCommandPage(int32 Delta);

	UFUNCTION(BlueprintPure, Category = "Commands")
	int32 GetCommandPage() const { return CommandPage; }

	/** Selects every player unit whose XY lies inside the world rectangle. */
	UFUNCTION(BlueprintCallable, Category = "Selection")
	void SelectInWorldRect(FVector2D Min, FVector2D Max, bool bAdditive);

	UFUNCTION(BlueprintCallable, Category = "Commands")
	void IssueAttackMoveToWorld(const FVector& WorldLocation);

	UFUNCTION(BlueprintCallable, Category = "Camera")
	void FocusBoardPoint(const FVector2D& World);

	/** Widget shown at match start; its buttons call ChooseFaction. */
	UPROPERTY(EditDefaultsOnly, Category = "Faction")
	TSubclassOf<UUserWidget> FactionSelectWidgetClass;

	UFUNCTION(BlueprintCallable, Category = "Faction")
	void ChooseFaction(ERTS2DFaction NewFaction);

	UFUNCTION(BlueprintPure, Category = "Faction")
	bool IsChoosingFaction() const { return bAwaitingFaction; }

	/** Console hooks that drive the stage ladder from a test session. */
	UFUNCTION(Exec)
	void RTS2DSetControl(float Percent);

	UFUNCTION(Exec)
	void RTS2DAddBody(int32 Count);

	UFUNCTION(Exec)
	void RTS2DAddSystem(int32 Count);

	UFUNCTION(Exec)
	void RTS2DSetIntergalactic(int32 bPresent);

	/** Toast line for refused commands; empty once it expires. */
	UFUNCTION(BlueprintPure, Category = "Commands")
	FText GetToast() const;

	void ShowToast(const FText& Message, float Seconds = 2.5f);

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;
	virtual void SetupInputComponent() override;

protected:
	UPROPERTY()
	TArray<TObjectPtr<ARTS2DUnit>> SelectedUnits;

	UPROPERTY()
	TObjectPtr<ARTS2DBuilding> SelectedBuilding;

	UPROPERTY()
	TObjectPtr<ARTS2DCameraPawn> CameraPawn;

	UPROPERTY()
	TObjectPtr<UUserWidget> FactionSelectWidget;

	UPROPERTY()
	TObjectPtr<ARTS2DBuilding> PreviewBuilding;

	bool bPlacingBuilding = false;
	FName PendingBuildingId;
	int32 CommandPage = 0;

	bool bAwaitingFaction = false;

	bool bDragging = false;
	FVector2D DragStart = FVector2D::ZeroVector;
	FVector2D DragCurrent = FVector2D::ZeroVector;

	void HandleLeftPressed();
	void HandleLeftReleased();
	void HandleRightPressed();
	void HandleWheel(float Value);
	void HandleResetCamera();
	void HandleTrainKey();
	void HandlePageUp();
	void HandlePageDown();

	void UpdateBuildingPlacement();
	void ConfirmBuildingPlacement();
	bool FindPlacement(const FVector& Cursor, FVector& OutLocation, float& OutHalfExtent) const;
	ARTS2DBoard* FindBoard() const;

	void AddToSelection(ARTS2DUnit* Unit);
	void ClearSelection();
	void PruneSelection();
	void MarqueeSelect(bool bAdditive);
	FVector2D GetMouseScreenPosition() const;

	UFUNCTION(Server, Reliable)
	void ServerIssueOrder(const TArray<ARTS2DUnit*>& Units, FVector Location, AActor* Target, ERTS2DOrder OrderType);

	UFUNCTION(Server, Reliable)
	void ServerTrain(ARTS2DBuilding* Building, FName UnitId);

	UFUNCTION(Server, Reliable)
	void ServerPlaceBuilding(FName InBuildingId, FVector Location);

  	UFUNCTION(Server, Reliable)
  	void ServerStartResearch(ARTS2DBuilding* Building, FName ResearchId);

  	UFUNCTION(Server, Reliable)
  	void ServerSetProductionShareFocus(ARTS2DBuilding* Building, int32 Column, int32 Group, FName Resource);

  	UFUNCTION(Server, Reliable)
  	void ServerSetProductionShareEven(ARTS2DBuilding* Building, int32 Column, int32 Group);

	UFUNCTION(Server, Reliable)
	void ServerStop(const TArray<ARTS2DUnit*>& Units);

	UFUNCTION(Server, Reliable)
	void ServerSetRally(ARTS2DBuilding* Building, FVector WorldLocation);

	UFUNCTION(Server, Reliable)
	void ServerCancelProduction(ARTS2DBuilding* Building);

	UFUNCTION(Server, Reliable)
	void ServerChooseFaction(ERTS2DFaction NewFaction);

	UFUNCTION()
	void HandleFactionArtifact();

	UFUNCTION()
	void HandleFactionSporocae();

	UFUNCTION()
	void HandleFactionReptiloid();

	UFUNCTION()
	void HandleFactionSydonian();

	void BindFactionButtons();

	AActor* FindHostileUnderCursor(FVector& OutPoint);
	void GatherSelectedUnits(TArray<ARTS2DUnit*>& OutUnits) const;
	bool ExecuteCommandById(FName Id);
	void HandleCommandKey(FKey Key);

	FText ToastText;
	float ToastExpireTime = 0.f;

	/** Screen-edge band, in pixels, that scrolls the camera. */
	float EdgeScrollBand = 12.f;
};
