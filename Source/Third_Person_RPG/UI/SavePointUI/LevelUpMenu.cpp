// Fill out your copyright notice in the Description page of Project Settings.


#include "Third_Person_RPG/UI/SavePointUI/LevelUpMenu.h"
#include "Third_Person_RPG/Character/CombatBalance.h"

#include "Components/Button.h"
#include "Component/PlayerCombatComponent.h"
#include "UI/SavePointUI/SavePointMenu.h"
#include "Third_Person_RPG/Character/PlayerCharacter.h"
#include "Kismet/GameplayStatics.h"
#include "Instance/TPRGameInstance.h"
#include "Components/TextBlock.h"
#include "GameFramework/PlayerController.h"

void ULevelUpMenu::NativeConstruct()
{
    Super::NativeConstruct();

	// 키 입력 받기
	SetIsFocusable(true);
	SetKeyboardFocus();

	Init();

	if (DecisionButton)
	{
		DecisionButton->OnClicked.AddUniqueDynamic(this, &ULevelUpMenu::OnDecisionClicked);
	}

}


void ULevelUpMenu::Init()
{
	BuildWidgetArrays();

	Pending.Empty();
	Pending.Init(0, 8);

	SelectedIndex = 0;

	UpdateCurrentStats(); // 현재값 표시 리셋
	RefreshPreview();     // 미리보기 초기 표시
	UpdateRowHighlight(); // 첫 행 하이라이트
}

void ULevelUpMenu::BuildWidgetArrays()
{
    CurrentTexts.Empty();
    CurrentTexts.Add(CurrentVigorText);
    CurrentTexts.Add(CurrentMindText);
    CurrentTexts.Add(CurrentEnduranceText);
    CurrentTexts.Add(CurrentStrengthText);
    CurrentTexts.Add(CurrentDexterityText);
    CurrentTexts.Add(CurrentIntelligenceText);
    CurrentTexts.Add(CurrentFaithText);
    CurrentTexts.Add(CurrentArcaneText);

    PreviewTexts.Empty();
    PreviewTexts.Add(VigorText);
    PreviewTexts.Add(MindText);
    PreviewTexts.Add(EnduranceText);
    PreviewTexts.Add(StrengthText);
    PreviewTexts.Add(DexterityText);
    PreviewTexts.Add(IntelligenceText);
    PreviewTexts.Add(FaithText);
    PreviewTexts.Add(ArcaneText);
}

void ULevelUpMenu::UpdateCurrentStats()
{
    if (APlayerCharacter* PC = Cast<APlayerCharacter>(GetOwningPlayerPawn()))
    {
        const auto& Attr = PC->CharacterAttributes;
        const auto& Derived = PC->DerivedStats;
        const auto& Combat = PC->CombatStats;


        if (CurrentLevelText)       CurrentLevelText->SetText(FText::AsNumber(PC->Level));
        if (LevelUpText)            LevelUpText->SetText(FText::AsNumber(PC->Level));

        if (CurrentCurrencyText)    CurrentCurrencyText->SetText(FText::AsNumber(PC->Currency));
        if (RemainingCurrencyText)  RemainingCurrencyText->SetText(FText::AsNumber(PC->Currency));

        if (CurrentVigorText)       CurrentVigorText->SetText(FText::AsNumber(Attr.Vigor));
        if (CurrentMindText)        CurrentMindText->SetText(FText::AsNumber(Attr.Mind));
        if (CurrentEnduranceText)   CurrentEnduranceText->SetText(FText::AsNumber(Attr.Endurance));
        if (CurrentStrengthText)    CurrentStrengthText->SetText(FText::AsNumber(Attr.Strength));
        if (CurrentDexterityText)   CurrentDexterityText->SetText(FText::AsNumber(Attr.Dexterity));
        if (CurrentIntelligenceText)CurrentIntelligenceText->SetText(FText::AsNumber(Attr.Intelligence));
        if (CurrentFaithText)       CurrentFaithText->SetText(FText::AsNumber(Attr.Faith));
        if (CurrentArcaneText)      CurrentArcaneText->SetText(FText::AsNumber(Attr.Arcane));

        if (VigorText)              VigorText->SetText(FText::AsNumber(Attr.Vigor));
        if (MindText)               MindText->SetText(FText::AsNumber(Attr.Mind));
        if (EnduranceText)          EnduranceText->SetText(FText::AsNumber(Attr.Endurance));
        if (StrengthText)           StrengthText->SetText(FText::AsNumber(Attr.Strength));
        if (DexterityText)          DexterityText->SetText(FText::AsNumber(Attr.Dexterity));
        if (IntelligenceText)       IntelligenceText->SetText(FText::AsNumber(Attr.Intelligence));
        if (FaithText)              FaithText->SetText(FText::AsNumber(Attr.Faith));
        if (ArcaneText)             ArcaneText->SetText(FText::AsNumber(Attr.Arcane));

        if (Text_HP) Text_HP->SetText(FText::AsNumber(Derived.MaxHP));

        if (Text_FP) Text_FP->SetText(FText::AsNumber(Derived.MaxFP));

        if (Text_Stamina) Text_Stamina->SetText(FText::AsNumber(Derived.MaxStamina));

        if (Text_Weight)
        {
            const float MaxW = Derived.MaxEquipLoad;

            Text_Weight->SetText(FText::AsNumber(MaxW));
        }

		if (Text_Attack)  Text_Attack->SetText(FText::AsNumber(Combat.AttackPower));
    }
}

