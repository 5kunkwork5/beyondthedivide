#include "RTS2D/RTS2DHUD.h"

#include "Blueprint/UserWidget.h"
#include "Components/Button.h"
#include "Components/CanvasPanelSlot.h"
#include "Components/Image.h"
#include "Components/ProgressBar.h"
#include "Components/TextBlock.h"
#include "Components/Widget.h"
#include "Engine/DataTable.h"
#include "Engine/Texture2D.h"
#include "InputCoreTypes.h"
#include "RTS2D/RTS2DBuilding.h"
#include "RTS2D/RTS2DCommandCard.h"
#include "RTS2D/RTS2DGameState.h"
#include "RTS2D/RTS2DLog.h"
#include "RTS2D/RTS2DMinimap.h"
#include "RTS2D/RTS2DPlayerController.h"
#include "RTS2D/RTS2DPlayerState.h"
#include "RTS2D/RTS2DUnit.h"

namespace
{
	constexpr int32 QueueSlots = 5;
	constexpr int32 ChipCount = 6;
	constexpr int32 DrawerRows = 8;

	FString FormatAmount(float Value)
	{
		const float AbsValue = FMath::Abs(Value);
		if (AbsValue >= 100.f)
		{
			return FString::Printf(TEXT("%.0f"), Value);
		}
		if (AbsValue >= 10.f)
		{
			return FString::Printf(TEXT("%.1f"), Value);
		}
		return FString::Printf(TEXT("%.2f"), Value);
	}

	FString FormatRateSuffix(float Net)
	{
		if (FMath::Abs(Net) < 0.005f)
		{
			return FString();
		}
		return FString::Printf(TEXT("  %s%s/s"), Net > 0.f ? TEXT("+") : TEXT("-"), *FormatAmount(FMath::Abs(Net)));
	}

	FString Shorten(const FString& Name, int32 MaxChars)
	{
		if (Name.Len() <= MaxChars)
		{
			return Name;
		}
		return Name.Left(FMath::Max(1, MaxChars - 2)) + TEXT("..");
	}

	FString CategoryShort(ERTS2DResourceCategory Category)
	{
		switch (Category)
		{
		case ERTS2DResourceCategory::RawFlora: return TEXT("Raw Flora");
		case ERTS2DResourceCategory::RawFauna: return TEXT("Raw Fauna");
		case ERTS2DResourceCategory::RawInorganic: return TEXT("Raw Inorganic");
		case ERTS2DResourceCategory::RawOrganic: return TEXT("Raw Organic");
		case ERTS2DResourceCategory::RawMetalsMinerals: return TEXT("Metals & Minerals");
		case ERTS2DResourceCategory::DerivedBiological: return TEXT("Derived Bio");
		case ERTS2DResourceCategory::DerivedInorganic: return TEXT("Derived Inorganic");
		case ERTS2DResourceCategory::Exotic: return TEXT("Exotic");
		case ERTS2DResourceCategory::EnergyFlow: return TEXT("Energy Flow");
		case ERTS2DResourceCategory::NucleicAcid: return TEXT("Nucleic Acid");
		}
		return TEXT("Resource");
	}

	FString CategoryFull(ERTS2DResourceCategory Category)
	{
		switch (Category)
		{
		case ERTS2DResourceCategory::RawFlora: return TEXT("Raw - Flora");
		case ERTS2DResourceCategory::RawFauna: return TEXT("Raw - Fauna");
		case ERTS2DResourceCategory::RawInorganic: return TEXT("Raw - Inorganic");
		case ERTS2DResourceCategory::RawOrganic: return TEXT("Raw - Organic");
		case ERTS2DResourceCategory::RawMetalsMinerals: return TEXT("Raw - Metals and Minerals");
		case ERTS2DResourceCategory::DerivedBiological: return TEXT("Derived - Biological");
		case ERTS2DResourceCategory::DerivedInorganic: return TEXT("Derived - Inorganic");
		case ERTS2DResourceCategory::Exotic: return TEXT("Exotic");
		case ERTS2DResourceCategory::EnergyFlow: return TEXT("Energy Flow");
		case ERTS2DResourceCategory::NucleicAcid: return TEXT("Nucleic Acid");
		}
		return TEXT("Resource");
	}

	FString StateLabel(ERTS2DResourceState State)
	{
		switch (State)
		{
		case ERTS2DResourceState::Raw: return TEXT("Raw only");
		case ERTS2DResourceState::Processed: return TEXT("Processed only");
		case ERTS2DResourceState::Both: return TEXT("Raw or processed");
		case ERTS2DResourceState::Flow: return TEXT("Flow only");
		}
		return TEXT("Raw");
	}

	FString FormatResourceList(const TArray<FRTS2DResourceAmount>& List)
	{
		FString Text;
		for (const FRTS2DResourceAmount& Entry : List)
		{
			if (Entry.Amount <= 0.f || Entry.Resource.IsNone())
			{
				continue;
			}
			if (!Text.IsEmpty())
			{
				Text += TEXT(" + ");
			}
			Text += FString::Printf(TEXT("%s %s"), *FormatAmount(Entry.Amount), *ARTS2DPlayerState::GetResourceDisplayName(Entry.Resource).ToString());
		}
		return Text.IsEmpty() ? TEXT("nothing") : Text;
	}

	FName MakeShareKey(int32 ColumnIndex, int32 GroupId, FName Resource)
	{
		return FName(*FString::Printf(TEXT("%d:%d:%s"), ColumnIndex, GroupId, *Resource.ToString()));
	}

