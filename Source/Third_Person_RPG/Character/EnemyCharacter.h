// Fill out your copyright notice in the Description page of Project Settings.

#pragma once

#include "CoreMinimal.h"
#include "GameFramework/Character.h"
#include "Components/WidgetComponent.h"
#include "Third_Person_RPG/Interface/AnimationAttackInterface.h"
#include "Third_Person_RPG/UI/HPBar.h"
#include "Third_Person_RPG/Character/PlayerCharacter.h"
#include "EnemyCharacter.generated.h"



USTRUCT(BlueprintType)
struct FEnemyStats
{
	GENERATED_BODY()

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	int32 MaxHP = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	int32 CurrentHP = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	int32 AttackPower = 0;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Stats")
	int32 Defense = 0;
};

UCLASS()
class THIRD_PERSON_RPG_API AEnemyCharacter : public ACharacter, public IAnimationAttackInterface
{
	GENERATED_BODY()

public:
	// Sets default values for this character's properties
	AEnemyCharacter();

	// Called every frame
	virtual void Tick(float DeltaTime) override;

	// Called to bind functionality to input
	virtual void SetupPlayerInputComponent(class UInputComponent* PlayerInputComponent) override;

	virtual void BaseAttackCheck() override;
	virtual void SkillAttackCheck() override {};
	virtual void EnableWeaponHitBox() override {};
	virtual void DisableWeaponHitBox() override {};
	virtual void SkillAttackCheckByIndex(int32 Index) override {};
	virtual void StartRolling() override {};
	virtual void EndRolling() override {};

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "AI")
	class UBehaviorTree* BehaviorTreeAsset;

	void PlayHitReactMontage();

	void TakeDamage(int32 DamageAmount);

	UPROPERTY(EditAnywhere, Category = "Animation")
	TArray<UAnimMontage *> AttackMontages;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Combat|Attack")
	float RetreatChancePercent = 40.f;
	
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat|Attack")
	int32 CurrentAttackStep = 0;

	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Combat|Attack")
	bool bHasRetreatedThisCombo = false;

	UFUNCTION(BlueprintCallable, Category = "Combat|Attack")
	void PlayAttackMontageByIndex(int32 Index);

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Enemy Stats")
	FEnemyStats EnemyStats;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Balance", meta = (ToolTip = "Apply the matching DefaultGame.ini combat profile when play begins. Disable to use authored stats."))
	bool bUseBalanceProfile = true;


	UPROPERTY(BlueprintReadOnly, Category = "State")
	bool bIsDead;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HitReact")
	float HitReactDuration = 0.5f;

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "HitReact")
	bool bResistStaggerDuringAttacks = false;

	UPROPERTY()
	UHPBar* HPBarWidget;

	UPROPERTY(EditDefaultsOnly, Category = "UI")
	TSubclassOf<UHPBar> HPBarWidgetClass;

	UFUNCTION(BlueprintCallable, Category = "Reward")
	void RegisterAttacker(AActor* Attacker);

	UPROPERTY(EditAnywhere, Category = "MonsterSkill")
	TObjectPtr<class UAnimMontage> SkillMontage;

	UFUNCTION(BlueprintCallable)
	void Heal(int32 Amount);

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Weapon")
	class UStaticMeshComponent* WeaponMesh;

	UPROPERTY(VisibleAnywhere, BlueprintReadWrite, Category = "Weapon")
	class UStaticMeshComponent* ShieldMesh;

	UPROPERTY(EditAnywhere, Category = "UI|HPBar")
	float HPBarVisibleDistance = 1000.f;


protected:
	// Called when the game starts or when spawned
	virtual void BeginPlay() override;

	UPROPERTY(EditDefaultsOnly, Category = Animation)
	TObjectPtr<class UAnimMontage> HitReactMontage;

	UPROPERTY(EditAnywhere, BlueprintReadWrite, Category = "Attack")
	float AttackRange;


private:
	FTimerHandle HitReactTimerHandle;

	void EnsureHPBar();
	FTimerHandle HideHPBarTimerHandle;

	UFUNCTION()
	void EndHitReact();

	UPROPERTY(EditAnywhere, BlueprintReadOnly, Category = "Reward", meta = (AllowPrivateAccess = "true"))
	int32 CurrencyReward = 50;

	// 마지막으로 이 적에게 피해를 준 플레이어
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Reward", meta = (AllowPrivateAccess = "true"))
	TWeakObjectPtr<APlayerCharacter> LastAttacker;

	// 보상 중복 지급 방지
	UPROPERTY(VisibleAnywhere, BlueprintReadOnly, Category = "Reward", meta = (AllowPrivateAccess = "true"))
	bool bRewardGranted = false;

	void GrantCurrencyToKiller();

	UFUNCTION()
	void OnAttackMontageEnded(UAnimMontage* Montage, bool bInterrupted);


};
