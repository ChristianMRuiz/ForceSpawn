// ForceSpawn.cpp
// Replaces Source/ForceSpawn/Private/ForceSpawn.cpp from Alpakit's "C++ & Blueprint" template
// (create the mod with the name "ForceSpawn"; keep the template's ForceSpawn.h and Build.cs).
//
// What it does: whenever the game would spawn you at one of the start-area spawn points
// (e.g. one of the Grass Fields spawns on a new game), it replaces that pick with the
// spawn point closest to a target X/Y you choose. HUB and respawn-point spawns are untouched.
//
// Untested: written against the SML / FactoryGame headers on the SatisfactoryModLoader
// master branch (November 2026). Check it compiles against the branch for your game version.

#include "ForceSpawn.h"

#include "EngineUtils.h"                  // TActorIterator
#include "FGGameMode.h"
#include "FGPlayerStartRespawnPoint.h"
#include "FGPlayerStartTradingPost.h"
#include "GameFramework/PlayerStart.h"
#include "Misc/ConfigCacheIni.h"
#include "Patching/NativeHookManager.h"

#define LOCTEXT_NAMESPACE "FForceSpawnModule"

DEFINE_LOG_CATEGORY_STATIC(LogForceSpawn, Log, All);

namespace ForceSpawn
{
	// Used when Game.ini has no [/Script/ForceSpawn] section.
	// Leave DefaultAreaTag empty to run in log-only mode (no spawn is changed).
	static const TCHAR* DefaultAreaTag = TEXT("");
	static constexpr float DefaultTargetX = 0.f;
	static constexpr float DefaultTargetY = 0.f;

	struct FSettings
	{
		FName AreaTag = NAME_None;
		FVector2D Target = FVector2D::ZeroVector;
	};

	// Read fresh on every spawn, so you can edit Game.ini between runs without rebuilding.
	static FSettings LoadSettings()
	{
		const TCHAR* Section = TEXT("/Script/ForceSpawn");
		FString Tag = DefaultAreaTag;
		float X = DefaultTargetX;
		float Y = DefaultTargetY;
		if (GConfig != nullptr)
		{
			GConfig->GetString(Section, TEXT("AreaTag"), Tag, GGameIni);
			GConfig->GetFloat(Section, TEXT("TargetX"), X, GGameIni);
			GConfig->GetFloat(Section, TEXT("TargetY"), Y, GGameIni);
		}

		FSettings Settings;
		Settings.AreaTag = Tag.IsEmpty() ? NAME_None : FName(*Tag);
		Settings.Target = FVector2D(X, Y);
		return Settings;
	}

	// A normal start-area spawn point for the chosen start area
	// (not one of the HUB's spawn points and not a respawn point).
	static bool IsStartAreaSpawn(const APlayerStart* Start, FName AreaTag)
	{
		return Start != nullptr
			&& AreaTag != NAME_None
			&& Start->PlayerStartTag == AreaTag
			&& !Start->IsA<AFGPlayerStartTradingPost>()
			&& !Start->IsA<AFGPlayerStartRespawnPoint>();
	}
}

void FForceSpawnModule::StartupModule()
{
#if !WITH_EDITOR
	SUBSCRIBE_UOBJECT_METHOD(AFGGameMode, ChoosePlayerStart_Implementation,
		[](auto& Scope, AFGGameMode* Self, AController* Player)
		{
			// 1. Let the game make its normal choice first. Its priority order
			//    (respawn points and the HUB before start-area spawns) is kept as is.
			AActor* Original = Scope(Self, Player);

			const APlayerStart* OriginalStart = Cast<APlayerStart>(Original);
			const FName AreaTag = Self->GetStartingPointTagName();

			UE_LOG(LogForceSpawn, Log, TEXT("ChoosePlayerStart: area tag '%s', game picked %s (class %s, tag '%s')"),
				*AreaTag.ToString(),
				Original ? *Original->GetName() : TEXT("nothing"),
				Original ? *Original->GetClass()->GetName() : TEXT("-"),
				OriginalStart ? *OriginalStart->PlayerStartTag.ToString() : TEXT("-"));

			if (!ForceSpawn::IsStartAreaSpawn(OriginalStart, AreaTag))
			{
				return; // not a start-area spawn (e.g. respawning at the HUB): keep the game's choice
			}

			// 2. Collect and log every spawn point in this start area.
			TArray<APlayerStart*> Candidates;
			for (TActorIterator<APlayerStart> It(Self->GetWorld()); It; ++It)
			{
				if (ForceSpawn::IsStartAreaSpawn(*It, AreaTag))
				{
					Candidates.Add(*It);
				}
			}
			UE_LOG(LogForceSpawn, Log, TEXT("Start area '%s' has %d spawn points:"), *AreaTag.ToString(), Candidates.Num());
			for (const APlayerStart* Candidate : Candidates)
			{
				UE_LOG(LogForceSpawn, Log, TEXT("  %s at %s"), *Candidate->GetName(), *Candidate->GetActorLocation().ToString());
			}

			// 3. Only change anything for the start area named in the settings.
			const ForceSpawn::FSettings Settings = ForceSpawn::LoadSettings();
			if (Settings.AreaTag != AreaTag)
			{
				return; // log-only mode, or you picked a different start area
			}

			// 4. Use the spawn point closest (in X/Y) to the target.
			APlayerStart* Best = nullptr;
			double BestDistSq = TNumericLimits<double>::Max();
			for (APlayerStart* Candidate : Candidates)
			{
				const double DistSq = FVector2D::DistSquared(FVector2D(Candidate->GetActorLocation()), Settings.Target);
				if (DistSq < BestDistSq)
				{
					BestDistSq = DistSq;
					Best = Candidate;
				}
			}

			if (Best != nullptr)
			{
				UE_LOG(LogForceSpawn, Log, TEXT("Forcing spawn: %s at %s"), *Best->GetName(), *Best->GetActorLocation().ToString());
				Scope.Override(Best);
			}
		});
#endif
}

void FForceSpawnModule::ShutdownModule()
{
}

#undef LOCTEXT_NAMESPACE

IMPLEMENT_MODULE(FForceSpawnModule, ForceSpawn)
