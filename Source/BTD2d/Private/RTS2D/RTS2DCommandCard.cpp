#include "RTS2D/RTS2DCommandCard.h"

#include "Components/Border.h"
#include "Components/Image.h"
#include "Components/TextBlock.h"
#include "Components/Widget.h"
#include "Engine/GameViewportClient.h"
#include "Engine/LocalPlayer.h"
#include "Framework/Application/SlateApplication.h"
#include "GameFramework/PlayerController.h"
#include "RTS2D/RTS2DLog.h"
#include "RTS2D/RTS2DPlayerController.h"
#include "RTS2D/RTS2DPlayerState.h"
#include "Widgets/SViewport.h"

void URTS2DCommandCardWidget::NativeConstruct()
{
	Super::NativeConstruct();

	SlotBorders.Reset();
	SlotIcons.Reset();
	SlotLabels.Reset();
	SlotKeys.Reset();
	SlotCosts.Reset();
	SlotCommandIds.Init(NAME_None, SlotCount);
	HoveredSlot = INDEX_NONE;
	PressedSlot = INDEX_NONE;

	for (int32 Index = 0; Index < SlotCount; ++Index)
	{
		SlotBorders.Add(Cast<UBorder>(GetWidgetFromName(*FString::Printf(TEXT("Card%d"), Index))));
		SlotIcons.Add(Cast<UImage>(GetWidgetFromName(*FString::Printf(TEXT("CardIcon%d"), Index))));
		SlotLabels.Add(Cast<UTextBlock>(GetWidgetFromName(*FString::Printf(TEXT("CardLabel%d"), Index))));
		SlotKeys.Add(Cast<UTextBlock>(GetWidgetFromName(*FString::Printf(TEXT("CardKey%d"), Index))));
		SlotCosts.Add(Cast<UTextBlock>(GetWidgetFromName(*FString::Printf(TEXT("CardCost%d"), Index))));
	}

	UE_LOG(LogRTS2D, Log, TEXT("RTS2D: command card bound %d slots"), SlotBorders.Num());
}

void URTS2DCommandCardWidget::Refresh(ARTS2DPlayerController* Controller)
{
	if (!Controller)
	{
		return;
	}
	if (SlotBorders.Num() != SlotCount)
	{
		NativeConstruct();
	}

	TArray<FRTS2DCommand> Commands;
	Controller->BuildCommandList(Commands);

	TArray<const FRTS2DCommand*> BySlot;
	BySlot.Init(nullptr, SlotCount);
	for (const FRTS2DCommand& Command : Commands)
	{
		if (BySlot.IsValidIndex(Command.SlotIndex))
		{
			BySlot[Command.SlotIndex] = &Command;
		}
	}

	for (int32 Index = 0; Index < SlotCount; ++Index)
	{
		UBorder* Border = SlotBorders[Index];
		if (!Border)
		{
			continue;
		}

		const FRTS2DCommand* Command = BySlot[Index];
		SlotCommandIds[Index] = Command ? Command->Id : NAME_None;
		Border->SetVisibility(Command ? ESlateVisibility::Visible : ESlateVisibility::Collapsed);
		if (!Command)
		{
			continue;
		}

		const bool bHovered = HoveredSlot == Index;
		const bool bPressed = PressedSlot == Index;
		const FLinearColor Tint = Command->bEnabled ? (bHovered ? HoverColor : ReadyColor) : DisabledColor;
		FLinearColor Background = ReadyBgColor;
		if (!Command->bEnabled)
		{
			Background = DisabledBgColor;
		}
		else if (bPressed)
		{
			Background = PressedBgColor;
		}
		else if (bHovered)
		{
			Background = HoverBgColor;
		}
		Border->SetBrushColor(Background);

		if (SlotIcons.IsValidIndex(Index) && SlotIcons[Index])
		{
			if (Command->Icon)
			{
				SlotIcons[Index]->SetBrushFromTexture(Command->Icon, false);
				SlotIcons[Index]->SetColorAndOpacity(Tint);
			}
			SlotIcons[Index]->SetVisibility(Command->Icon ? ESlateVisibility::HitTestInvisible : ESlateVisibility::Collapsed);
		}
		if (SlotLabels.IsValidIndex(Index) && SlotLabels[Index])
		{
			FString LabelText = Command->Label.ToString();
			if (LabelText.StartsWith(TEXT("Build ")))
			{
				LabelText = LabelText.Mid(6);
			}
			if (LabelText.Len() > 12)
			{
				LabelText = LabelText.Left(10) + TEXT("..");
			}
			SlotLabels[Index]->SetText(FText::FromString(LabelText));
			SlotLabels[Index]->SetColorAndOpacity(FSlateColor(Tint));
		}
		if (SlotKeys.IsValidIndex(Index) && SlotKeys[Index])
		{
			SlotKeys[Index]->SetText(Command->HotkeyText);
		}
		if (SlotCosts.IsValidIndex(Index) && SlotCosts[Index])
		{
			const float TotalCost = ARTS2DPlayerState::SumCost(Command->Costs);
			const FString CostText = TotalCost > 0.f ? FString::Printf(TEXT("%.0f"), TotalCost) : FString();
			SlotCosts[Index]->SetText(FText::FromString(CostText));
			SlotCosts[Index]->SetColorAndOpacity(FSlateColor(Command->bEnabled ? FLinearColor(1.f, 0.88f, 0.55f, 1.f) : DisabledColor));
			SlotCosts[Index]->SetVisibility(CostText.IsEmpty() ? ESlateVisibility::Collapsed : ESlateVisibility::HitTestInvisible);
		}
	}
}

