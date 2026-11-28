#include "TravelProgressWidget.h"
#include "Brushes/SlateColorBrush.h"
#include "Engine/StreamableManager.h"
#include "Engine/Texture2D.h"
#include "Styling/CoreStyle.h"
#include "Widgets/Images/SImage.h"
#include "Widgets/Layout/SBox.h"
#include "Widgets/Layout/SScaleBox.h"
#include "Widgets/Notifications/SProgressBar.h"
#include "Widgets/SBoxPanel.h"
#include "Widgets/SOverlay.h"
#include "Widgets/Text/STextBlock.h"

namespace
{
	struct FLoadingTip
	{
		FText Title;
		FText Body;
	};

	const FLoadingTip Tips[] = {
		{NSLOCTEXT("TravelTips", "RollTitle", "회피"), NSLOCTEXT("TravelTips", "RollBody", "적이 무기를 휘두르는 순간에 맞춰 구르십시오. 구르는 동안에는 피해를 피할 수 있습니다.")},
		{NSLOCTEXT("TravelTips", "StaminaTitle", "스태미나"), NSLOCTEXT("TravelTips", "StaminaBody", "공격과 구르기는 스태미나를 소모합니다. 연속 공격을 끝낼 때는 한 번 구를 여력을 남겨 두십시오.")},
		{NSLOCTEXT("TravelTips", "LockTitle", "록온"), NSLOCTEXT("TravelTips", "LockBody", "록온하면 카메라가 적을 따라갑니다. 적의 움직임을 살피며 다음 공격에 대비하십시오.")},
		{NSLOCTEXT("TravelTips", "TravelTitle", "화톳불"), NSLOCTEXT("TravelTips", "TravelBody", "화톳불에서 휴식하면 레벨을 올리거나 이미 방문한 화톳불로 이동할 수 있습니다.")}
	};
}

void UTravelProgressWidget::NativeOnInitialized()
{
	Super::NativeOnInitialized();
	// These nine illustrations are also referenced by the opening sequence in Start.umap.
	const int32 Frame = FMath::RandRange(0, 8);
	const FString Path = FString::Printf(TEXT("/Game/ImageResource/Start/%d.%d"), Frame, Frame);
	if (UTexture2D* Image = LoadObject<UTexture2D>(nullptr, *Path))
	{
		Artwork.SetResourceObject(Image);
		Artwork.ImageSize = FVector2D(Image->GetSizeX(), Image->GetSizeY());
	}
	TipIndex = FMath::RandHelper(UE_ARRAY_COUNT(Tips));
}

TSharedRef<SWidget> UTravelProgressWidget::RebuildWidget()
{
	static const FSlateColorBrush Black(FLinearColor::Black);
	static const FProgressBarStyle Gauge = FProgressBarStyle(FCoreStyle::Get().GetWidgetStyle<FProgressBarStyle>("ProgressBar"))
		.SetBackgroundImage(FSlateColorBrush(FLinearColor(0.13f, 0.12f, 0.09f)))
		.SetFillImage(FSlateColorBrush(FLinearColor::White)).SetEnableFillAnimation(false);

	const FLoadingTip& Tip = Tips[TipIndex];
	return SNew(SOverlay).Clipping(EWidgetClipping::ClipToBounds)
		+ SOverlay::Slot()[SNew(SImage).Image(&Black)]
		+ SOverlay::Slot()
		[
			SNew(SScaleBox).Stretch(EStretch::ScaleToFill).Clipping(EWidgetClipping::ClipToBounds)
			[
				SNew(SImage).Image(&Artwork).ColorAndOpacity(FLinearColor(1.f, 1.f, 1.f, 0.65f))
			]
		]
		+ SOverlay::Slot().HAlign(HAlign_Left).VAlign(VAlign_Bottom).Padding(54.f, 0.f, 38.f, 84.f)
		[
			SNew(SVerticalBox)
			+ SVerticalBox::Slot().AutoHeight().Padding(0.f, 0.f, 0.f, 6.f)
			[
				SNew(STextBlock).Text(Tip.Title).Font(FCoreStyle::GetDefaultFontStyle("Bold", 19))
				.ColorAndOpacity(FLinearColor(0.90f, 0.83f, 0.65f))
				.ShadowOffset(FVector2D(1.f, 1.f)).ShadowColorAndOpacity(FLinearColor::Black)
			]
			+ SVerticalBox::Slot().AutoHeight()
			[
				SNew(STextBlock).Text(Tip.Body).Font(FCoreStyle::GetDefaultFontStyle("Regular", 14))
				.ColorAndOpacity(FLinearColor(0.88f, 0.86f, 0.80f)).WrapTextAt(440.f).AutoWrapText(true)
				.ShadowOffset(FVector2D(1.f, 1.f)).ShadowColorAndOpacity(FLinearColor::Black)
			]
		]
		+ SOverlay::Slot().HAlign(HAlign_Right).VAlign(VAlign_Bottom).Padding(0.f, 0.f, 48.f, 32.f)
		[
			SNew(SBox).WidthOverride(148.f).HeightOverride(4.f)
			[
				SNew(SProgressBar).Style(&Gauge).BorderPadding(FVector2D::ZeroVector)
				.FillColorAndOpacity(FLinearColor(0.77f, 0.64f, 0.39f))
				.Percent_Lambda([Handle = LoadHandle]() -> TOptional<float>
				{
					if (!Handle || Handle->WasCanceled()) return {};
					return Handle->HasLoadCompleted() ? 1.f : FMath::Clamp(Handle->GetProgress(), 0.f, 1.f);
				})
			]
		];
}