void ULevelUpMenu::RefreshPreview()
{
	if (APlayerCharacter* PC = Cast<APlayerCharacter>(GetOwningPlayerPawn()))
	{
		const auto& Attr = PC->CharacterAttributes;

		const int32 Values[8] = {
			Attr.Vigor + Pending[0],
			Attr.Mind + Pending[1],
			Attr.Endurance + Pending[2],
			Attr.Strength + Pending[3],
			Attr.Dexterity + Pending[4],
			Attr.Intelligence + Pending[5],
			Attr.Faith + Pending[6],
			Attr.Arcane + Pending[7]
		};

		if (Text_Attack && PC->GetCombatComponent())
		{
			FCharacterAttributes Preview = Attr;
			Preview.Strength = Values[3];
			Preview.Dexterity = Values[4];
			Preview.Intelligence = Values[5];
			Preview.Faith = Values[6];
			Preview.Arcane = Values[7];
			Text_Attack->SetText(FText::AsNumber(PC->GetCombatComponent()->CalculateAttackPower(Preview, PC->GetCurrentWeapon())));
		}

		for (int32 i = 0; i < 8; ++i)
		{
			if (PreviewTexts.IsValidIndex(i) && PreviewTexts[i])
			{
				PreviewTexts[i]->SetText(FText::AsNumber(Values[i]));
			}
		}

		const int32 PendingLevels = SumPendingLevels();
		const int32 NeedCurrency = CalculateRequiredCurrency();
		const int32 Remain = FMath::Max(0, PC->Currency - NeedCurrency);

		if (LevelUpText)           LevelUpText->SetText(FText::AsNumber(PC->Level + PendingLevels));
		if (NeedCurrencyText)
		{
			const int32 DisplayCost = PendingLevels > 0 ? NeedCurrency : RequiredCurrencyForLevels(1);
			NeedCurrencyText->SetText(FText::AsNumber(DisplayCost));
			NeedCurrencyText->SetColorAndOpacity(FSlateColor(
				PC->Currency < DisplayCost ? FLinearColor(1.f, 0.25f, 0.25f) : FLinearColor::White));
		}
		if (RemainingCurrencyText) RemainingCurrencyText->SetText(FText::AsNumber(Remain));
	}
}

void ULevelUpMenu::UpdateRowHighlight()
{
	for (int32 i = 0; i < PreviewTexts.Num(); ++i)
	{
		if (UTextBlock* TB = PreviewTexts[i])
		{
			TB->SetColorAndOpacity(FSlateColor(NormalColor));
		}
	}
	if (PreviewTexts.IsValidIndex(SelectedIndex) && PreviewTexts[SelectedIndex])
	{
		PreviewTexts[SelectedIndex]->SetColorAndOpacity(FSlateColor(SelectedColor));
	}
}

FReply ULevelUpMenu::NativeOnPreviewKeyDown(const FGeometry& InGeometry, const FKeyEvent& InKeyEvent)
{
	FReply Reply = HandleLevelKey(InKeyEvent.GetKey(), InKeyEvent.IsRepeat());
	return Reply.IsEventHandled() ? Reply : Super::NativeOnPreviewKeyDown(InGeometry, InKeyEvent);
}