UBorder* URTS2DCommandCardWidget::FindSlotAt(const FVector2D& ScreenPosition) const
{
	for (const TObjectPtr<UBorder>& Border : SlotBorders)
	{
		if (Border && Border->IsVisible() && Border->GetCachedGeometry().IsUnderLocation(ScreenPosition))
		{
			return Border;
		}
	}
	return nullptr;
}

void URTS2DCommandCardWidget::UpdatePointerHover(APlayerController* PC)
{
	if (!PC)
	{
		return;
	}

	FSlateApplication& SlateApp = FSlateApplication::Get();
	if (SlateApp.IsMouseAttached())
	{
		const FVector2D SlateCursor = SlateApp.GetCursorPos();
		if (FindSlotAt(SlateCursor))
		{
			UpdatePointerHoverAtScreenPosition(PC, SlateCursor);
			return;
		}
	}

	float MouseX = 0.f;
	float MouseY = 0.f;
	if (!PC->GetMousePosition(MouseX, MouseY))
	{
		UpdatePointerHoverAtScreenPosition(PC, FVector2D::ZeroVector);
		return;
	}

	FVector2D ScreenPosition(MouseX, MouseY);
	if (ULocalPlayer* LocalPlayer = PC->GetLocalPlayer())
	{
		if (UGameViewportClient* ViewportClient = LocalPlayer->ViewportClient)
		{
			if (TSharedPtr<SViewport> ViewportWidget = ViewportClient->GetGameViewportWidget())
			{
				ScreenPosition += ViewportWidget->GetCachedGeometry().GetAbsolutePosition();
			}
		}
	}
	UpdatePointerHoverAtScreenPosition(PC, ScreenPosition);
}

void URTS2DCommandCardWidget::UpdatePointerHoverAtScreenPosition(APlayerController* PC, const FVector2D& ScreenPosition)
{
	if (!PC)
	{
		return;
	}

	const UBorder* Hit = FindSlotAt(ScreenPosition);
	const int32 NewHover = Hit ? SlotBorders.IndexOfByKey(Hit) : INDEX_NONE;
	if (NewHover != HoveredSlot)
	{
		HoveredSlot = NewHover;
		Refresh(Cast<ARTS2DPlayerController>(PC));
	}
}

FReply URTS2DCommandCardWidget::NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	ARTS2DPlayerController* Controller = Cast<ARTS2DPlayerController>(GetOwningPlayer());
	const UBorder* Hit = FindSlotAt(InMouseEvent.GetScreenSpacePosition());
	const int32 NewHover = Hit ? SlotBorders.IndexOfByKey(Hit) : INDEX_NONE;
	if (NewHover != HoveredSlot)
	{
		HoveredSlot = NewHover;
		if (Controller)
		{
			Refresh(Controller);
		}
	}
	return Super::NativeOnMouseMove(InGeometry, InMouseEvent);
}

FReply URTS2DCommandCardWidget::NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	if (InMouseEvent.GetEffectingButton() == EKeys::LeftMouseButton)
	{
		const UBorder* Hit = FindSlotAt(InMouseEvent.GetScreenSpacePosition());
		if (Hit)
		{
			PressedSlot = SlotBorders.IndexOfByKey(Hit);
			if (ARTS2DPlayerController* Controller = Cast<ARTS2DPlayerController>(GetOwningPlayer()))
			{
				Refresh(Controller);
			}
			return FReply::Handled();
		}
	}
	return Super::NativeOnMouseButtonDown(InGeometry, InMouseEvent);
}

FReply URTS2DCommandCardWidget::NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent)
{
	ARTS2DPlayerController* Controller = Cast<ARTS2DPlayerController>(GetOwningPlayer());
	if (!Controller)
	{
		return Super::NativeOnMouseButtonUp(InGeometry, InMouseEvent);
	}

	const UBorder* Hit = FindSlotAt(InMouseEvent.GetScreenSpacePosition());
	const int32 Released = Hit ? SlotBorders.IndexOfByKey(Hit) : INDEX_NONE;
	const int32 Pressed = PressedSlot;
	PressedSlot = INDEX_NONE;

	if (Released != INDEX_NONE && Released == Pressed)
	{
		if (SlotCommandIds.IsValidIndex(Released) && SlotCommandIds[Released] != NAME_None)
		{
			Controller->ExecuteSlot(Released);
		}
		Refresh(Controller);
		return FReply::Handled();
	}
	return Super::NativeOnMouseButtonUp(InGeometry, InMouseEvent);
}

void URTS2DCommandCardWidget::NativeOnMouseLeave(const FPointerEvent& InMouseEvent)
{
	Super::NativeOnMouseLeave(InMouseEvent);
	const bool bHadHover = HoveredSlot != INDEX_NONE;
	HoveredSlot = INDEX_NONE;
	PressedSlot = INDEX_NONE;
	if (bHadHover)
	{
		if (ARTS2DPlayerController* Controller = Cast<ARTS2DPlayerController>(GetOwningPlayer()))
		{
			Refresh(Controller);
		}
	}
}
