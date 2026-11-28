#include "Third_Person_RPG/Instance/LevelPreloadSubsystem.h"

#include "AssetRegistry/AssetRegistryModule.h"
#include "Engine/AssetManager.h"
#include "Engine/GameInstance.h"
#include "Engine/StreamableManager.h"
#include "Engine/World.h"
#include "UI/TravelProgressWidget.h"
#include "Kismet/GameplayStatics.h"
#include "TimerManager.h"
#include "Misc/PackageName.h"
#include "UObject/UObjectGlobals.h"

void ULevelPreloadSubsystem::Initialize(FSubsystemCollectionBase& Collection)
{
	Super::Initialize(Collection);
	MapLoadedHandle = FCoreUObjectDelegates::PostLoadMapWithWorld.AddUObject(this, &ULevelPreloadSubsystem::OnMapLoaded);
}

void ULevelPreloadSubsystem::Deinitialize()
{
	FCoreUObjectDelegates::PostLoadMapWithWorld.Remove(MapLoadedHandle);
	RemoveProgress();
	ReleasePreload();
	Super::Deinitialize();
}

void ULevelPreloadSubsystem::ReleasePreload()
{
	if (PreloadHandle.IsValid())
	{
		PreloadHandle->CancelHandle();
		PreloadHandle.Reset();
	}
	RequestedMap.Reset();
}

void ULevelPreloadSubsystem::OnMapLoaded(UWorld* World)
{
	if (World && World->GetGameInstance() == GetGameInstance())
	{
		RemoveProgress();
		// The new world now owns its references. Do not retain assets from other maps.
		ReleasePreload();
	}
}

TSharedPtr<FStreamableHandle> ULevelPreloadSubsystem::PreloadLevel(FName LevelName)
{
	if (bTravelPending || LevelName.IsNone()) return nullptr;
	FString PackageName = FPackageName::ObjectPathToPackageName(LevelName.ToString());
	if (FPackageName::IsShortPackageName(PackageName))
	{
		PackageName = TEXT("/Game/Levels/") + PackageName;
	}
	if (!FPackageName::IsValidLongPackageName(PackageName)) return nullptr;
	if (RequestedMap == PackageName && PreloadHandle.IsValid()) return PreloadHandle;

	IAssetRegistry& Registry = FModuleManager::LoadModuleChecked<FAssetRegistryModule>(TEXT("AssetRegistry")).Get();
	TArray<FAssetData> MapAssets;
	Registry.GetAssetsByPackageName(FName(*PackageName), MapAssets);
	if (!MapAssets.ContainsByPredicate([](const FAssetData& Asset) { return (Asset.PackageFlags & PKG_ContainsMap) != 0; }))
	{
		UE_LOG(LogTemp, Warning, TEXT("[Preload] Map not registered: %s"), *PackageName);
		return nullptr;
	}

	TSet<FName> Visited;
	TArray<FName> Pending { FName(*PackageName) };
	TArray<FSoftObjectPath> Paths;
	Visited.Add(Pending[0]);
	for (int32 Index = 0; Index < Pending.Num(); ++Index)
	{
		TArray<FName> Dependencies;
		Registry.GetDependencies(Pending[Index], Dependencies,
			UE::AssetRegistry::EDependencyCategory::Package, UE::AssetRegistry::EDependencyQuery::Hard);
		for (FName Dependency : Dependencies)
		{
			if (Visited.Contains(Dependency) || Dependency.ToString().StartsWith(TEXT("/Script/"))) continue;
			Visited.Add(Dependency);
			TArray<FAssetData> Assets;
			Registry.GetAssetsByPackageName(Dependency, Assets);
			// Never instantiate another map, including maps referenced by portals.
			if (Assets.ContainsByPredicate([](const FAssetData& Asset) { return (Asset.PackageFlags & PKG_ContainsMap) != 0; })) continue;
			Pending.Add(Dependency);
			for (const FAssetData& Asset : Assets)
			{
				if (Asset.IsValid()) Paths.AddUnique(Asset.GetSoftObjectPath());
			}
		}
	}
	if (Paths.IsEmpty()) return nullptr;
	ReleasePreload();
	RequestedMap = PackageName;
	const double StartTime = FPlatformTime::Seconds();
	const int32 AssetCount = Paths.Num();
	PreloadHandle = UAssetManager::GetStreamableManager().RequestAsyncLoad(Paths,
		FStreamableDelegate::CreateWeakLambda(this, [this, PackageName, StartTime, AssetCount]()
		{
			if (RequestedMap == PackageName)
			{
				UE_LOG(LogTemp, Log, TEXT("[Preload] Request completed: %s, %d assets, %.2fs"),
					*PackageName, AssetCount, FPlatformTime::Seconds() - StartTime);
			}
		}));
	UE_LOG(LogTemp, Log, TEXT("[Preload] Requested %s (%d assets)"), *PackageName, AssetCount);
	return PreloadHandle;
}

void ULevelPreloadSubsystem::RemoveProgress()
{
	if (ProgressScreen) ProgressScreen->RemoveFromParent();
	ProgressScreen = nullptr;
	bTravelPending = false;
}

void ULevelPreloadSubsystem::OpenWithProgress(FName LevelName)
{
	UWorld* World = GetWorld();
	if (!World || LevelName.IsNone() || bTravelPending) return;
	const TSharedPtr<FStreamableHandle> Pending = PreloadLevel(LevelName);
	bTravelPending = true;
	ProgressScreen = CreateWidget<UTravelProgressWidget>(World, UTravelProgressWidget::StaticClass());
	if (ProgressScreen)
	{
		ProgressScreen->LoadHandle = Pending;
		ProgressScreen->AddToViewport(10000);
	}

	World->GetTimerManager().SetTimer(TravelTimer, FTimerDelegate::CreateWeakLambda(this,
		[this, Pending, LevelName, bReadyLastTick = false]() mutable
		{
			if (Pending && !Pending->HasLoadCompleted() && !Pending->WasCanceled()) return;
			if (!bReadyLastTick) { bReadyLastTick = true; return; }
			GetWorld()->GetTimerManager().ClearTimer(TravelTimer);
			UGameplayStatics::OpenLevel(this, LevelName);
		}), 0.05f, FTimerManagerTimerParameters{ .bLoop = true, .bMaxOncePerFrame = true });
}
