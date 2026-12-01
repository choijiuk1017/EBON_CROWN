// Fill out your copyright notice in the Description page of Project Settings.


#include "Third_Person_RPG/Character/EnemyCharacter.h"
#include "Third_Person_RPG/Character/CombatBalance.h"
#include "Character/DeathRagdoll.h"
#include "UObject/ConstructorHelpers.h"

#include "GameFramework/CharacterMovementComponent.h"
#include "Third_Person_RPG/Character/EnemyAIController.h"
#include "Third_Person_RPG/Character/PlayerCharacter.h"
#include "Third_Person_RPG/Character/TPRPlayerController.h"
#include "Components/CapsuleComponent.h"
#include "Components/SkeletalMeshComponent.h"
#include "Components/BoxComponent.h"
#include "Engine/EngineTypes.h"
#include "Engine/OverlapResult.h"
#include "Components/ProgressBar.h"
#include "Kismet/GameplayStatics.h"
#include "Misc/ConfigCacheIni.h"
#include "BehaviorTree/BlackboardComponent.h"

#define CHANNEL_ACTION ECollisionChannel::ECC_GameTraceChannel2

// Sets default values
AEnemyCharacter::AEnemyCharacter()
{
 	// Set this character to call Tick() every frame.  You can turn this off to improve performance if you don't need it.
	PrimaryActorTick.bCanEverTick = true;

	static ConstructorHelpers::FClassFinder<UHPBar> DefaultBar(TEXT("/Game/BluePrint/UI_Widget/HPBar/WBP_Monster_HPBar"));
	HPBarWidgetClass = DefaultBar.Class;

	WeaponMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("WeaponMesh"));


	WeaponMesh->SetupAttachment(GetMesh(), TEXT("WeaponSocket"));

	ShieldMesh = CreateDefaultSubobject<UStaticMeshComponent>(TEXT("ShieldMesh"));


	ShieldMesh->SetupAttachment(GetMesh(), TEXT("ShieldSocket"));

	AutoPossessAI = EAutoPossessAI::PlacedInWorldOrSpawned;
	AIControllerClass = AEnemyAIController::StaticClass();

	GetCapsuleComponent()->SetCollisionResponseToChannel(CHANNEL_ACTION, ECR_Overlap);
	GetCapsuleComponent()->SetGenerateOverlapEvents(true);

}

// Called when the game starts or when spawned
void AEnemyCharacter::BeginPlay()
{
	Super::BeginPlay();
	if (bUseBalanceProfile)
	{
		CombatBalance::Apply(this, EnemyStats.MaxHP, EnemyStats.CurrentHP,
			EnemyStats.AttackPower, EnemyStats.Defense, CurrencyReward, &bResistStaggerDuringAttacks);
		int32 RewardMultiplier = 1;
		const FString Map = UGameplayStatics::GetCurrentLevelName(this, true);
		if (GConfig && GConfig->GetInt(TEXT("EbonCrown.EnemyRewardsByMap"), *Map, RewardMultiplier, GGameIni))
		{
			CurrencyReward = static_cast<int32>(FMath::Clamp<int64>(
				static_cast<int64>(CurrencyReward) * RewardMultiplier, 0, MAX_int32));
		}
	}

	EnsureHPBar();
}

void AEnemyCharacter::EnsureHPBar()
{
	if (HPBarWidget || !HPBarWidgetClass) return;
	if (APlayerController* PC = UGameplayStatics::GetPlayerController(this, 0))
	{
		HPBarWidget = CreateWidget<UHPBar>(PC, HPBarWidgetClass);
		if (HPBarWidget)
		{
			HPBarWidget->SetVisibility(ESlateVisibility::Collapsed);
			HPBarWidget->AddToViewport();
		}
	}
}

// Called every frame
void AEnemyCharacter::Tick(float DeltaTime)
{
	if (!HPBarWidget || bIsDead)
	{
		return;
	}

	APlayerController* PC = UGameplayStatics::GetPlayerController(GetWorld(), 0);
	if (!PC)
	{
		return;
	}

	APawn* PlayerPawn = PC->GetPawn();
	if (!PlayerPawn)
	{
		return;
	}

	const float Distance = FVector::Dist(PlayerPawn->GetActorLocation(), GetActorLocation());

	if (Distance > HPBarVisibleDistance)
	{
		if (HPBarWidget->GetVisibility() != ESlateVisibility::Collapsed)
		{
			HPBarWidget->SetVisibility(ESlateVisibility::Collapsed);
		}
		return;
	}

	FVector WorldLocation = GetActorLocation() + FVector(0, 0, 120.f);
	FVector2D ScreenPosition;

	if (PC->ProjectWorldLocationToScreen(WorldLocation, ScreenPosition))
	{
		HPBarWidget->SetPositionInViewport(ScreenPosition);
		if (GetWorldTimerManager().IsTimerActive(HideHPBarTimerHandle))
			HPBarWidget->SetVisibility(ESlateVisibility::HitTestInvisible);
	}
}