	void AppendSharedGroupLines(const ARTS2DBuilding* Building, int32 ColumnIndex, const TCHAR* Label, const TArray<FRTS2DResourceRate>& Column, FString& Stats)
	{
		TArray<int32> Groups;
		for (const FRTS2DResourceRate& Entry : Column)
		{
			if (Entry.SharedGroup >= 0 && !Groups.Contains(Entry.SharedGroup))
			{
				Groups.Add(Entry.SharedGroup);
			}
		}
		if (Groups.IsEmpty())
		{
			return;
		}

		const TMap<FName, float>& Shares = Building->GetProductionShares();
		for (const int32 GroupId : Groups)
		{
			float TotalWeight = 0.f;
			float Capacity = 0.f;
			for (const FRTS2DResourceRate& Entry : Column)
			{
				if (Entry.SharedGroup == GroupId)
				{
					const float* Weight = Shares.Find(MakeShareKey(ColumnIndex, GroupId, Entry.Resource));
					TotalWeight += Weight ? *Weight : 1.f;
					Capacity = FMath::Max(Capacity, Entry.SharedCapacityPerSecond);
				}
			}
			if (TotalWeight <= KINDA_SMALL_NUMBER)
			{
				continue;
			}

			FString Parts;
			for (const FRTS2DResourceRate& Entry : Column)
			{
				if (Entry.SharedGroup != GroupId)
				{
					continue;
				}
				const float* WeightPtr = Shares.Find(MakeShareKey(ColumnIndex, GroupId, Entry.Resource));
				const float Weight = WeightPtr ? *WeightPtr : 1.f;
				float Rate = Entry.SharedCapacityPerSecond * Weight / TotalWeight;
				if (Entry.MaxPerSecond > 0.f)
				{
					Rate = FMath::Min(Rate, Entry.MaxPerSecond);
				}
				if (!Parts.IsEmpty())
				{
					Parts += TEXT("  ");
				}
				Parts += FString::Printf(TEXT("%s %s/s"), *ARTS2DPlayerState::GetResourceDisplayName(Entry.Resource).ToString(), *FormatAmount(Rate));
			}
			Stats += FString::Printf(TEXT("\n%s split (%s/s shared): %s"), Label, *FormatAmount(Capacity), *Parts);
		}
	}
}

ARTS2DHUD::ARTS2DHUD()
{
	PrimaryActorTick.bCanEverTick = true;
}

