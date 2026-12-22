// SC2-style 3x5 command card: fixed hotkey slots filled from the controller's command list.

#pragma once

#include "CoreMinimal.h"
#include "Blueprint/UserWidget.h"
#include "RTS2D/RTS2DTypes.h"
#include "RTS2DCommandCard.generated.h"

class UBorder;
class UImage;
class UTextBlock;
class UWidget;
class APlayerController;
class ARTS2DPlayerController;

UCLASS()
class BTD2D_API URTS2DCommandCardWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	/** Number of fixed slots: row 1 Q W E R T, row 2 A S D F G, row 3 Z X C V B. */
	static constexpr int32 SlotCount = 15;

	virtual void NativeConstruct() override;
	virtual FReply NativeOnMouseMove(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonDown(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual FReply NativeOnMouseButtonUp(const FGeometry& InGeometry, const FPointerEvent& InMouseEvent) override;
	virtual void NativeOnMouseLeave(const FPointerEvent& InMouseEvent) override;

	/** Fills every slot from the controller's current command list. */
	void Refresh(ARTS2DPlayerController* Controller);

	/** Updates hover from the live pointer position so tooltips work without relying on Slate mouse-move events. */
	void UpdatePointerHover(APlayerController* PC);

	/** Updates hover from an already-converted absolute screen-space pointer position. */
	void UpdatePointerHoverAtScreenPosition(APlayerController* PC, const FVector2D& ScreenPosition);

	UFUNCTION(BlueprintPure, Category = "CommandCard")
	int32 GetHoveredSlot() const { return HoveredSlot; }

	UPROPERTY(EditAnywhere, Category = "CommandCard") FLinearColor ReadyColor = FLinearColor(0.5f, 0.85f, 1.f, 1.f);
	UPROPERTY(EditAnywhere, Category = "CommandCard") FLinearColor DisabledColor = FLinearColor(0.35f, 0.38f, 0.42f, 1.f);
	UPROPERTY(EditAnywhere, Category = "CommandCard") FLinearColor HoverColor = FLinearColor(1.f, 1.f, 1.f, 1.f);
	UPROPERTY(EditAnywhere, Category = "CommandCard") FLinearColor ReadyBgColor = FLinearColor(0.04f, 0.06f, 0.09f, 0.92f);
	UPROPERTY(EditAnywhere, Category = "CommandCard") FLinearColor HoverBgColor = FLinearColor(0.10f, 0.20f, 0.32f, 0.98f);
	UPROPERTY(EditAnywhere, Category = "CommandCard") FLinearColor PressedBgColor = FLinearColor(0.05f, 0.42f, 0.75f, 1.f);
	UPROPERTY(EditAnywhere, Category = "CommandCard") FLinearColor DisabledBgColor = FLinearColor(0.03f, 0.035f, 0.045f, 0.85f);

protected:
	UPROPERTY()
	TArray<TObjectPtr<UBorder>> SlotBorders;

	UPROPERTY()
	TArray<TObjectPtr<UImage>> SlotIcons;

	UPROPERTY()
	TArray<TObjectPtr<UTextBlock>> SlotLabels;

	UPROPERTY()
	TArray<TObjectPtr<UTextBlock>> SlotKeys;

	UPROPERTY()
	TArray<TObjectPtr<UTextBlock>> SlotCosts;

	TArray<FName> SlotCommandIds;
	int32 HoveredSlot = INDEX_NONE;
	int32 PressedSlot = INDEX_NONE;

	UBorder* FindSlotAt(const FVector2D& ScreenPosition) const;
};
