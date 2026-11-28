#pragma once

#include "Blueprint/UserWidget.h"
#include "Styling/SlateBrush.h"
#include "TravelProgressWidget.generated.h"

struct FStreamableHandle;

UCLASS()
class UTravelProgressWidget : public UUserWidget
{
	GENERATED_BODY()

public:
	TSharedPtr<FStreamableHandle> LoadHandle;

protected:
	virtual void NativeOnInitialized() override;
	virtual TSharedRef<SWidget> RebuildWidget() override;

private:
	UPROPERTY(Transient)
	FSlateBrush Artwork;
	int32 TipIndex = 0;
};