// Called to bind functionality to input
void AEnemyCharacter::SetupPlayerInputComponent(UInputComponent* PlayerInputComponent)
{
	Super::SetupPlayerInputComponent(PlayerInputComponent);

}


void AEnemyCharacter::BaseAttackCheck()
{
	if (bIsDead) return;
	TArray<FOverlapResult> OverlapResults;

	// 충돌 탐지를 위한 시작 지점
	FVector Start = GetActorLocation() + (GetActorForwardVector() * GetCapsuleComponent()->GetScaledCapsuleRadius());

	// 충돌 탐지 끝 지점
	FVector End = Start + (GetActorForwardVector() * AttackRange);

	// 오버랩 중심점 (Capsule처럼 보이게)
	FVector CapsuleOrigin = Start + (End - Start) * 0.5f;
	FQuat CapsuleRotation = FRotationMatrix::MakeFromZ(GetActorForwardVector()).ToQuat();

	// 오버랩 영역 설정
	FCollisionShape CollisionShape = FCollisionShape::MakeCapsule(AttackRange, AttackRange * 0.5f);  // Radius, HalfHeight

	// 쿼리 파라미터
	FCollisionQueryParams Params(SCENE_QUERY_STAT(AttackOverlap), false, this);

	// 오버랩 실행
	bool bHasHit = GetWorld()->OverlapMultiByChannel(
		OverlapResults,
		CapsuleOrigin,
		CapsuleRotation,
		CHANNEL_ACTION,
		CollisionShape,
		Params
	);

	// 피격 판정 처리
	if (bHasHit)
	{
		TSet<APlayerCharacter*> DamagedPlayers;

		for (const FOverlapResult& Result : OverlapResults)
		{
			if (APlayerCharacter* Player = Cast<APlayerCharacter>(Result.GetActor()))
			{
				if (!DamagedPlayers.Contains(Player))
				{
					DamagedPlayers.Add(Player);
					UE_LOG(LogTemp, Warning, TEXT("Player Damaged via Overlap"));

					Player->TakeDamage(EnemyStats.AttackPower);
				}
			}
		}
	}

	// 디버그용 캡슐 시각화
	FColor DrawColor = bHasHit ? FColor::Green : FColor::Red;
	DrawDebugCapsule(GetWorld(), CapsuleOrigin, AttackRange * 0.5f, AttackRange, CapsuleRotation, DrawColor, false, 3.0f);
}


void AEnemyCharacter::PlayAttackMontageByIndex(int32 Index)
{
	if (bIsDead) return;
	if (AttackMontages.IsValidIndex(Index) && GetMesh() && GetMesh()->GetAnimInstance())
	{
		UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance();
		AnimInstance->Montage_Play(AttackMontages[Index]);

		// 종료 콜백
		FOnMontageEnded EndDelegate;
		EndDelegate.BindUObject(this, &AEnemyCharacter::OnAttackMontageEnded);
		AnimInstance->Montage_SetEndDelegate(EndDelegate, AttackMontages[Index]);
	}
}

void AEnemyCharacter::Heal(int32 Amount)
{
	if (Amount <= 0 || bIsDead) return;

	EnemyStats.CurrentHP = FMath::Clamp(EnemyStats.CurrentHP + Amount, 0, EnemyStats.MaxHP);
}

void AEnemyCharacter::OnAttackMontageEnded(UAnimMontage* Montage, bool bInterrupted)
{
	if (bIsDead || bInterrupted) return;

	CurrentAttackStep++;

	if (CurrentAttackStep >= AttackMontages.Num())
	{
		CurrentAttackStep = 0;
		bHasRetreatedThisCombo = false;
		return;
	}

	if (!bHasRetreatedThisCombo)
	{
		float Rand = FMath::FRandRange(0.f, 100.f);
		if (Rand <= RetreatChancePercent)
		{

			if (AEnemyAIController* AIController = Cast<AEnemyAIController>(GetController()))
			{
				AIController->GetBlackboardComponent()->SetValueAsBool("ShouldChaseAfterRetreat", true);
			}

			bHasRetreatedThisCombo = true;
		}
	}
}


void AEnemyCharacter::PlayHitReactMontage()
{
	if (HitReactMontage && GetMesh() && GetMesh()->GetAnimInstance())
	{
		GetMesh()->GetAnimInstance()->Montage_Play(HitReactMontage);
	}
}