void ARTS2DHUD::BeginPlay()
{
	Super::BeginPlay();

	if (!HUDWidgetClass)
	{
		HUDWidgetClass = LoadClass<UUserWidget>(nullptr, TEXT("/Game/RTS2D/UI/WBP_RTS2DHUD.WBP_RTS2DHUD_C"));
	}

	APlayerController* PC = GetOwningPlayerController();
	if (!PC || !HUDWidgetClass)
	{
		UE_LOG(LogRTS2D, Warning, TEXT("RTS2D: HUD widget class missing"));
		return;
	}

	HUDWidget = CreateWidget<UUserWidget>(PC, HUDWidgetClass);
	if (!HUDWidget)
	{
		return;
	}
	HUDWidget->AddToViewport();

	auto Find = [this](const TCHAR* Name) { return HUDWidget->GetWidgetFromName(Name); };

	ResourcePanel = Find(TEXT("TopBar"));
	SupplyText = Cast<UTextBlock>(Find(TEXT("TxtSupply")));
	MatchText = Cast<UTextBlock>(Find(TEXT("TxtMatch")));
	FactionText = Cast<UTextBlock>(Find(TEXT("TxtFaction")));
	StageText = Cast<UTextBlock>(Find(TEXT("TxtStage")));
	StageObjectiveText = Cast<UTextBlock>(Find(TEXT("TxtStageObjective")));
	StageBar = Cast<UProgressBar>(Find(TEXT("PB_Stage")));
	ResourcesButton = Cast<UButton>(Find(TEXT("BtnResources")));

	ChipTexts.Reset();
	ChipIcons.Reset();
	ChipWidgets.Reset();
	for (int32 Index = 0; Index < ChipCount; ++Index)
	{
		ChipTexts.Add(Cast<UTextBlock>(Find(*FString::Printf(TEXT("TxtChip%d"), Index))));
		ChipIcons.Add(Cast<UImage>(Find(*FString::Printf(TEXT("ChipIcon%d"), Index))));
		ChipWidgets.Add(Find(*FString::Printf(TEXT("Chip%d"), Index)));
	}

	SelectionNameText = Cast<UTextBlock>(Find(TEXT("TxtSelName")));
	SelectionStatsText = Cast<UTextBlock>(Find(TEXT("TxtSelStats")));
	SelectionCountText = Cast<UTextBlock>(Find(TEXT("TxtSelCount")));
	ToastText = Cast<UTextBlock>(Find(TEXT("TxtToast")));
	HealthBar = Cast<UProgressBar>(Find(TEXT("PB_Health")));
	PortraitImage = Cast<UImage>(Find(TEXT("ImgPortrait")));
	MarqueeImage = Cast<UImage>(Find(TEXT("ImgMarquee")));
	MinimapWidget = Cast<URTS2DMinimapWidget>(Find(TEXT("MinimapWidget")));
	CommandCard = Cast<URTS2DCommandCardWidget>(Find(TEXT("CommandCard")));

	MinimapPanel = Find(TEXT("MiniPanel"));
	InfoPanel = Find(TEXT("InfoPanel"));
	CommandPanel = Find(TEXT("CommandPanel"));
	QueuePanel = Find(TEXT("QueuePanel"));

	PlacementBanner = Find(TEXT("PlacementBanner"));
	PlacementText = Cast<UTextBlock>(Find(TEXT("TxtPlacement")));

	TooltipPanel = Find(TEXT("TooltipPanel"));
	TooltipNameText = Cast<UTextBlock>(Find(TEXT("TxtTooltipName")));
	TooltipCostText = Cast<UTextBlock>(Find(TEXT("TxtTooltipCost")));
	TooltipReasonText = Cast<UTextBlock>(Find(TEXT("TxtTooltipReason")));

	DrawerPanel = Find(TEXT("DrawerPanel"));
	DrawerCloseButton = Cast<UButton>(Find(TEXT("BtnDrawerClose")));
	DrawerPrevButton = Cast<UButton>(Find(TEXT("BtnDrawerPrev")));
	DrawerNextButton = Cast<UButton>(Find(TEXT("BtnDrawerNext")));
	DrawerPageText = Cast<UTextBlock>(Find(TEXT("TxtDrawerPage")));
	DrawerDetailText = Cast<UTextBlock>(Find(TEXT("TxtDrawerDetail")));
	DrawerRowButtons.Reset();
	DrawerRowTexts.Reset();
	DrawerRowIcons.Reset();
	for (int32 Index = 0; Index < DrawerRows; ++Index)
	{
		DrawerRowButtons.Add(Cast<UButton>(Find(*FString::Printf(TEXT("DrawerBtn%d"), Index))));
		DrawerRowTexts.Add(Cast<UTextBlock>(Find(*FString::Printf(TEXT("TxtDrawerRow%d"), Index))));
		DrawerRowIcons.Add(Cast<UImage>(Find(*FString::Printf(TEXT("DrawerIcon%d"), Index))));
	}
	DrawerDetailIcon = Cast<UImage>(Find(TEXT("DrawerDetailIcon")));

	QueueBars.Reset();
	QueueIcons.Reset();
	for (int32 Index = 0; Index < QueueSlots; ++Index)
	{
		QueueBars.Add(Cast<UProgressBar>(Find(*FString::Printf(TEXT("QueueBar%d"), Index))));
		QueueIcons.Add(Cast<UImage>(Find(*FString::Printf(TEXT("QueueIcon%d"), Index))));
	}

	if (MarqueeImage)
	{
		MarqueeImage->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (DrawerPanel)
	{
		DrawerPanel->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (TooltipPanel)
	{
		TooltipPanel->SetVisibility(ESlateVisibility::Collapsed);
	}
	if (PlacementBanner)
	{
		PlacementBanner->SetVisibility(ESlateVisibility::Collapsed);
	}

	if (ResourcesButton)
	{
		ResourcesButton->OnClicked.AddDynamic(this, &ARTS2DHUD::HandleResourcesButton);
	}
	if (DrawerCloseButton)
	{
		DrawerCloseButton->OnClicked.AddDynamic(this, &ARTS2DHUD::HandleDrawerClose);
	}
	if (DrawerPrevButton)
	{
		DrawerPrevButton->OnClicked.AddDynamic(this, &ARTS2DHUD::HandleDrawerPrev);
	}
	if (DrawerNextButton)
	{
		DrawerNextButton->OnClicked.AddDynamic(this, &ARTS2DHUD::HandleDrawerNext);
	}
	if (DrawerRowButtons.Num() >= 8)
	{
		if (DrawerRowButtons[0]) { DrawerRowButtons[0]->OnClicked.AddDynamic(this, &ARTS2DHUD::HandleDrawerRow0); }
		if (DrawerRowButtons[1]) { DrawerRowButtons[1]->OnClicked.AddDynamic(this, &ARTS2DHUD::HandleDrawerRow1); }
		if (DrawerRowButtons[2]) { DrawerRowButtons[2]->OnClicked.AddDynamic(this, &ARTS2DHUD::HandleDrawerRow2); }
		if (DrawerRowButtons[3]) { DrawerRowButtons[3]->OnClicked.AddDynamic(this, &ARTS2DHUD::HandleDrawerRow3); }
		if (DrawerRowButtons[4]) { DrawerRowButtons[4]->OnClicked.AddDynamic(this, &ARTS2DHUD::HandleDrawerRow4); }
		if (DrawerRowButtons[5]) { DrawerRowButtons[5]->OnClicked.AddDynamic(this, &ARTS2DHUD::HandleDrawerRow5); }
		if (DrawerRowButtons[6]) { DrawerRowButtons[6]->OnClicked.AddDynamic(this, &ARTS2DHUD::HandleDrawerRow6); }
		if (DrawerRowButtons[7]) { DrawerRowButtons[7]->OnClicked.AddDynamic(this, &ARTS2DHUD::HandleDrawerRow7); }
	}

	UE_LOG(LogRTS2D, Log, TEXT("RTS2D: HUD ready (minimap %s, card %s, topbar %s, drawer %s)"),
		MinimapWidget ? TEXT("bound") : TEXT("missing"),
		CommandCard ? TEXT("bound") : TEXT("missing"),
		ResourcePanel ? TEXT("bound") : TEXT("missing"),
		DrawerPanel ? TEXT("bound") : TEXT("missing"));
}

void ARTS2DHUD::HandleResourcesButton()
{
	bDrawerOpen = !bDrawerOpen;
	if (bDrawerOpen)
	{
		DrawerPage = 0;
	}
}

void ARTS2DHUD::HandleDrawerClose()
{
	bDrawerOpen = false;
}

void ARTS2DHUD::HandleDrawerPrev()
{
	DrawerPage = FMath::Max(0, DrawerPage - 1);
}

void ARTS2DHUD::HandleDrawerNext()
{
	DrawerPage = DrawerPage + 1;
}

void ARTS2DHUD::SelectDrawerRow(int32 RowIndex)
{
	const int32 ListIndex = DrawerPage * DrawerRows + RowIndex;
	if (DrawerResources.IsValidIndex(ListIndex))
	{
		SelectedResource = DrawerResources[ListIndex];
	}
}

void ARTS2DHUD::HandleDrawerRow0() { SelectDrawerRow(0); }
void ARTS2DHUD::HandleDrawerRow1() { SelectDrawerRow(1); }
void ARTS2DHUD::HandleDrawerRow2() { SelectDrawerRow(2); }
void ARTS2DHUD::HandleDrawerRow3() { SelectDrawerRow(3); }
void ARTS2DHUD::HandleDrawerRow4() { SelectDrawerRow(4); }
void ARTS2DHUD::HandleDrawerRow5() { SelectDrawerRow(5); }
void ARTS2DHUD::HandleDrawerRow6() { SelectDrawerRow(6); }
void ARTS2DHUD::HandleDrawerRow7() { SelectDrawerRow(7); }

void ARTS2DHUD::Tick(float DeltaSeconds)
{
	Super::Tick(DeltaSeconds);

	ARTS2DPlayerController* PC = Cast<ARTS2DPlayerController>(GetOwningPlayerController());
	if (!PC)
	{
		return;
	}

	if (PC->WasInputKeyJustPressed(EKeys::F1))
	{
		HandleResourcesButton();
	}

	UpdateEconomy(PC);
	UpdateCivilization(PC);
	UpdateSelection(PC);
	UpdateQueue(PC);
	UpdateMarquee(PC);
	UpdateCommandCard(PC);
	UpdateTooltip(PC);
	UpdatePlacementBanner(PC);
	UpdateDrawer(PC);

	if (ToastText)
	{
		const FText Toast = PC->GetToast();
		ToastText->SetText(Toast);
		ToastText->SetVisibility(Toast.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}
}

void ARTS2DHUD::UpdateEconomy(ARTS2DPlayerController* PC)
{
	if (const ARTS2DPlayerState* PS = PC->GetPlayerState<ARTS2DPlayerState>())
	{
		if (SupplyText)
		{
			SupplyText->SetText(FText::FromString(FString::Printf(TEXT("Supply %d/%d"), PS->GetSupplyUsed(), PS->GetSupplyCap())));
		}

		TArray<FRTS2DResourceAmount> Active;
		for (const FRTS2DResourceAmount& Entry : PS->GetStockpiles())
		{
			if (!Entry.Resource.IsNone() && Entry.Resource != FName(TEXT("Population")) && Entry.Amount > 0.0005f)
			{
				Active.Add(Entry);
			}
		}
		Active.Sort([](const FRTS2DResourceAmount& A, const FRTS2DResourceAmount& B)
		{
			return A.Amount > B.Amount;
		});

		for (int32 Index = 0; Index < ChipCount; ++Index)
		{
			const bool bShow = Index < Active.Num();
			if (ChipWidgets.IsValidIndex(Index) && ChipWidgets[Index])
			{
				ChipWidgets[Index]->SetVisibility(bShow ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
			}
			if (bShow && ChipTexts.IsValidIndex(Index) && ChipTexts[Index])
			{
				const FName Resource = Active[Index].Resource;
				const float Net = PS->GetIncomeRate(Resource) - PS->GetUpkeepRate(Resource);
				ChipTexts[Index]->SetText(FText::FromString(FString::Printf(TEXT("%s  %s%s"),
					*Shorten(ARTS2DPlayerState::GetResourceDisplayName(Resource).ToString(), 16), *FormatAmount(Active[Index].Amount), *FormatRateSuffix(Net))));
				if (ChipIcons.IsValidIndex(Index) && ChipIcons[Index])
				{
					if (UTexture2D* Icon = ARTS2DPlayerState::GetResourceIcon(Resource))
					{
						ChipIcons[Index]->SetBrushFromTexture(Icon, false);
						ChipIcons[Index]->SetVisibility(ESlateVisibility::HitTestInvisible);
					}
					else
					{
						ChipIcons[Index]->SetVisibility(ESlateVisibility::Collapsed);
					}
				}
			}
		}
	}

	if (MatchText)
	{
		const ARTS2DGameState* GS = PC->GetWorld() ? PC->GetWorld()->GetGameState<ARTS2DGameState>() : nullptr;
		const int32 Total = GS ? FMath::FloorToInt(GS->MatchSeconds) : 0;
		MatchText->SetText(FText::FromString(FString::Printf(TEXT("%02d:%02d"), Total / 60, Total % 60)));
	}
}

void ARTS2DHUD::UpdateCivilization(ARTS2DPlayerController* PC)
{
	const ARTS2DPlayerState* PS = PC->GetPlayerState<ARTS2DPlayerState>();
	if (!PS)
	{
		return;
	}

	if (FactionText)
	{
		FactionText->SetText(PS->GetFactionDisplayName());
		FRTS2DFactionDef FactionDef;
		if (ARTS2DPlayerState::LookupFactionDef(PS->GetFaction(), FactionDef))
		{
			FactionText->SetColorAndOpacity(FSlateColor(FactionDef.PrimaryColor));
		}
	}
	if (StageText)
	{
		StageText->SetText(PS->GetCivStageDisplayName());
	}
	if (StageObjectiveText)
	{
		StageObjectiveText->SetText(PS->GetStageObjectiveLabel());
	}
	if (StageBar)
	{
		StageBar->SetPercent(FMath::Clamp(PS->GetStageProgress(), 0.f, 1.f));
	}

	const int32 StageIndex = static_cast<int32>(PS->GetCivStage());
	if (CachedCivStage >= 0 && CachedCivStage != StageIndex)
	{
		PC->ShowToast(FText::Format(
			NSLOCTEXT("RTS2D", "StageAdvanceToast", "Civilization advanced: {0}"),
			PS->GetCivStageDisplayName()), 4.f);
	}
	CachedCivStage = StageIndex;
}

void ARTS2DHUD::SetSelectionPanel(const FText& Name, const FText& Stats, const FText& Count, float HealthPercent, UTexture2D* Portrait)
{
	if (SelectionNameText)
	{
		SelectionNameText->SetText(Name);
	}
	if (SelectionStatsText)
	{
		SelectionStatsText->SetText(Stats);
	}
	if (SelectionCountText)
	{
		SelectionCountText->SetText(Count);
	}
	if (HealthBar)
	{
		const float Percent = FMath::Clamp(HealthPercent, 0.f, 1.f);
		HealthBar->SetPercent(Percent);
		HealthBar->SetFillColorAndOpacity(FLinearColor(FMath::Lerp(0.9f, 0.2f, Percent), FMath::Lerp(0.2f, 0.85f, Percent), 0.25f, 1.f));
	}
	if (PortraitImage)
	{
		if (Portrait)
		{
			PortraitImage->SetBrushFromTexture(Portrait, false);
			PortraitImage->SetVisibility(ESlateVisibility::HitTestInvisible);
		}
		else
		{
			PortraitImage->SetVisibility(ESlateVisibility::Collapsed);
		}
	}
}

void ARTS2DHUD::UpdateSelection(ARTS2DPlayerController* PC)
{
	ARTS2DBuilding* Building = PC->GetSelectedBuilding();
	const TArray<TObjectPtr<ARTS2DUnit>>& Units = PC->GetSelectedUnits();

	if (IsValid(Building))
	{
		const FRTS2DBuildingDef& Def = Building->GetBuildingDef();
		FString Stats = FString::Printf(TEXT("HP %.0f / %.0f"), Building->Health, Building->MaxHealth);
		if (Building->IsUnderConstruction())
		{
			Stats += FString::Printf(TEXT("\nCONSTRUCTING %d%%   Builders %d/%d   Radius %.0f"),
				FMath::RoundToInt(Building->GetConstructionProgress() * 100.f),
				Building->GetActiveBuilderCount(),
				Building->GetRequiredBuilderCount(),
				Def.BuildRadius);
		}
		else if (Building->IsUpkeepDelinquent())
		{
			Stats += TEXT("\nINACTIVE: upkeep unpaid");
		}
		else
		{
			Stats += Building->CanTrain() ? TEXT("   Production") : TEXT("   Drop-off");
		}

		if (!Def.Upkeep.IsEmpty())
		{
			FString UpkeepParts;
			for (const FRTS2DResourceAmount& Cost : Def.Upkeep)
			{
				if (Cost.Amount <= 0.f)
				{
					continue;
				}
				if (!UpkeepParts.IsEmpty())
				{
					UpkeepParts += TEXT(", ");
				}
				UpkeepParts += FString::Printf(TEXT("%s %s/s"), *ARTS2DPlayerState::GetResourceDisplayName(Cost.Resource).ToString(), *FormatAmount(Cost.Amount));
			}
			if (!UpkeepParts.IsEmpty())
			{
				Stats += FString::Printf(TEXT("\nUpkeep: %s"), *UpkeepParts);
			}
		}

		AppendSharedGroupLines(Building, 0, TEXT("Produced"), Def.ResourcesProduced, Stats);
		AppendSharedGroupLines(Building, 1, TEXT("Harvested"), Def.ResourcesHarvested, Stats);
		AppendSharedGroupLines(Building, 2, TEXT("Processed"), Def.ResourcesProcessed, Stats);

		for (const FName& RecipeId : Def.Recipes)
		{
			FRTS2DRecipeDef Recipe;
			if (ARTS2DPlayerState::LookupRecipe(RecipeId, Recipe))
			{
				Stats += FString::Printf(TEXT("\nRecipe %s: %s -> %s"), *Recipe.DisplayName.ToString(),
					*FormatResourceList(Recipe.Inputs), *FormatResourceList(Recipe.Outputs));
			}
		}
		if (Building->IsRecipeStarved())
		{
			Stats += FString::Printf(TEXT("\nMissing %s — recipe halted"), *ARTS2DPlayerState::GetResourceDisplayName(Building->GetRecipeMissingInput()).ToString());
		}

		const int32 WaitingResearch = Building->GetResearchQueueCount();
		const FName ActiveResearch = Building->GetActiveResearchId();
		if (!ActiveResearch.IsNone())
		{
			FRTS2DResearchDef ResearchDef;
			const FString ResearchName = ARTS2DPlayerState::LookupResearch(ActiveResearch, ResearchDef) ? ResearchDef.DisplayName.ToString() : ActiveResearch.ToString();
			Stats += FString::Printf(TEXT("\nResearch: %s %d%%"), *ResearchName, FMath::RoundToInt(Building->GetResearchProgress() * 100.f));
			if (WaitingResearch > 0)
			{
				Stats += FString::Printf(TEXT(" (+%d queued)"), WaitingResearch);
			}
		}
		else if (WaitingResearch > 0)
		{
			Stats += FString::Printf(TEXT("\nResearch queued: %d"), WaitingResearch);
		}
		else if (const ARTS2DPlayerState* PS = PC->GetPlayerState<ARTS2DPlayerState>())
		{
			TArray<FName> ResearchIds;
			PS->GetAvailableResearch(Building->GetBuildingId(), ResearchIds);
			if (!ResearchIds.IsEmpty())
			{
				Stats += FString::Printf(TEXT("\nResearch available: %d project%s"), ResearchIds.Num(), ResearchIds.Num() == 1 ? TEXT("") : TEXT("s"));
			}
		}

		SetSelectionPanel(
			Building->GetDisplayName(),
			FText::FromString(Stats),
			FText::FromString(TEXT("Building")),
			Building->MaxHealth > 0.f ? Building->Health / Building->MaxHealth : 0.f,
			Building->BodyTexture);
		return;
	}

	if (Units.Num() == 1 && IsValid(Units[0]))
	{
		ARTS2DUnit* Unit = Units[0];
		FString Stats = FString::Printf(TEXT("HP %.0f / %.0f"), Unit->GetHealth(), Unit->MaxHealth);
		FRTS2DUnitDef Def;
		if (UDataTable* Table = ARTS2DUnit::LoadDefaultDefTable())
		{
			if (ARTS2DUnit::LookupDef(Table, Unit->GetDefRow(), Def))
			{
				Stats += FString::Printf(TEXT("   DMG %.0f   RNG %.0f"), Def.Damage, Def.AttackRange);
			}
		}
		SetSelectionPanel(Unit->GetDisplayName(), FText::FromString(Stats), FText::FromString(TEXT("1 unit")),
			Unit->MaxHealth > 0.f ? Unit->GetHealth() / Unit->MaxHealth : 0.f, Unit->BodyTexture);
		return;
	}

	if (Units.Num() > 1)
	{
		float TotalHealth = 0.f;
		float TotalMax = 0.f;
		for (const ARTS2DUnit* Unit : Units)
		{
			if (IsValid(Unit))
			{
				TotalHealth += Unit->GetHealth();
				TotalMax += Unit->MaxHealth;
			}
		}
		UTexture2D* Portrait = IsValid(Units[0]) ? Units[0]->BodyTexture : nullptr;
		SetSelectionPanel(FText::FromString(TEXT("Multiple units")),
			FText::FromString(FString::Printf(TEXT("HP %.0f / %.0f"), TotalHealth, TotalMax)),
			FText::FromString(FString::Printf(TEXT("%d units"), Units.Num())),
			TotalMax > 0.f ? TotalHealth / TotalMax : 0.f, Portrait);
		return;
	}

	SetSelectionPanel(FText::FromString(TEXT("Nothing selected")), FText::GetEmpty(), FText::GetEmpty(), 0.f, nullptr);
}

void ARTS2DHUD::UpdateQueue(ARTS2DPlayerController* PC)
{
	ARTS2DBuilding* Building = PC->GetSelectedBuilding();
	const int32 Count = IsValid(Building) ? Building->GetQueueCount() : 0;

	for (int32 Index = 0; Index < QueueBars.Num(); ++Index)
	{
		UProgressBar* Bar = QueueBars[Index];
		UImage* IconImage = QueueIcons.IsValidIndex(Index) ? QueueIcons[Index] : nullptr;
		const bool bFilled = Index < Count;
		UTexture2D* Icon = bFilled ? Building->GetQueueItemIcon(Index) : nullptr;

		if (Bar)
		{
			Bar->SetVisibility(bFilled ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
			if (bFilled)
			{
				Bar->SetPercent(Building->GetQueueItemProgress(Index));
			}
		}
		if (IconImage)
		{
			IconImage->SetVisibility(bFilled && Icon ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
			if (Icon && bFilled)
			{
				IconImage->SetBrushFromTexture(Icon, false);
			}
		}
	}
}

void ARTS2DHUD::UpdateMarquee(ARTS2DPlayerController* PC)
{
	if (!MarqueeImage || !HUDWidget)
	{
		return;
	}

	const FVector2D Start = PC->GetMarqueeStart();
	const FVector2D Current = PC->GetMarqueeCurrent();
	const bool bShow = PC->IsMarqueeActive() && (Current - Start).Size() >= 10.f;
	if (!bShow)
	{
		MarqueeImage->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	const FGeometry& Geometry = HUDWidget->GetCachedGeometry();
	const FVector2D LocalStart = Geometry.AbsoluteToLocal(Start);
	const FVector2D LocalCurrent = Geometry.AbsoluteToLocal(Current);
	const FVector2D Min(FMath::Min(LocalStart.X, LocalCurrent.X), FMath::Min(LocalStart.Y, LocalCurrent.Y));
	const FVector2D Size(FMath::Abs(LocalCurrent.X - LocalStart.X), FMath::Abs(LocalCurrent.Y - LocalStart.Y));

	if (UCanvasPanelSlot* Slot = Cast<UCanvasPanelSlot>(MarqueeImage->Slot))
	{
		Slot->SetPosition(Min);
		Slot->SetSize(Size);
	}
	MarqueeImage->SetVisibility(ESlateVisibility::HitTestInvisible);
}

void ARTS2DHUD::UpdateCommandCard(ARTS2DPlayerController* PC)
{
	if (!CommandCard)
	{
		return;
	}

	ARTS2DBuilding* Building = PC->GetSelectedBuilding();
	const ARTS2DPlayerState* PS = PC->GetPlayerState<ARTS2DPlayerState>();
	int32 Signature = 17;
	int32 ResearchCount = 0;
	if (PS)
	{
		for (const FRTS2DResourceAmount& Entry : PS->GetStockpiles())
		{
			Signature = Signature * 31 + FMath::FloorToInt(Entry.Amount);
		}
		ResearchCount = PS->GetCompletedResearch().Num();
	}
	const int32 QueueCount = IsValid(Building) ? Building->GetQueueCount() : 0;

	if (CachedUnitCount == PC->GetSelectedCount()
		&& CachedBuilding.Get() == Building
		&& CachedStockSignature == Signature
		&& CachedQueueCount == QueueCount
		&& CachedResearchCount == ResearchCount)
	{
		return;
	}

	CachedUnitCount = PC->GetSelectedCount();
	CachedBuilding = Building;
	CachedStockSignature = Signature;
	CachedQueueCount = QueueCount;
	CachedResearchCount = ResearchCount;
	CommandCard->Refresh(PC);
}

void ARTS2DHUD::UpdateTooltip(ARTS2DPlayerController* PC)
{
	if (!TooltipPanel || !CommandCard)
	{
		return;
	}

	float HoverMouseX = 0.f;
	float HoverMouseY = 0.f;
	int32 HoverViewX = 0;
	int32 HoverViewY = 0;
	if (HUDWidget && PC->GetMousePosition(HoverMouseX, HoverMouseY))
	{
		PC->GetViewportSize(HoverViewX, HoverViewY);
		const FGeometry& RootGeometry = HUDWidget->GetCachedGeometry();
		const FVector2D RootOrigin = RootGeometry.GetAbsolutePosition();
		const FVector2D RootSize = RootGeometry.GetAbsoluteSize();
		FVector2D ScreenPosition = RootOrigin + FVector2D(HoverMouseX, HoverMouseY);
		if (HoverViewX > 0 && HoverViewY > 0 && RootSize.X > 0.0 && RootSize.Y > 0.0)
		{
			ScreenPosition = RootOrigin + FVector2D(
				HoverMouseX / (float)HoverViewX * RootSize.X,
				HoverMouseY / (float)HoverViewY * RootSize.Y);
		}
		CommandCard->UpdatePointerHoverAtScreenPosition(PC, ScreenPosition);
	}
	else
	{
		CommandCard->UpdatePointerHover(PC);
	}

	const int32 Slot = CommandCard->GetHoveredSlot();
	if (Slot == INDEX_NONE)
	{
		TooltipPanel->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	TArray<FRTS2DCommand> Commands;
	PC->BuildCommandList(Commands);
	const FRTS2DCommand* Found = nullptr;
	for (const FRTS2DCommand& Command : Commands)
	{
		if (Command.SlotIndex == Slot)
		{
			Found = &Command;
			break;
		}
	}
	if (!Found || Found->Id.IsNone())
	{
		TooltipPanel->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	if (TooltipNameText)
	{
		TooltipNameText->SetText(Found->Label);
	}
	if (TooltipCostText)
	{
		const FText Cost = ARTS2DPlayerState::FormatCost(Found->Costs);
		TooltipCostText->SetText(Cost.IsEmpty()
			? FText::FromString(TEXT("Cost: none"))
			: FText::FromString(FString::Printf(TEXT("Cost: %s"), *Cost.ToString())));
	}
	if (TooltipReasonText)
	{
		TooltipReasonText->SetText(Found->DisabledReason);
		TooltipReasonText->SetVisibility(Found->DisabledReason.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
	}
	TooltipPanel->SetVisibility(ESlateVisibility::HitTestInvisible);
}

void ARTS2DHUD::UpdatePlacementBanner(ARTS2DPlayerController* PC)
{
	if (!PlacementBanner || !PlacementText)
	{
		return;
	}
	if (!PC->IsPlacingBuilding())
	{
		PlacementBanner->SetVisibility(ESlateVisibility::Collapsed);
		return;
	}

	const ARTS2DPlayerState* PS = PC->GetPlayerState<ARTS2DPlayerState>();
	FRTS2DBuildingDef Def;
	FString Name = PC->GetPendingBuildingId().ToString();
	if (PS && ARTS2DPlayerState::LookupBuilding(PS->GetFaction(), PC->GetPendingBuildingId(), Def))
	{
		Name = Def.DisplayName.ToString();
	}
	PlacementText->SetText(FText::FromString(FString::Printf(TEXT("Placing %s  —  Left click to build, Right click to cancel"), *Name)));
	PlacementBanner->SetVisibility(ESlateVisibility::HitTestInvisible);
}

void ARTS2DHUD::RebuildDrawerResources(ARTS2DPlayerController* PC)
{
	DrawerResources.Reset();
	const ARTS2DPlayerState* PS = PC->GetPlayerState<ARTS2DPlayerState>();
	if (!PS)
	{
		return;
	}
	for (const FRTS2DResourceAmount& Entry : PS->GetStockpiles())
	{
		if (Entry.Resource.IsNone() || Entry.Resource == FName(TEXT("Population")))
		{
			continue;
		}
		const float Net = PS->GetIncomeRate(Entry.Resource) - PS->GetUpkeepRate(Entry.Resource);
		if (Entry.Amount > 0.0005f || FMath::Abs(Net) > 0.005f)
		{
			DrawerResources.Add(Entry.Resource);
		}
	}
	DrawerResources.Sort([](const FName& A, const FName& B)
	{
		FRTS2DResourceDef DA;
		FRTS2DResourceDef DB;
		const bool bHasA = ARTS2DPlayerState::LookupResourceDef(A, DA);
		const bool bHasB = ARTS2DPlayerState::LookupResourceDef(B, DB);
		const uint8 CatA = bHasA ? static_cast<uint8>(DA.Category) : 255;
		const uint8 CatB = bHasB ? static_cast<uint8>(DB.Category) : 255;
		if (CatA != CatB)
		{
			return CatA < CatB;
		}
		return A.ToString() < B.ToString();
	});
}

void ARTS2DHUD::UpdateDrawer(ARTS2DPlayerController* PC)
{
	if (!DrawerPanel)
	{
		return;
	}
	DrawerPanel->SetVisibility(bDrawerOpen ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
	if (!bDrawerOpen)
	{
		return;
	}

	RebuildDrawerResources(PC);
	const int32 PageCount = FMath::Max(1, FMath::DivideAndRoundUp(DrawerResources.Num(), DrawerRows));
	DrawerPage = FMath::Clamp(DrawerPage, 0, PageCount - 1);

	const ARTS2DPlayerState* PS = PC->GetPlayerState<ARTS2DPlayerState>();
	for (int32 Row = 0; Row < DrawerRows; ++Row)
	{
		const int32 ListIndex = DrawerPage * DrawerRows + Row;
		const bool bValid = DrawerResources.IsValidIndex(ListIndex);
		if (DrawerRowButtons.IsValidIndex(Row) && DrawerRowButtons[Row])
		{
			DrawerRowButtons[Row]->SetVisibility(bValid ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		}
		if (bValid && DrawerRowTexts.IsValidIndex(Row) && DrawerRowTexts[Row] && PS)
		{
			const FName Resource = DrawerResources[ListIndex];
			FRTS2DResourceDef Def;
			const bool bHasDef = ARTS2DPlayerState::LookupResourceDef(Resource, Def);
			const float Amount = PS->GetStockpile(Resource);
			const float Net = PS->GetIncomeRate(Resource) - PS->GetUpkeepRate(Resource);
			const FString Line = FString::Printf(TEXT("[%s]  %s   %s%s"),
				bHasDef ? *CategoryShort(Def.Category) : TEXT("Resource"),
				*ARTS2DPlayerState::GetResourceDisplayName(Resource).ToString(), *FormatAmount(Amount), *FormatRateSuffix(Net));
			DrawerRowTexts[Row]->SetText(FText::FromString(Line));
			DrawerRowTexts[Row]->SetColorAndOpacity(FSlateColor(Resource == SelectedResource
				? FLinearColor(1.f, 0.84f, 0.35f, 1.f)
				: FLinearColor(0.86f, 0.92f, 1.f, 1.f)));
			if (DrawerRowIcons.IsValidIndex(Row) && DrawerRowIcons[Row])
			{
				if (UTexture2D* Icon = ARTS2DPlayerState::GetResourceIcon(Resource))
				{
					DrawerRowIcons[Row]->SetBrushFromTexture(Icon, false);
					DrawerRowIcons[Row]->SetVisibility(ESlateVisibility::HitTestInvisible);
				}
				else
				{
					DrawerRowIcons[Row]->SetVisibility(ESlateVisibility::Collapsed);
				}
			}
		}
	}

	if (DrawerPageText)
	{
		if (DrawerResources.IsEmpty())
		{
			DrawerPageText->SetText(FText::FromString(TEXT("No stockpiled codex resources yet.")));
		}
		else
		{
			DrawerPageText->SetText(FText::FromString(FString::Printf(TEXT("Page %d / %d   (%d resources in stock and flow)"),
				DrawerPage + 1, PageCount, DrawerResources.Num())));
		}
	}
	if (DrawerPrevButton)
	{
		DrawerPrevButton->SetIsEnabled(DrawerPage > 0);
	}
	if (DrawerNextButton)
	{
		DrawerNextButton->SetIsEnabled(DrawerPage + 1 < PageCount);
	}

	if (DrawerDetailText)
	{
		if (SelectedResource.IsNone() || !PS)
		{
			DrawerDetailText->SetText(FText::FromString(TEXT("Click a resource above to inspect its category, state, roles and production chain.")));
			if (DrawerDetailIcon)
			{
				DrawerDetailIcon->SetVisibility(ESlateVisibility::Collapsed);
			}
		}
		else
		{
			if (DrawerDetailIcon)
			{
				if (UTexture2D* Icon = ARTS2DPlayerState::GetResourceIcon(SelectedResource))
				{
					DrawerDetailIcon->SetBrushFromTexture(Icon, false);
					DrawerDetailIcon->SetVisibility(ESlateVisibility::HitTestInvisible);
				}
				else
				{
					DrawerDetailIcon->SetVisibility(ESlateVisibility::Collapsed);
				}
			}
			FRTS2DResourceDef Def;
			if (!ARTS2DPlayerState::LookupResourceDef(SelectedResource, Def))
			{
				DrawerDetailText->SetText(FText::FromString(FString::Printf(TEXT("%s: not registered in the codex."), *SelectedResource.ToString())));
			}
			else
			{
				TArray<FString> Roles;
				if (Def.bConstruction) { Roles.Add(TEXT("Construction")); }
				if (Def.bUpkeepFlow) { Roles.Add(TEXT("Upkeep Flow")); }
				if (Def.bResearch) { Roles.Add(TEXT("Research")); }
				if (Def.bBreeding) { Roles.Add(TEXT("Breeding")); }
				if (Def.bSustenance) { Roles.Add(TEXT("Sustenance")); }
				if (Def.bTrade) { Roles.Add(TEXT("Trade")); }
				const float Amount = PS->GetStockpile(SelectedResource);
				const float Net = PS->GetIncomeRate(SelectedResource) - PS->GetUpkeepRate(SelectedResource);
				const FString RoleText = Roles.IsEmpty() ? FString(TEXT("None")) : FString::Join(Roles, TEXT(", "));
				const FString DisplayName = Def.DisplayName.IsEmpty() ? SelectedResource.ToString() : Def.DisplayName.ToString();
				FString Detail = FString::Printf(TEXT("%s  (%s)\nCategory: %s\nState: %s\nRoles: %s\nStockpile: %s   Net: %s%s"),
					*DisplayName, *SelectedResource.ToString(),
					*CategoryFull(Def.Category), *StateLabel(Def.State),
					*RoleText,
					*FormatAmount(Amount), Net >= 0.f ? TEXT("+") : TEXT("-"), *FormatAmount(FMath::Abs(Net)));
				if (!Def.ChainPosition.IsEmpty()) { Detail += FString::Printf(TEXT("\nChain: %s"), *Def.ChainPosition); }
				if (!Def.Source.IsEmpty()) { Detail += FString::Printf(TEXT("\nSource: %s"), *Def.Source); }
				if (!Def.Fate.IsEmpty()) { Detail += FString::Printf(TEXT("\nFate: %s"), *Def.Fate); }
				DrawerDetailText->SetText(FText::FromString(Detail));
			}
		}
	}
}

bool ARTS2DHUD::IsPointerOverHUD() const
{
	const APlayerController* PC = GetOwningPlayerController();
	if (!PC || !HUDWidget)
	{
		return false;
	}

	float MouseX = 0.f;
	float MouseY = 0.f;
	if (!const_cast<APlayerController*>(PC)->GetMousePosition(MouseX, MouseY))
	{
		return false;
	}

	const FVector2D Mouse(MouseX, MouseY);
	const UWidget* Panels[] = { ResourcePanel, MinimapPanel, InfoPanel, CommandPanel, DrawerPanel };
	for (const UWidget* Panel : Panels)
	{
		if (Panel && Panel->IsVisible() && Panel->GetCachedGeometry().IsUnderLocation(Mouse))
		{
			return true;
		}
	}
	return false;
}
