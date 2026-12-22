// Crystal patch harvested by workers.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Actor.h"
#include "RTS2DResourceNode.generated.h"

class USceneComponent;
class UStaticMeshComponent;
class USphereComponent;
class UTexture2D;

UCLASS()
class BTD2D_API ARTS2DResourceNode : public AActor
{
	GENERATED_BODY()

public:
	ARTS2DResourceNode();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Node")
	int32 Amount = 2000;

	/** Codex resource this node yields when harvested. */
	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Node")
	FName Resource = TEXT("Iron Ore");

	UPROPERTY(VisibleAnywhere, Category = "Node")
	TObjectPtr<USceneComponent> Root;

	UPROPERTY(VisibleAnywhere, Category = "Node")
	TObjectPtr<UStaticMeshComponent> Body;

	UPROPERTY(EditAnywhere, Category = "Node")
	TObjectPtr<UTexture2D> BodyTexture;

	/** Sprite width in Unreal units. */
	UPROPERTY(EditAnywhere, Category = "Node")
	float BodySize = 230.f;

	UPROPERTY(VisibleAnywhere, Category = "Node")
	TObjectPtr<USphereComponent> PickSphere;

	/** Takes up to Want from the node; returns what was actually extracted. */
	UFUNCTION(BlueprintCallable, Category = "Node")
	int32 Extract(int32 Want);

	UFUNCTION(BlueprintPure, Category = "Node")
	FName GetResource() const { return Resource; }

	UFUNCTION(BlueprintPure, Category = "Node")
	bool IsDepleted() const { return Amount <= 0; }

protected:
	virtual void BeginPlay() override;
};