FReply ULevelUpMenu::HandleLevelKey(FKey Key, bool bRepeat)
{

	if (Key == EKeys::Up || Key == EKeys::Gamepad_DPad_Up)
	{
		MoveSelection(-1);
		return FReply::Handled();
	}
	if (Key == EKeys::Down || Key == EKeys::Gamepad_DPad_Down)
	{
		MoveSelection(+1);
		return FReply::Handled();
	}
	if (Key == EKeys::Right || Key == EKeys::Gamepad_DPad_Right)
	{
		AdjustStat(SelectedIndex, +1);
		return FReply::Handled();
	}
	if (Key == EKeys::Left || Key == EKeys::Gamepad_DPad_Left)
	{
		AdjustStat(SelectedIndex, -1);
		return FReply::Handled();
	}
	// 방향키만으로 “결정”까지 하고 싶으시면 엔터/스페이스를 허용합니다.
	if (Key == EKeys::Enter || Key == EKeys::Virtual_Accept || Key == EKeys::SpaceBar || Key == EKeys::Gamepad_FaceButton_Bottom)
	{
		if (!bRepeat) OnDecisionClicked();
		return FReply::Handled();
	}
	if (Key == EKeys::X || Key == EKeys::Gamepad_FaceButton_Right)
	{
		if (!bRepeat) OnExitClicked();
		return FReply::Handled();
	}

	return FReply::Unhandled();
}

void ULevelUpMenu::MoveSelection(int32 Delta)
{
	SelectedIndex = (SelectedIndex + Delta + 8) % 8;
	UpdateRowHighlight();
}

int32 ULevelUpMenu::SumPendingLevels() const
{
	int32 Sum = 0;
	for (int32 v : Pending) Sum += v;
	return Sum;
}

int32 ULevelUpMenu::GetCostForLevel(int32 TargetLevel) const
{
	return CombatBalance::LevelUpCost(TargetLevel);
}

int32 ULevelUpMenu::RequiredCurrencyForLevels(int32 N) const
{
	if (N <= 0) return 0;

	if (APlayerCharacter* PC = Cast<APlayerCharacter>(GetOwningPlayerPawn()))
	{
		int64 Sum = 0;
		for (int32 i = 1; i <= N; ++i)
		{
			const int32 TargetLevel = static_cast<int32>(FMath::Min<int64>(static_cast<int64>(PC->Level) + i, INT32_MAX));
			Sum += GetCostForLevel(TargetLevel);
			if (Sum >= INT32_MAX) return INT32_MAX;
		}
		return static_cast<int32>(Sum);
	}
	return 0;
}

int32 ULevelUpMenu::CalculateRequiredCurrency() const
{
	return RequiredCurrencyForLevels(SumPendingLevels());
}

void ULevelUpMenu::AdjustStat(int32 Index, int32 Delta)
{
	if (!Pending.IsValidIndex(Index)) return;

	if (APlayerCharacter* PC = Cast<APlayerCharacter>(GetOwningPlayerPawn()))
	{
		const int32 CurrSum = SumPendingLevels();

		if (Delta > 0)
		{
			const int32 NextSum = CurrSum + 1;
			const int32 Need = RequiredCurrencyForLevels(NextSum);
			if (Need <= PC->Currency)
			{
				Pending[Index] += 1; 
			}
		}
		else if (Delta < 0)
		{
			if (Pending[Index] > 0)
			{
				Pending[Index] -= 1;
			}
		}

		RefreshPreview();
		UpdateRowHighlight();
	}
}

void ULevelUpMenu::ApplyPendingToPlayer()
{
	if (APlayerCharacter* PC = Cast<APlayerCharacter>(GetOwningPlayerPawn()))
	{
		const int32 PendingLevels = SumPendingLevels();
		const int32 NeedCurrency = CalculateRequiredCurrency();

		if (PendingLevels <= 0) return;
		if (PC->Currency < NeedCurrency || NeedCurrency == INT32_MAX) return;
		if (static_cast<int64>(PC->SpentCurrencyOnStats) + NeedCurrency > INT32_MAX) return;

		auto& Attr = PC->CharacterAttributes;
		Attr.Vigor += Pending[0];
		Attr.Mind += Pending[1];
		Attr.Endurance += Pending[2];
		Attr.Strength += Pending[3];
		Attr.Dexterity += Pending[4];
		Attr.Intelligence += Pending[5];
		Attr.Faith += Pending[6];
		Attr.Arcane += Pending[7];

		PC->Level += PendingLevels;

		PC->SpentCurrencyOnStats += NeedCurrency;

		PC->SpendCurrency(NeedCurrency);

		PC->RecalculateStatsAfterLevelUp(false);
		if (auto* GI = PC->GetGameInstance<UTPRGameInstance>()) GI->SaveGameData();

		Pending.Init(0, 8);
		UpdateCurrentStats();
		RefreshPreview();
		UpdateRowHighlight();
	}
}

void ULevelUpMenu::OnDecisionClicked()
{
	ApplyPendingToPlayer();
}

void ULevelUpMenu::OnExitClicked()
{
	USavePointMenu::ReturnFromSubmenu(*this);
}