void AEnemyCharacter::RegisterAttacker(AActor* Attacker)
{
	if (!Attacker) return;
	if (bIsDead) return;

	if (APlayerCharacter* PC = Cast<APlayerCharacter>(Attacker))
	{
		LastAttacker = PC;
	}
}

void AEnemyCharacter::GrantCurrencyToKiller()
{
	if (bRewardGranted) return;
	if (!LastAttacker.IsValid()) return;
	UE_LOG(LogTemp, Warning, TEXT("LastAttacker Reward"));
	LastAttacker->AddCurrency(CurrencyReward);
	bRewardGranted = true;
}


void AEnemyCharacter::TakeDamage(int32 DamageAmount)
{
	if (bIsDead || DamageAmount <= 0) return;
	const bool bWasAlive = !bIsDead && EnemyStats.CurrentHP > 0;
	int32 Defense = EnemyStats.Defense;

	float DamageMultiplier = 100.f / (100.f + static_cast<float>(Defense));
	float FinalDamage = DamageAmount * DamageMultiplier;

	const int32 PreviousHP = EnemyStats.CurrentHP;
	EnemyStats.CurrentHP -= FinalDamage;
	UE_LOG(LogTemp, Log, TEXT("[EnemyDamage] %s raw=%d defense=%d HP=%d->%d lost=%d"),
		*GetName(), DamageAmount, Defense, PreviousHP, FMath::Max(0, EnemyStats.CurrentHP),
		PreviousHP - FMath::Max(0, EnemyStats.CurrentHP));
	if (bWasAlive && FinalDamage > 0.f && LastAttacker.IsValid())
	{
		if (ATPRPlayerController* PC = Cast<ATPRPlayerController>(LastAttacker->GetController()))
		{
			PC->PlayCombatHitShake(false);
		}
	}


	if (EnemyStats.CurrentHP <= 0)
	{
		EnemyStats.CurrentHP = 0;
		bIsDead = true;
		if (UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance())
		{
			AnimInstance->StopAllMontages(0.1f);
		}


		if (AEnemyAIController* AIController = Cast<AEnemyAIController>(GetController()))
		{
			AIController->PauseAI();
		}

		// 사망 처리


		GrantCurrencyToKiller();

		if (HPBarWidget)
		{
			GetWorld()->GetTimerManager().ClearTimer(HideHPBarTimerHandle);
			HPBarWidget->RemoveFromParent();
			HPBarWidget = nullptr;
		}

		AAIController* AIController = Cast<AAIController>(GetController());
		if (AIController)
		{
			AIController->StopMovement();
			AIController->UnPossess();
		}

		GetWorldTimerManager().ClearTimer(HitReactTimerHandle);
		PlayDeathThenRagdoll(*this);

		UE_LOG(LogTemp, Verbose, TEXT("Monster Dead"));

		return;
	}

	if (UAnimInstance* AnimInstance = GetMesh()->GetAnimInstance())
	{
		const bool bArmoredAttack = bResistStaggerDuringAttacks && AttackMontages.ContainsByPredicate(
			[AnimInstance](const UAnimMontage* Attack) { return Attack && AnimInstance->Montage_IsPlaying(Attack); });
		if (HitReactMontage && !bArmoredAttack)
		{
			AnimInstance->Montage_Play(HitReactMontage);

			if (AEnemyAIController* EnemyAI = Cast<AEnemyAIController>(GetController()))
			{
				EnemyAI->PauseAI();
			}

			GetCharacterMovement()->DisableMovement();

			GetWorld()->GetTimerManager().SetTimer(
				HitReactTimerHandle,
				this,
				&AEnemyCharacter::EndHitReact,
				HitReactDuration,
				false
			);
		}
	}



	EnsureHPBar();
	if (HPBarWidget)
	{
		float Percent = static_cast<float>(EnemyStats.CurrentHP) / static_cast<float>(EnemyStats.MaxHP);
		HPBarWidget->SetHPBarPercent(Percent);

		HPBarWidget->SetVisibility(ESlateVisibility::Visible);

		GetWorld()->GetTimerManager().ClearTimer(HideHPBarTimerHandle);
		GetWorld()->GetTimerManager().SetTimer(
			HideHPBarTimerHandle,
			FTimerDelegate::CreateWeakLambda(this, [this]()
			{
				if (HPBarWidget && !bIsDead)
				{
					HPBarWidget->SetVisibility(ESlateVisibility::Hidden);
				}
			}),
			1.0f,
			false
		);
	}
}

void AEnemyCharacter::EndHitReact()
{
	if (!bIsDead)
	{
		GetCharacterMovement()->SetMovementMode(MOVE_Walking);

		if (AEnemyAIController* EnemyAI = Cast<AEnemyAIController>(GetController()))
		{
			EnemyAI->ResumeAI();
		}
	}
}
