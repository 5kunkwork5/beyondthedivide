// StarCraft-style command interface: top resource/stage bar, minimap, selection panel,
// 5x3 command card, queue strip, placement banner, tooltips and the resource codex drawer.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/HUD.h"
#include "RTS2DHUD.generated.h"

class UUserWidget;
class UTextBlock;
class UImage;
class UProgressBar;
class UWidget;
class UButton;
class UTexture2D;
class URTS2DMinimapWidget;
class URTS2DCommandCardWidget;
class ARTS2DPlayerController;
class ARTS2DBuilding;
class ARTS2DUnit;

UCLASS()
class BTD2D_API ARTS2DHUD : public AHUD
{
	GENERATED_BODY()

public:
	ARTS2DHUD();

	virtual void BeginPlay() override;
	virtual void Tick(float DeltaSeconds) override;

	/** True when the pointer sits over a HUD panel that should swallow edge scrolling. */
	UFUNCTION(BlueprintPure, Category = "HUD")
	bool IsPointerOverHUD() const;

protected:
	UPROPERTY(EditAnywhere, Category = "HUD")
	TSubclassOf<UUserWidget> HUDWidgetClass;

	UPROPERTY()
	TObjectPtr<UUserWidget> HUDWidget;

	UPROPERTY() TObjectPtr<UWidget> ResourcePanel;
	UPROPERTY() TObjectPtr<UTextBlock> SupplyText;
	UPROPERTY() TObjectPtr<UTextBlock> MatchText;
	UPROPERTY() TObjectPtr<UTextBlock> FactionText;
	UPROPERTY() TObjectPtr<UTextBlock> StageText;
	UPROPERTY() TObjectPtr<UTextBlock> StageObjectiveText;
	UPROPERTY() TObjectPtr<UProgressBar> StageBar;
	UPROPERTY() TArray<TObjectPtr<UTextBlock>> ChipTexts;
	UPROPERTY() TArray<TObjectPtr<UImage>> ChipIcons;
	UPROPERTY() TArray<TObjectPtr<UWidget>> ChipWidgets;
	UPROPERTY() TObjectPtr<UButton> ResourcesButton;

	UPROPERTY() TObjectPtr<UTextBlock> SelectionNameText;
	UPROPERTY() TObjectPtr<UTextBlock> SelectionStatsText;
	UPROPERTY() TObjectPtr<UTextBlock> SelectionCountText;
	UPROPERTY() TObjectPtr<UTextBlock> ToastText;
	UPROPERTY() TObjectPtr<UProgressBar> HealthBar;
	UPROPERTY() TObjectPtr<UImage> PortraitImage;
	UPROPERTY() TObjectPtr<UImage> MarqueeImage;

	UPROPERTY() TObjectPtr<URTS2DMinimapWidget> MinimapWidget;
	UPROPERTY() TObjectPtr<URTS2DCommandCardWidget> CommandCard;

	UPROPERTY() TArray<TObjectPtr<UProgressBar>> QueueBars;
	UPROPERTY() TArray<TObjectPtr<UImage>> QueueIcons;

	UPROPERTY() TObjectPtr<UWidget> MinimapPanel;
	UPROPERTY() TObjectPtr<UWidget> InfoPanel;
	UPROPERTY() TObjectPtr<UWidget> CommandPanel;
	UPROPERTY() TObjectPtr<UWidget> QueuePanel;

	UPROPERTY() TObjectPtr<UWidget> PlacementBanner;
	UPROPERTY() TObjectPtr<UTextBlock> PlacementText;

	UPROPERTY() TObjectPtr<UWidget> TooltipPanel;
	UPROPERTY() TObjectPtr<UTextBlock> TooltipNameText;
	UPROPERTY() TObjectPtr<UTextBlock> TooltipCostText;
	UPROPERTY() TObjectPtr<UTextBlock> TooltipReasonText;

	UPROPERTY() TObjectPtr<UWidget> DrawerPanel;
	UPROPERTY() TObjectPtr<UButton> DrawerCloseButton;
	UPROPERTY() TObjectPtr<UButton> DrawerPrevButton;
	UPROPERTY() TObjectPtr<UButton> DrawerNextButton;
	UPROPERTY() TArray<TObjectPtr<UButton>> DrawerRowButtons;
	UPROPERTY() TArray<TObjectPtr<UTextBlock>> DrawerRowTexts;
	UPROPERTY() TArray<TObjectPtr<UImage>> DrawerRowIcons;
	UPROPERTY() TObjectPtr<UTextBlock> DrawerPageText;
	UPROPERTY() TObjectPtr<UTextBlock> DrawerDetailText;
	UPROPERTY() TObjectPtr<UImage> DrawerDetailIcon;

	bool bDrawerOpen = false;
	int32 DrawerPage = 0;
	FName SelectedResource;
	TArray<FName> DrawerResources;

	UFUNCTION() void HandleResourcesButton();
	UFUNCTION() void HandleDrawerClose();
	UFUNCTION() void HandleDrawerPrev();
	UFUNCTION() void HandleDrawerNext();
	UFUNCTION() void HandleDrawerRow0();
	UFUNCTION() void HandleDrawerRow1();
	UFUNCTION() void HandleDrawerRow2();
	UFUNCTION() void HandleDrawerRow3();
	UFUNCTION() void HandleDrawerRow4();
	UFUNCTION() void HandleDrawerRow5();
	UFUNCTION() void HandleDrawerRow6();
	UFUNCTION() void HandleDrawerRow7();

	void SelectDrawerRow(int32 RowIndex);
	void UpdateEconomy(ARTS2DPlayerController* PC);
	void UpdateCivilization(ARTS2DPlayerController* PC);
	void UpdateSelection(ARTS2DPlayerController* PC);
	void UpdateQueue(ARTS2DPlayerController* PC);
	void UpdateMarquee(ARTS2DPlayerController* PC);
	void UpdateCommandCard(ARTS2DPlayerController* PC);
	void UpdateTooltip(ARTS2DPlayerController* PC);
	void UpdatePlacementBanner(ARTS2DPlayerController* PC);
	void UpdateDrawer(ARTS2DPlayerController* PC);
	void RebuildDrawerResources(ARTS2DPlayerController* PC);
	void SetSelectionPanel(const FText& Name, const FText& Stats, const FText& Count, float HealthPercent, UTexture2D* Portrait);

	int32 CachedUnitCount = -1;
	TWeakObjectPtr<ARTS2DBuilding> CachedBuilding;
	int32 CachedStockSignature = -1;
	int32 CachedQueueCount = -1;
	int32 CachedCivStage = -1;
	int32 CachedResearchCount = -1;
};
